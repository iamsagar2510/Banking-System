// DataManager.cpp
//
// Key fixes vs original:
//  1. Atomic saves  — write to <file>.tmp, then std::filesystem::rename.
//     On most OSes rename() is atomic within the same filesystem, so a crash
//     during the write phase leaves the original file untouched.
//  2. Duplicate detection — loading two records with the same account number
//     is now an error instead of silently keeping the last one.
//  3. Proper "file missing" vs "file unreadable" distinction in loadAccounts.
//  4. ensureDataDirectory() throws on creation failure.
//  5. saveAccounts() sorts by account number for deterministic output.
//  6. deleteTransactionFile() cleans up orphan files when an account is deleted.

#include "DataManager.h"
#include "SavingsAccount.h"
#include "CurrentAccount.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <iostream>
#include <algorithm>
#include <vector>
#include <filesystem>

namespace fs = std::filesystem;

// ── Private helpers ──────────────────────────────────────────────────────────

void DataManager::ensureDataDirectory() {
    if (fs::exists(DATA_DIR)) return;

    std::error_code ec;
    fs::create_directories(DATA_DIR, ec);
    if (ec)
        throw std::runtime_error(
            std::string("Cannot create data directory '") + DATA_DIR +
            "': " + ec.message());
}

std::string DataManager::txnFilePath(const std::string& accountNumber) {
    return std::string(TXN_FILE_PREFIX) + accountNumber + ".dat";
}

// ── Save accounts (atomic) ───────────────────────────────────────────────────

void DataManager::saveAccounts(
    const std::unordered_map<std::string, std::unique_ptr<Account>>& accounts)
{
    ensureDataDirectory();

    // Sort account numbers so file output is deterministic (no noisy diffs)
    std::vector<std::string> keys;
    keys.reserve(accounts.size());
    for (const auto& [k, _] : accounts)
        keys.push_back(k);
    std::sort(keys.begin(), keys.end());

    // Write to a temporary file first
    std::string tmpPath = std::string(ACCOUNTS_FILE) + ".tmp";
    {
        std::ofstream ofs(tmpPath, std::ios::trunc);
        if (!ofs)
            throw std::runtime_error(
                "Cannot open temporary accounts file for writing: " + tmpPath);

        for (const auto& k : keys)
            ofs << accounts.at(k)->serialize() << "\n";
    }

    // Atomically replace the live file with the temp file
    std::error_code ec;
    fs::rename(tmpPath, ACCOUNTS_FILE, ec);
    if (ec) {
        fs::remove(tmpPath, ec); // clean up temp on failure
        throw std::runtime_error(
            std::string("Failed to commit accounts file: ") + ec.message());
    }
}

// ── Load accounts ────────────────────────────────────────────────────────────

std::unordered_map<std::string, std::unique_ptr<Account>> DataManager::loadAccounts() {
    std::unordered_map<std::string, std::unique_ptr<Account>> result;

    if (!fs::exists(ACCOUNTS_FILE))
        return result; // First run — data directory not yet populated

    std::ifstream ifs(ACCOUNTS_FILE);
    if (!ifs)
        throw std::runtime_error(
            std::string("Cannot open accounts file for reading: ") + ACCOUNTS_FILE);

    std::string line;
    int lineNo = 0;
    int skipped = 0;

    while (std::getline(ifs, line)) {
        ++lineNo;
        if (line.empty()) continue;

        try {
            std::istringstream ss(line);

            auto next = [&](const std::string& fieldName) -> std::string {
                std::string val;
                if (!std::getline(ss, val, '|'))
                    throw std::runtime_error("Missing field '" + fieldName + "'");
                return val;
            };

            std::string typeStr      = next("type");
            std::string accNum       = next("accNum");
            std::string name         = next("name");
            std::string phone        = next("phone");
            double      balance      = std::stod(next("balance"));
            std::string date         = next("date");

            std::unique_ptr<Account> acc;

            if (typeStr == "SAVINGS") {
                double interestRate   = std::stod(next("interestRate"));
                double minimumBalance = std::stod(next("minimumBalance"));
                acc = std::make_unique<SavingsAccount>(
                    accNum, name, phone, balance, date, interestRate, minimumBalance);
            } else if (typeStr == "CURRENT") {
                double overdraftLimit = std::stod(next("overdraftLimit"));
                double maintenanceFee = std::stod(next("maintenanceFee"));
                acc = std::make_unique<CurrentAccount>(
                    accNum, name, phone, balance, date, overdraftLimit, maintenanceFee);
            } else {
                throw std::runtime_error("Unknown account type '" + typeStr + "'");
            }

            // Detect duplicate account numbers — do not silently overwrite
            if (result.count(accNum)) {
                throw std::runtime_error(
                    "Duplicate account number '" + accNum + "' found in accounts file");
            }

            // Attach persisted transaction history
            acc->setTransactions(loadTransactions(accNum));
            result[accNum] = std::move(acc);

        } catch (const std::exception& ex) {
            ++skipped;
            std::cerr << "[DataManager] WARNING: skipping malformed record on line "
                      << lineNo << ": " << ex.what() << "\n";
        }
    }

    if (skipped > 0)
        std::cerr << "[DataManager] WARNING: " << skipped
                  << " account record(s) skipped due to errors.\n";

    return result;
}

// ── Save transactions (atomic) ───────────────────────────────────────────────

void DataManager::saveTransactions(const Account& account) {
    ensureDataDirectory();

    std::string path    = txnFilePath(account.getAccountNumber());
    std::string tmpPath = path + ".tmp";

    {
        std::ofstream ofs(tmpPath, std::ios::trunc);
        if (!ofs)
            throw std::runtime_error(
                "Cannot open temporary transaction file for writing: " + tmpPath);

        for (const auto& txn : account.getTransactions())
            ofs << txn.serialize() << "\n";
    }

    std::error_code ec;
    fs::rename(tmpPath, path, ec);
    if (ec) {
        fs::remove(tmpPath, ec);
        throw std::runtime_error(
            "Failed to commit transaction file for " +
            account.getAccountNumber() + ": " + ec.message());
    }
}

// ── Load transactions ────────────────────────────────────────────────────────

std::vector<Transaction> DataManager::loadTransactions(const std::string& accountNumber) {
    std::vector<Transaction> txns;
    std::string path = txnFilePath(accountNumber);

    if (!fs::exists(path))
        return txns;

    std::ifstream ifs(path);
    if (!ifs)
        throw std::runtime_error(
            "Cannot open transaction file for reading: " + path);

    std::string line;
    int lineNo = 0;
    while (std::getline(ifs, line)) {
        ++lineNo;
        if (line.empty()) continue;
        try {
            txns.push_back(Transaction::deserialize(line));
        } catch (const std::exception& ex) {
            std::cerr << "[DataManager] WARNING: skipping malformed transaction on line "
                      << lineNo << " of " << path << ": " << ex.what() << "\n";
        }
    }

    return txns;
}

// ── Delete transaction file ──────────────────────────────────────────────────

void DataManager::deleteTransactionFile(const std::string& accountNumber) {
    std::string path = txnFilePath(accountNumber);
    std::error_code ec;
    fs::remove(path, ec); // ec-based overload: never throws, silently ok if missing
}

// ── Save all ─────────────────────────────────────────────────────────────────

void DataManager::saveAll(
    const std::unordered_map<std::string, std::unique_ptr<Account>>& accounts)
{
    saveAccounts(accounts);
    for (const auto& [_, acc] : accounts)
        saveTransactions(*acc);
}
