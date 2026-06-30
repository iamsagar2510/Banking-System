// Account.cpp

#include "Account.h"
#include "Utils.h"

#include <iostream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

// ── Constructor ──────────────────────────────────────────────────────────────

Account::Account(const std::string& accNum,
                 const std::string& name,
                 const std::string& phone,
                 double             initialBalance,
                 const std::string& date)
    : accountNumber(accNum),
      customerName(name),
      phoneNumber(phone),
      balance(initialBalance),
      dateCreated(date) {}

// ── Transaction management ───────────────────────────────────────────────────

void Account::addTransaction(const Transaction& txn) {
    transactions.push_back(txn);
}

void Account::relabelLastTransaction(TransactionType    newType,
                                     const std::string& description)
{
    if (transactions.empty())
        throw std::logic_error(
            "relabelLastTransaction called on account " + accountNumber +
            " which has an empty transaction history — this is a caller bug.");

    const Transaction& last = transactions.back();
    transactions.back() = Transaction(last.getTransactionId(),
                                      newType,
                                      last.getAmount(),
                                      last.getTimestamp(),
                                      description,
                                      last.getCorrelationId());
}

// ── Rollback (private, Bank-only) ────────────────────────────────────────────

void Account::rollbackTransaction(std::size_t originalTxnCount,
                                  double      originalBalance)
{
    // Remove any transactions appended after the snapshot was taken
    while (transactions.size() > originalTxnCount)
        transactions.pop_back();

    balance = originalBalance;
}

// ── Display ──────────────────────────────────────────────────────────────────

void Account::displayDetails() const {
    std::string balStr = "$" + Utils::formatMoney(balance);

    std::cout << "\n";
    std::cout << "  ┌─────────────────────────────────────────┐\n";
    std::cout << "  │           ACCOUNT DETAILS               │\n";
    std::cout << "  ├─────────────────────────────────────────┤\n";
    std::cout << "  │ Account Number : " << std::left << std::setw(23) << accountNumber    << "│\n";
    std::cout << "  │ Account Type   : " << std::left << std::setw(23) << getAccountType() << "│\n";
    std::cout << "  │ Customer Name  : " << std::left << std::setw(23) << customerName     << "│\n";
    std::cout << "  │ Phone Number   : " << std::left << std::setw(23) << phoneNumber      << "│\n";
    std::cout << "  │ Balance        : " << std::left << std::setw(23) << balStr           << "│\n";
    std::cout << "  │ Date Created   : " << std::left << std::setw(23) << dateCreated      << "│\n";
    displayExtraInfo();
    std::cout << "  └─────────────────────────────────────────┘\n";
}

void Account::displayTransactionHistory() const {
    std::cout << "\n  ── Transaction History for " << accountNumber << " ──\n";

    if (transactions.empty()) {
        std::cout << "  No transactions recorded.\n\n";
        return;
    }

    std::cout << "  " << std::left
              << std::setw(20) << "Transaction ID"
              << std::setw(16) << "Type"
              << std::setw(15) << "Amount"
              << std::setw(21) << "Timestamp"
              << "Description\n";
    std::cout << "  " << std::string(95, '-') << "\n";

    for (const auto& txn : transactions)
        txn.display();

    std::cout << "\n";
}
