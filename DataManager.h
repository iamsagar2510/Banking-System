// DataManager.h
// All file I/O. Responsible for persisting and restoring accounts and their
// transaction histories. No business logic lives here.
//
// Fix summary vs original:
//   - saveAccounts() and saveTransactions() use write-to-temp-then-rename for
//     atomic saves: a crash during write leaves the original file intact
//   - loadAccounts() detects duplicate account numbers (no silent last-wins)
//   - loadAccounts() distinguishes "file missing" (first run) from "file corrupt"
//   - ensureDataDirectory() now throws on failure instead of silently ignoring
//   - saveAccounts() sorts accounts by number for deterministic file diffs
//   - deleteTransactionFile() added so Bank::deleteAccount can clean up orphans

#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include "Account.h"
#include "Transaction.h"

class DataManager {
public:
    static constexpr const char* DATA_DIR        = "data";
    static constexpr const char* ACCOUNTS_FILE   = "data/accounts.dat";
    static constexpr const char* TXN_FILE_PREFIX = "data/txn_";

    // ── Persistence ──────────────────────────────────────────────────────────

    // Saves all accounts to ACCOUNTS_FILE atomically (temp-file + rename)
    static void saveAccounts(
        const std::unordered_map<std::string, std::unique_ptr<Account>>& accounts);

    // Loads all accounts from ACCOUNTS_FILE.
    // Returns empty map on first run (file absent).
    // Throws std::runtime_error if the file exists but cannot be opened.
    static std::unordered_map<std::string, std::unique_ptr<Account>> loadAccounts();

    // Saves the transaction list for one account atomically
    static void saveTransactions(const Account& account);

    // Loads transactions for one account (returns empty vector if file absent)
    static std::vector<Transaction> loadTransactions(const std::string& accountNumber);

    // Deletes the transaction file for a given account (called by Bank::deleteAccount)
    // Silently succeeds if the file does not exist.
    static void deleteTransactionFile(const std::string& accountNumber);

    // Convenience: saves accounts + all transaction files
    static void saveAll(
        const std::unordered_map<std::string, std::unique_ptr<Account>>& accounts);

private:
    static void        ensureDataDirectory();
    static std::string txnFilePath(const std::string& accountNumber);
};
