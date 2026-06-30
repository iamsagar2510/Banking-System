// CurrentAccount.cpp

#include "CurrentAccount.h"
#include "Utils.h"

#include <iostream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

// ── Constructor ──────────────────────────────────────────────────────────────

CurrentAccount::CurrentAccount(const std::string& accNum,
                               const std::string& name,
                               const std::string& phone,
                               double             initialBalance,
                               const std::string& date,
                               double             overdraftLimit,
                               double             maintenanceFee)
    : Account(accNum, name, phone, initialBalance, date),
      overdraftLimit(overdraftLimit),
      maintenanceFee(maintenanceFee)
{
    if (overdraftLimit < 0.0)
        throw std::invalid_argument("Overdraft limit cannot be negative.");
    if (maintenanceFee < 0.0)
        throw std::invalid_argument("Maintenance fee cannot be negative.");
}

// ── Deposit ──────────────────────────────────────────────────────────────────
// Exception-safe: transaction appended BEFORE balance is modified.

void CurrentAccount::deposit(double amount) {
    if (amount <= 0.0)
        throw std::invalid_argument("Deposit amount must be positive.");

    Transaction txn(Utils::generateUniqueId("TXN"),
                    TransactionType::DEPOSIT,
                    amount,
                    Utils::currentTimestamp(),
                    "Deposit to " + accountNumber);

    addTransaction(txn);
    balance += amount; // cannot throw
}

// ── Withdraw ─────────────────────────────────────────────────────────────────
// Exception-safe: validation and transaction creation precede balance change.

void CurrentAccount::withdraw(double amount) {
    if (amount <= 0.0)
        throw std::invalid_argument("Withdrawal amount must be positive.");

    double available = balance + overdraftLimit;
    if (amount > available)
        throw std::runtime_error(
            "Withdrawal denied: exceeds available funds ($" +
            Utils::formatMoney(balance) +
            ") plus overdraft limit ($" +
            Utils::formatMoney(overdraftLimit) +
            "). Maximum withdrawable: $" +
            Utils::formatMoney(available) + ".");

    Transaction txn(Utils::generateUniqueId("TXN"),
                    TransactionType::WITHDRAW,
                    amount,
                    Utils::currentTimestamp(),
                    "Withdrawal from " + accountNumber);

    addTransaction(txn);
    balance -= amount; // cannot throw
}

// ── Maintenance fee ───────────────────────────────────────────────────────────
// Fix: now checks that the fee won't push balance below -overdraftLimit.
// Previously the fee was subtracted unconditionally.

void CurrentAccount::chargeMaintenanceFee() {
    if (maintenanceFee <= 0.0) return;

    if ((balance - maintenanceFee) < -overdraftLimit)
        throw std::runtime_error(
            "Maintenance fee of $" + Utils::formatMoney(maintenanceFee) +
            " would exceed the overdraft limit. Current balance: $" +
            Utils::formatMoney(balance) + ".");

    Transaction txn(Utils::generateUniqueId("TXN"),
                    TransactionType::WITHDRAW,
                    maintenanceFee,
                    Utils::currentTimestamp(),
                    "Monthly maintenance fee");

    addTransaction(txn);
    balance -= maintenanceFee; // cannot throw
}

// ── Serialization ────────────────────────────────────────────────────────────

// Format: CURRENT|accNum|name|phone|balance|date|overdraftLimit|maintenanceFee
std::string CurrentAccount::serialize() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << "CURRENT|"
        << accountNumber  << "|"
        << customerName   << "|"
        << phoneNumber    << "|"
        << balance        << "|"
        << dateCreated    << "|"
        << overdraftLimit << "|"
        << maintenanceFee;
    return oss.str();
}

// ── Display ──────────────────────────────────────────────────────────────────

void CurrentAccount::displayExtraInfo() const {
    std::string odStr  = "$" + Utils::formatMoney(overdraftLimit);
    std::string feeStr = "$" + Utils::formatMoney(maintenanceFee);

    std::cout << "  │ Overdraft Limit: " << std::left << std::setw(23) << odStr  << "│\n";
    std::cout << "  │ Maintenance Fee: " << std::left << std::setw(23) << feeStr << "│\n";
}
