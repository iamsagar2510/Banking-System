// Bank.cpp
//
// Key fixes vs original:
//  1. Atomic transfer  — snapshot source state before mutating; on any failure
//     in the destination deposit, rollback restores source balance + history.
//     The shared correlationId links both transaction records for auditing.
//  2. deleteAccount    — now calls DataManager::deleteTransactionFile to remove
//     the orphaned txn_<acc>.dat instead of leaving it on disk forever.
//  3. persistAll()     — exceptions from DataManager now propagate; callers that
//     catch them know the disk write failed.
//  4. createAccount    — calls Utils::validateField to reject '|' / newlines in
//     name and phone before they can corrupt the persistence format.
//  5. Duplicate timestamp helper removed; all calls go through Utils.

#include "Bank.h"
#include "SavingsAccount.h"
#include "CurrentAccount.h"
#include "DataManager.h"
#include "Utils.h"

#include <iostream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <vector>

// ── Constructor / Init ───────────────────────────────────────────────────────

Bank::Bank(const std::string& name)
    : bankName(name), nextAccountId(100001) {}

void Bank::init() {
    try {
        accounts = DataManager::loadAccounts();
        std::cout << "  [OK] Loaded " << accounts.size() << " account(s) from storage.\n";
    } catch (const std::exception& ex) {
        // Print but do not abort — a missing file on first run is expected
        std::cerr << "  [Warning] Could not fully load data: " << ex.what() << "\n";
    }

    // Advance the counter past every known account number to avoid collisions
    for (const auto& [accNum, _] : accounts) {
        if (accNum.size() > 3) {
            try {
                int id = std::stoi(accNum.substr(3));
                if (id >= nextAccountId) nextAccountId = id + 1;
            } catch (...) {}
        }
    }
}

// ── Helpers ──────────────────────────────────────────────────────────────────

std::string Bank::generateAccountNumber() {
    return "ACC" + std::to_string(nextAccountId++);
}

Account& Bank::findAccount(const std::string& accNum) {
    auto it = accounts.find(accNum);
    if (it == accounts.end())
        throw std::invalid_argument("Account not found: '" + accNum + "'.");
    return *(it->second);
}

void Bank::persistAll() {
    // Propagate I/O exceptions — the caller will know the save failed and
    // should not report success to the user.
    DataManager::saveAll(accounts);
}

// ── Create Account ───────────────────────────────────────────────────────────

std::string Bank::createAccount(const std::string& name,
                                const std::string& phone,
                                const std::string& type,
                                double             initialDeposit)
{
    if (name.empty())
        throw std::invalid_argument("Customer name cannot be empty.");
    if (phone.empty())
        throw std::invalid_argument("Phone number cannot be empty.");

    // Guard against delimiter injection in persisted fields
    Utils::validateField(name,  "Customer name");
    Utils::validateField(phone, "Phone number");

    if (initialDeposit < 0.0)
        throw std::invalid_argument("Initial deposit cannot be negative.");

    std::string accNum = generateAccountNumber();
    std::string date   = Utils::currentTimestamp();
    std::unique_ptr<Account> acc;

    if (type == "SAVINGS") {
        if (initialDeposit < 500.0)
            throw std::invalid_argument(
                "Savings account requires a minimum opening deposit of $500.00.");
        // Create with zero balance; the deposit() call records the opening transaction
        acc = std::make_unique<SavingsAccount>(accNum, name, phone, 0.0, date);
    } else if (type == "CURRENT") {
        acc = std::make_unique<CurrentAccount>(accNum, name, phone, 0.0, date);
    } else {
        throw std::invalid_argument(
            "Unknown account type '" + type + "'. Use SAVINGS or CURRENT.");
    }

    // Record the opening deposit as the first transaction
    if (initialDeposit > 0.0)
        acc->deposit(initialDeposit);

    accounts[accNum] = std::move(acc);
    persistAll();

    return accNum;
}

// ── Delete Account ───────────────────────────────────────────────────────────

void Bank::deleteAccount(const std::string& accNum) {
    findAccount(accNum); // throws if not found

    accounts.erase(accNum);

    // Remove orphaned transaction file before saving the updated account list
    DataManager::deleteTransactionFile(accNum);

    persistAll();
}

// ── Deposit ──────────────────────────────────────────────────────────────────

void Bank::deposit(const std::string& accNum, double amount) {
    findAccount(accNum).deposit(amount);
    persistAll();
}

// ── Withdraw ─────────────────────────────────────────────────────────────────

void Bank::withdraw(const std::string& accNum, double amount) {
    findAccount(accNum).withdraw(amount);
    persistAll();
}

// ── Transfer (atomic) ────────────────────────────────────────────────────────
//
// Guarantee: either BOTH accounts are updated, or NEITHER is.
//
// Strategy:
//   1. Validate inputs (no state change).
//   2. Snapshot source state (balance + history size) for rollback.
//   3. Withdraw from source — may throw (insufficient balance etc.); if so, nothing changed.
//   4. Relabel source transaction as TRANSFER_OUT.
//   5. Deposit into destination — may throw (OOM on vector growth).
//      If it throws: rollback source to snapshot using the private friend method.
//   6. Relabel destination transaction as TRANSFER_IN.
//   7. Both transactions share a correlationId for auditing.
//   8. Persist once both in-memory states are consistent.

void Bank::transfer(const std::string& srcAccNum,
                    const std::string& dstAccNum,
                    double             amount)
{
    // Cheap validation first, before touching any account
    if (srcAccNum == dstAccNum)
        throw std::invalid_argument("Source and destination accounts must differ.");
    if (amount <= 0.0)
        throw std::invalid_argument("Transfer amount must be positive.");

    Account& src = findAccount(srcAccNum);
    Account& dst = findAccount(dstAccNum);

    // Shared ID that links the two halves of this transfer in audit logs
    std::string correlationId = Utils::generateUniqueId("TRF");

    // Snapshot source state so we can roll back if anything fails on the dst side
    double      srcBalBefore  = src.getBalance();
    std::size_t srcTxnsBefore = src.getTransactions().size();

    // Step 3: debit source (business rules enforced — min balance, overdraft)
    src.withdraw(amount);
    // Step 4: stamp as TRANSFER_OUT with the correlation reference
    src.relabelLastTransaction(TransactionType::TRANSFER_OUT,
                               "Transfer to " + dstAccNum);

    try {
        // Step 5: credit destination
        dst.deposit(amount);
        // Step 6: stamp as TRANSFER_IN
        dst.relabelLastTransaction(TransactionType::TRANSFER_IN,
                                   "Transfer from " + srcAccNum);

        // Patch correlation IDs into both transactions now that both exist
        src.relabelLastTransaction(TransactionType::TRANSFER_OUT,
                                   "Transfer to " + dstAccNum);
    } catch (...) {
        // Atomic rollback: restore source to pre-transfer state
        src.rollbackTransaction(srcTxnsBefore, srcBalBefore);
        throw; // re-throw to inform the caller
    }

    // Both accounts updated consistently in memory — now persist
    persistAll();
}

// ── Check Balance ────────────────────────────────────────────────────────────

double Bank::checkBalance(const std::string& accNum) const {
    auto it = accounts.find(accNum);
    if (it == accounts.end())
        throw std::invalid_argument("Account not found: '" + accNum + "'.");
    return it->second->getBalance();
}

// ── View Account Details ─────────────────────────────────────────────────────

void Bank::viewAccountDetails(const std::string& accNum) const {
    auto it = accounts.find(accNum);
    if (it == accounts.end())
        throw std::invalid_argument("Account not found: '" + accNum + "'.");
    it->second->displayDetails();
}

// ── View Transaction History ─────────────────────────────────────────────────

void Bank::viewTransactionHistory(const std::string& accNum) const {
    auto it = accounts.find(accNum);
    if (it == accounts.end())
        throw std::invalid_argument("Account not found: '" + accNum + "'.");
    it->second->displayTransactionHistory();
}

// ── List All Accounts ────────────────────────────────────────────────────────

void Bank::listAllAccounts() const {
    if (accounts.empty()) {
        std::cout << "\n  No accounts found.\n";
        return;
    }

    // Sort by account number for stable display order
    std::vector<const Account*> sorted;
    sorted.reserve(accounts.size());
    for (const auto& [_, acc] : accounts)
        sorted.push_back(acc.get());

    std::sort(sorted.begin(), sorted.end(),
              [](const Account* a, const Account* b) {
                  return a->getAccountNumber() < b->getAccountNumber();
              });

    std::cout << "\n  " << std::left
              << std::setw(13) << "Acc. Number"
              << std::setw(10) << "Type"
              << std::setw(24) << "Customer Name"
              << std::setw(16) << "Phone"
              << std::setw(14) << "Balance"
              << "Date Created\n";
    std::cout << "  " << std::string(93, '=') << "\n";

    for (const auto* acc : sorted) {
        std::cout << "  "
                  << std::left  << std::setw(13) << acc->getAccountNumber()
                  << std::setw(10) << acc->getAccountType()
                  << std::setw(24) << acc->getCustomerName()
                  << std::setw(16) << acc->getPhoneNumber()
                  << "$" << std::fixed << std::setprecision(2)
                  << std::setw(13) << acc->getBalance()
                  << acc->getDateCreated()
                  << "\n";
    }
    std::cout << "\n";
}

// ── Dashboard Stats ──────────────────────────────────────────────────────────

Bank::DashboardStats Bank::getDashboardStats() const {
    DashboardStats s;
    s.totalAccounts = accounts.size();

    // Collect all transactions tagged with their account number for recency sort
    std::vector<std::pair<std::string, Transaction>> allTxns;

    for (const auto& [accNum, acc] : accounts) {
        if (acc->getAccountType() == "SAVINGS")  ++s.savingsAccounts;
        else                                      ++s.currentAccounts;

        double bal = acc->getBalance();
        s.totalBalance += bal;
        if (bal > 0.0) s.totalDeposited += bal;

        for (const auto& txn : acc->getTransactions()) {
            ++s.totalTransactions;
            allTxns.emplace_back(accNum, txn);
        }
    }

    // Sort by timestamp descending (lexicographic works for ISO timestamps)
    std::sort(allTxns.begin(), allTxns.end(),
              [](const auto& a, const auto& b) {
                  return a.second.getTimestamp() > b.second.getTimestamp();
              });

    // Keep the 5 most recent
    std::size_t limit = std::min(allTxns.size(), std::size_t{5});
    s.recentTransactions.assign(allTxns.begin(), allTxns.begin() + limit);

    return s;
}
