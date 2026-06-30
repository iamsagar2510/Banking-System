// main.cpp
// Console UI for the Banking Management System.
//
// Fix summary vs original:
//   - readString() and readAmount() now check std::cin.good() and exit cleanly
//     on EOF (e.g. piped input or CI environment) instead of looping forever.
//   - readNonNegativeAmount() added for initial deposit — allows $0.00 for
//     CURRENT accounts while readAmount() (> 0 only) is kept for deposit/withdraw.
//   - system("cls"/"clear") replaced with a portable ANSI escape sequence.
//   - All user-facing error messages use [ERROR] prefix for consistency.
//
// Compile (Windows / MinGW):
//   g++ -std=c++17 -Wall -Wextra -O2 -o BankingSystem.exe ^
//       main.cpp Account.cpp Transaction.cpp Utils.cpp ^
//       SavingsAccount.cpp CurrentAccount.cpp DataManager.cpp Bank.cpp
//
// Compile (Linux / macOS):
//   g++ -std=c++17 -Wall -Wextra -O2 -o BankingSystem \
//       main.cpp Account.cpp Transaction.cpp Utils.cpp \
//       SavingsAccount.cpp CurrentAccount.cpp DataManager.cpp Bank.cpp

#include "Bank.h"
#include "Utils.h"
#include "Transaction.h"

#include <iostream>
#include <iomanip>
#include <limits>
#include <string>
#include <algorithm>
#include <stdexcept>

// ── Terminal helpers ─────────────────────────────────────────────────────────

static void clearScreen() {
    // ANSI escape: clear screen + move cursor to top-left
    // Works on Windows 10+ terminals, macOS, Linux
    std::cout << "\033[2J\033[H";
    std::cout.flush();
}

static void pauseForUser() {
    std::cout << "\n  Press Enter to continue...";
    if (std::cin.good())
        std::cin.get();
}

static void printHeader(const std::string& bankName) {
    std::cout << "\n";
    std::cout << "  ╔══════════════════════════════════════════╗\n";
    std::cout << "  ║  " << std::left << std::setw(40) << bankName << "║\n";
    std::cout << "  ║        Banking Management System         ║\n";
    std::cout << "  ╚══════════════════════════════════════════╝\n";
}

// ── Dashboard ────────────────────────────────────────────────────────────────

static void printDashboard(const Bank& bank) {
    auto s = bank.getDashboardStats();

    // ── Stats row ────────────────────────────────────────────────────────────
    std::cout << "\n";
    std::cout << "  ┌───────────────────┬───────────────────┬───────────────────┐\n";
    std::cout << "  │   Total Accounts  │  Total Balance    │  Total Txns       │\n";
    std::cout << "  ├───────────────────┼───────────────────┼───────────────────┤\n";

    // centre each value in a 19-char cell
    auto centred = [](const std::string& v, int w) -> std::string {
        int pad = w - static_cast<int>(v.size());
        int lp  = pad / 2;
        int rp  = pad - lp;
        return std::string(lp, ' ') + v + std::string(rp, ' ');
    };

    std::string accCell  = centred(std::to_string(s.totalAccounts), 19);
    std::string balCell  = centred("$" + Utils::formatMoney(s.totalBalance), 19);
    std::string txnCell  = centred(std::to_string(s.totalTransactions), 19);

    std::cout << "  │" << accCell << "│" << balCell << "│" << txnCell << "│\n";
    std::cout << "  └───────────────────┴───────────────────┴───────────────────┘\n";

    // ── Account type breakdown ───────────────────────────────────────────────
    std::cout << "\n";
    std::cout << "  ┌──────────────────────────────────────────────────────────┐\n";
    std::cout << "  │  Account Breakdown                                       │\n";
    std::cout << "  ├──────────────────────────────────────────────────────────┤\n";

    // Visual bar for savings vs current
    std::size_t total = s.savingsAccounts + s.currentAccounts;
    int barWidth = 40;
    int savBar   = (total > 0)
                   ? static_cast<int>((double)s.savingsAccounts / total * barWidth)
                   : 0;
    int curBar   = barWidth - savBar;

    std::string savFill(savBar, '#');
    std::string curFill(curBar, '-');

    std::cout << "  │  Savings  [" << std::left << std::setw(4) << s.savingsAccounts
              << "]  " << std::left << std::setw(43) << ("[" + savFill + curFill + "]") << "│\n";

    // Current row: # fills the right side instead
    std::string savEmpty(savBar, '-');
    std::string curFill2(curBar, '#');
    std::cout << "  │  Current  [" << std::left << std::setw(4) << s.currentAccounts
              << "]  " << std::left << std::setw(43) << ("[" + savEmpty + curFill2 + "]") << "│\n";

    std::cout << "  └──────────────────────────────────────────────────────────┘\n";

    // ── Recent transactions ───────────────────────────────────────────────────
    std::cout << "\n";
    std::cout << "  ┌──────────────────────────────────────────────────────────┐\n";
    std::cout << "  │  Recent Activity (last 5 transactions)                   │\n";
    std::cout << "  ├────────────┬──────────────┬──────────┬───────────────────┤\n";
    std::cout << "  │ Account    │ Type         │ Amount   │ Timestamp         │\n";
    std::cout << "  ├────────────┼──────────────┼──────────┼───────────────────┤\n";

    if (s.recentTransactions.empty()) {
        std::cout << "  │" << std::left << std::setw(60)
                  << "  No transactions yet." << "│\n";
    } else {
        for (const auto& [accNum, txn] : s.recentTransactions) {
            std::string arrow = (txn.getType() == TransactionType::DEPOSIT ||
                                 txn.getType() == TransactionType::TRANSFER_IN)
                                 ? "(+)" : "(-)";
            std::string amtStr = arrow + "$" + Utils::formatMoney(txn.getAmount());
            std::string typeStr = Transaction::typeToString(txn.getType());
            // Truncate long type names for display
            if (typeStr.size() > 12) typeStr = typeStr.substr(0, 11) + ".";

            std::cout << "  │ " << std::left << std::setw(10) << accNum
                      << " │ " << std::setw(12) << typeStr
                      << " │ " << std::setw(8)  << amtStr
                      << " │ " << std::setw(17) << txn.getTimestamp()
                      << " │\n";
        }
    }

    std::cout << "  └────────────┴──────────────┴──────────┴───────────────────┘\n";

    // ── Timestamp ────────────────────────────────────────────────────────────
    std::cout << "\n  Last updated: " << Utils::currentTimestamp() << "\n";
}

static void printMenu() {
    std::cout << "\n";
    std::cout << "  ┌──────────────────────────────────────────┐\n";
    std::cout << "  │               MAIN MENU                  │\n";
    std::cout << "  ├──────────────────────────────────────────┤\n";
    std::cout << "  │  1. Create Account                       │\n";
    std::cout << "  │  2. Deposit Money                        │\n";
    std::cout << "  │  3. Withdraw Money                       │\n";
    std::cout << "  │  4. Transfer Money                       │\n";
    std::cout << "  │  5. Check Balance                        │\n";
    std::cout << "  │  6. Transaction History                  │\n";
    std::cout << "  │  7. View Account Details                 │\n";
    std::cout << "  │  8. List All Accounts                    │\n";
    std::cout << "  │  9. Delete Account                       │\n";
    std::cout << "  │  0. Exit                                 │\n";
    std::cout << "  └──────────────────────────────────────────┘\n";
    std::cout << "\n  Enter your choice: ";
}

// ── Input helpers ────────────────────────────────────────────────────────────

// Reads a non-empty trimmed string. Returns false (and sets value = "") on EOF.
static bool readString(const std::string& prompt, std::string& value) {
    while (true) {
        std::cout << "  " << prompt;
        if (!std::getline(std::cin, value)) {
            // EOF reached (piped input, Ctrl+D, etc.) — exit gracefully
            return false;
        }

        // Trim whitespace
        std::size_t start = value.find_first_not_of(" \t\r\n");
        std::size_t end   = value.find_last_not_of(" \t\r\n");
        if (start == std::string::npos) {
            std::cout << "  [!] Input cannot be empty. Please try again.\n";
            continue;
        }
        value = value.substr(start, end - start + 1);
        return true;
    }
}

// Reads a strictly positive double (> 0). Returns false on EOF.
static bool readAmount(const std::string& prompt, double& value) {
    while (true) {
        std::cout << "  " << prompt;
        std::string line;
        if (!std::getline(std::cin, line))
            return false;

        try {
            value = std::stod(line);
            if (value <= 0.0) {
                std::cout << "  [!] Amount must be greater than zero.\n";
                continue;
            }
            return true;
        } catch (...) {
            std::cout << "  [!] Invalid number. Please enter a valid amount (e.g. 1500.00).\n";
        }
    }
}

// Reads a non-negative double (>= 0). Used for initial deposit where $0 is
// legal for CURRENT accounts. Returns false on EOF.
static bool readNonNegativeAmount(const std::string& prompt, double& value) {
    while (true) {
        std::cout << "  " << prompt;
        std::string line;
        if (!std::getline(std::cin, line))
            return false;

        try {
            value = std::stod(line);
            if (value < 0.0) {
                std::cout << "  [!] Amount cannot be negative.\n";
                continue;
            }
            return true;
        } catch (...) {
            std::cout << "  [!] Invalid number. Please enter a valid amount (e.g. 0 or 1000.00).\n";
        }
    }
}

static std::string toUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::toupper);
    return s;
}

// ── Menu handlers ────────────────────────────────────────────────────────────

static void handleCreateAccount(Bank& bank) {
    std::cout << "\n  ── Create New Account ──\n";

    std::string name, phone;
    if (!readString("Customer Name  : ", name))  return;
    if (!readString("Phone Number   : ", phone)) return;

    // Account type selection
    std::string typeInput;
    while (true) {
        std::string raw;
        if (!readString("Account Type (SAVINGS / CURRENT): ", raw)) return;
        typeInput = toUpper(raw);
        if (typeInput == "SAVINGS" || typeInput == "CURRENT") break;
        std::cout << "  [!] Please enter SAVINGS or CURRENT.\n";
    }

    double initialDeposit = 0.0;
    if (!readNonNegativeAmount("Initial Deposit ($): ", initialDeposit)) return;

    try {
        std::string accNum = bank.createAccount(name, phone, typeInput, initialDeposit);
        std::cout << "\n  [SUCCESS] Account created successfully!\n";
        std::cout << "  Account Number : " << accNum << "\n";
        std::cout << "  Account Type   : " << typeInput << "\n";
        std::cout << "  Opening Balance: $" << Utils::formatMoney(initialDeposit) << "\n";
    } catch (const std::exception& ex) {
        std::cout << "\n  [ERROR] " << ex.what() << "\n";
    }
}

static void handleDeposit(Bank& bank) {
    std::cout << "\n  ── Deposit Money ──\n";
    std::string accNum;
    double amount = 0.0;

    if (!readString("Account Number : ", accNum)) return;
    if (!readAmount("Deposit Amount ($): ", amount)) return;

    try {
        bank.deposit(accNum, amount);
        double newBalance = bank.checkBalance(accNum);
        std::cout << "\n  [SUCCESS] $" << Utils::formatMoney(amount)
                  << " deposited to " << accNum << "\n";
        std::cout << "  New Balance    : $" << Utils::formatMoney(newBalance) << "\n";
    } catch (const std::exception& ex) {
        std::cout << "\n  [ERROR] " << ex.what() << "\n";
    }
}

static void handleWithdraw(Bank& bank) {
    std::cout << "\n  ── Withdraw Money ──\n";
    std::string accNum;
    double amount = 0.0;

    if (!readString("Account Number : ", accNum)) return;
    if (!readAmount("Withdrawal Amount ($): ", amount)) return;

    try {
        bank.withdraw(accNum, amount);
        double newBalance = bank.checkBalance(accNum);
        std::cout << "\n  [SUCCESS] $" << Utils::formatMoney(amount)
                  << " withdrawn from " << accNum << "\n";
        std::cout << "  New Balance    : $" << Utils::formatMoney(newBalance) << "\n";
    } catch (const std::exception& ex) {
        std::cout << "\n  [ERROR] " << ex.what() << "\n";
    }
}

static void handleTransfer(Bank& bank) {
    std::cout << "\n  ── Transfer Money ──\n";
    std::string srcAcc, dstAcc;
    double amount = 0.0;

    if (!readString("From Account Number: ", srcAcc)) return;
    if (!readString("To Account Number  : ", dstAcc)) return;
    if (!readAmount("Transfer Amount ($): ", amount)) return;

    try {
        bank.transfer(srcAcc, dstAcc, amount);
        std::cout << "\n  [SUCCESS] $" << Utils::formatMoney(amount)
                  << " transferred from " << srcAcc << " to " << dstAcc << "\n";
        std::cout << "  " << srcAcc << " Balance: $"
                  << Utils::formatMoney(bank.checkBalance(srcAcc)) << "\n";
        std::cout << "  " << dstAcc << " Balance: $"
                  << Utils::formatMoney(bank.checkBalance(dstAcc)) << "\n";
    } catch (const std::exception& ex) {
        std::cout << "\n  [ERROR] " << ex.what() << "\n";
    }
}

static void handleCheckBalance(Bank& bank) {
    std::cout << "\n  ── Check Balance ──\n";
    std::string accNum;
    if (!readString("Account Number : ", accNum)) return;

    try {
        double balance = bank.checkBalance(accNum);
        std::cout << "\n  Account : " << accNum << "\n";
        std::cout << "  Balance : $" << Utils::formatMoney(balance) << "\n";
    } catch (const std::exception& ex) {
        std::cout << "\n  [ERROR] " << ex.what() << "\n";
    }
}

static void handleTransactionHistory(Bank& bank) {
    std::cout << "\n  ── Transaction History ──\n";
    std::string accNum;
    if (!readString("Account Number : ", accNum)) return;

    try {
        bank.viewTransactionHistory(accNum);
    } catch (const std::exception& ex) {
        std::cout << "\n  [ERROR] " << ex.what() << "\n";
    }
}

static void handleViewDetails(Bank& bank) {
    std::cout << "\n  ── Account Details ──\n";
    std::string accNum;
    if (!readString("Account Number : ", accNum)) return;

    try {
        bank.viewAccountDetails(accNum);
    } catch (const std::exception& ex) {
        std::cout << "\n  [ERROR] " << ex.what() << "\n";
    }
}

static void handleListAll(Bank& bank) {
    std::cout << "\n  ── All Accounts ──\n";
    bank.listAllAccounts();
}

static void handleDeleteAccount(Bank& bank) {
    std::cout << "\n  ── Delete Account ──\n";
    std::string accNum;
    if (!readString("Account Number : ", accNum)) return;

    // Show details before asking for confirmation
    try {
        bank.viewAccountDetails(accNum);
    } catch (const std::exception& ex) {
        std::cout << "\n  [ERROR] " << ex.what() << "\n";
        return;
    }

    std::cout << "\n  [WARNING] This action is irreversible. All data will be lost.\n";
    std::string confirm;
    if (!readString("  Type 'CONFIRM' to proceed: ", confirm)) return;

    if (confirm != "CONFIRM") {
        std::cout << "\n  Deletion cancelled.\n";
        return;
    }

    try {
        bank.deleteAccount(accNum);
        std::cout << "\n  [SUCCESS] Account " << accNum << " has been permanently deleted.\n";
    } catch (const std::exception& ex) {
        std::cout << "\n  [ERROR] " << ex.what() << "\n";
    }
}

// ── Main ─────────────────────────────────────────────────────────────────────

int main() {
    Bank bank("C++ National Bank");

    clearScreen();
    printHeader(bank.getBankName());
    std::cout << "\n  Initialising....\n";
    bank.init();
    std::cout << "  [OK] System ready.\n";

    while (true) {
        clearScreen();
        printHeader(bank.getBankName());
        printDashboard(bank);
        printMenu();

        if (!std::cin.good()) {
            std::cout << "\n  EOF detected. Exiting.\n";
            break;
        }

        std::string choiceStr;
        std::getline(std::cin, choiceStr);

        int choice = -1;
        try { choice = std::stoi(choiceStr); } catch (...) {}

        clearScreen();
        printHeader(bank.getBankName());

        switch (choice) {
            case 1: handleCreateAccount(bank);      break;
            case 2: handleDeposit(bank);            break;
            case 3: handleWithdraw(bank);           break;
            case 4: handleTransfer(bank);           break;
            case 5: handleCheckBalance(bank);       break;
            case 6: handleTransactionHistory(bank); break;
            case 7: handleViewDetails(bank);        break;
            case 8: handleListAll(bank);            break;
            case 9: handleDeleteAccount(bank);      break;
            case 0:
                std::cout << "\n  Thank you for using " << bank.getBankName()
                          << ". Goodbye!\n\n";
                return 0;
            default:
                std::cout << "\n  [!] Invalid choice. Please enter a number between 0 and 9.\n";
        }

        pauseForUser();
    }

    return 0;
}
