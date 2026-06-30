// SavingsAccount.cpp

#include "SavingsAccount.h"
#include "Utils.h"

#include <iostream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <cmath>

// ── Constructor ──────────────────────────────────────────────────────────────

SavingsAccount::SavingsAccount(const std::string& accNum,
                               const std::string& name,
                               const std::string& phone,
                               double             initialBalance,
                               const std::string& date,
                               double             interestRate,
                               double             minimumBalance)
    : Account(accNum, name, phone, initialBalance, date),
      interestRate(interestRate),
      minimumBalance(minimumBalance)
{
    if (interestRate < 0.0)
        throw std::invalid_argument("Interest rate cannot be negative.");
    if (minimumBalance < 0.0)
        throw std::invalid_argument("Minimum balance cannot be negative.");
}

// ── Deposit ──────────────────────────────────────────────────────────────────
// Exception-safe: Transaction is built and appended BEFORE balance changes.
// If the Transaction constructor or vector push_back throws, balance is unchanged.

void SavingsAccount::deposit(double amount) {
    if (amount <= 0.0)
        throw std::invalid_argument("Deposit amount must be positive.");

    // Build transaction first (may throw on string allocation — balance unchanged)
    Transaction txn(Utils::generateUniqueId("TXN"),
                    TransactionType::DEPOSIT,
                    amount,
                    Utils::currentTimestamp(),
                    "Deposit to " + accountNumber);

    // Append to history (may throw on vector reallocation — balance still unchanged)
    addTransaction(txn);

    // Balance update last — arithmetic cannot throw
    balance += amount;
}

// ── Withdraw ─────────────────────────────────────────────────────────────────
// Exception-safe: validation and transaction creation happen before balance changes.

void SavingsAccount::withdraw(double amount) {
    if (amount <= 0.0)
        throw std::invalid_argument("Withdrawal amount must be positive.");
    if (amount > balance)
        throw std::runtime_error("Insufficient balance. Available: $" +
                                 Utils::formatMoney(balance));
    if ((balance - amount) < minimumBalance)
        throw std::runtime_error(
            "Withdrawal denied: balance would fall below the minimum required balance of $" +
            Utils::formatMoney(minimumBalance) +
            ". Maximum withdrawable: $" +
            Utils::formatMoney(balance - minimumBalance) + ".");

    Transaction txn(Utils::generateUniqueId("TXN"),
                    TransactionType::WITHDRAW,
                    amount,
                    Utils::currentTimestamp(),
                    "Withdrawal from " + accountNumber);

    addTransaction(txn);
    balance -= amount; // cannot throw
}

// ── Apply interest ────────────────────────────────────────────────────────────

void SavingsAccount::applyInterest() {
    double interest = balance * interestRate;

    // No-op for zero or very small interest (also guards negative rates from bad data)
    if (!std::isfinite(interest) || interest <= 0.0)
        return;

    Transaction txn(Utils::generateUniqueId("TXN"),
                    TransactionType::DEPOSIT,
                    interest,
                    Utils::currentTimestamp(),
                    "Interest @ " + Utils::formatMoney(interestRate * 100.0) + "% per annum");

    addTransaction(txn);
    balance += interest;
}

// ── Serialization ────────────────────────────────────────────────────────────

// Format: SAVINGS|accNum|name|phone|balance|date|interestRate|minimumBalance
std::string SavingsAccount::serialize() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(6); // extra precision for rates
    oss << "SAVINGS|"
        << accountNumber   << "|"
        << customerName    << "|"
        << phoneNumber     << "|";
    oss << std::fixed << std::setprecision(2) << balance << "|";
    oss << dateCreated     << "|";
    oss << std::fixed << std::setprecision(6) << interestRate << "|";
    oss << std::fixed << std::setprecision(2) << minimumBalance;
    return oss.str();
}

// ── Display ──────────────────────────────────────────────────────────────────

void SavingsAccount::displayExtraInfo() const {
    std::string rateStr = Utils::formatMoney(interestRate * 100.0) + "%";
    std::string minStr  = "$" + Utils::formatMoney(minimumBalance);

    std::cout << "  │ Interest Rate  : " << std::left << std::setw(23) << rateStr << "│\n";
    std::cout << "  │ Min. Balance   : " << std::left << std::setw(23) << minStr  << "│\n";
}
