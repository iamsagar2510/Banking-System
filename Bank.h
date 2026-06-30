// Bank.h
// Central service layer: owns all accounts, orchestrates operations, delegates
// persistence to DataManager.
//
// Fix summary vs original:
//   - transfer() is now atomic: source rollback on destination failure
//   - deleteAccount() now deletes the orphan transaction file
//   - persistAll() failures surface immediately as exceptions (no silent data loss)
//   - Input fields validated for illegal delimiter characters before account creation
//   - Transfer validates amount before account lookup (fail fast)
//   - Duplicate timestamp utility removed (now uses Utils::currentTimestamp)

#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include "Account.h"
#include "Transaction.h"

class Bank {
private:
    std::string bankName;
    std::unordered_map<std::string, std::unique_ptr<Account>> accounts;
    int nextAccountId; // counter for sequential account numbers

    // ── Internal helpers ─────────────────────────────────────────────────────
    Account& findAccount(const std::string& accNum); // throws if not found
    std::string generateAccountNumber();             // e.g. "ACC100001"
    void persistAll();                               // save everything; throws on I/O error

public:
    explicit Bank(const std::string& name = "C++ National Bank");

    // Loads persisted data from disk. Call once at startup.
    void init();

    // ── Account operations ───────────────────────────────────────────────────
    // Returns the new account number on success.
    std::string createAccount(const std::string& name,
                              const std::string& phone,
                              const std::string& type,   // "SAVINGS" or "CURRENT"
                              double             initialDeposit);

    void deleteAccount(const std::string& accNum);

    // ── Transaction operations ───────────────────────────────────────────────
    void deposit(const std::string& accNum, double amount);
    void withdraw(const std::string& accNum, double amount);

    // Atomic transfer: if the destination deposit fails, the source is rolled back.
    void transfer(const std::string& srcAccNum,
                  const std::string& dstAccNum,
                  double             amount);

    // ── Query operations ─────────────────────────────────────────────────────
    double checkBalance(const std::string& accNum)         const;
    void   viewAccountDetails(const std::string& accNum)   const;
    void   viewTransactionHistory(const std::string& accNum) const;
    void   listAllAccounts()                               const;

    std::string getBankName()    const { return bankName;         }
    std::size_t totalAccounts()  const { return accounts.size();  }

    // ── Dashboard ────────────────────────────────────────────────────────────

    struct DashboardStats {
        std::size_t totalAccounts    = 0;
        std::size_t savingsAccounts  = 0;
        std::size_t currentAccounts  = 0;
        double      totalDeposited   = 0.0; // sum of all positive balances
        double      totalBalance     = 0.0; // sum of ALL balances (may include overdrafts)
        std::size_t totalTransactions= 0;
        // Five most-recent transactions across all accounts (newest first)
        std::vector<std::pair<std::string, Transaction>> recentTransactions;
    };

    DashboardStats getDashboardStats() const;
};
