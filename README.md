# C++ Banking Management System

A complete, console-based Banking Management System built in **modern C++17**, demonstrating
Object-Oriented Programming, SOLID principles, STL usage, file-based persistence, and
robust exception handling.

---

## Table of Contents

1. [Project Overview](#1-project-overview)
2. [Features](#2-features)
3. [Project Structure](#3-project-structure)
4. [Architecture](#4-architecture)
5. [UML Class Diagram](#5-uml-class-diagram)
6. [OOP Concepts Used](#6-oop-concepts-used)
7. [File Persistence Format](#7-file-persistence-format)
8. [Exception Handling](#8-exception-handling)
9. [Installation & Compilation](#9-installation--compilation)
10. [Running the Application](#10-running-the-application)
11. [Sample Execution Output](#11-sample-execution-output)
12. [Dashboard](#12-dashboard)
13. [Account Types](#13-account-types)
14. [Transaction Types](#14-transaction-types)
15. [Known Limitations](#15-known-limitations)
16. [Design Decisions](#16-design-decisions)

---

## 1. Project Overview

This project simulates a real-world banking system from the command line. It supports
two account types (Savings and Current), full transaction recording, money transfers
between accounts, and automatic data persistence across sessions.

| Property        | Value                          |
|-----------------|--------------------------------|
| Language        | C++17                          |
| Build tool      | g++ (MinGW-w64 on Windows)     |
| Persistence     | Pipe-delimited flat files      |
| UI              | Interactive console menu       |
| Lines of code   | ~1,500 across 16 source files  |

---

## 2. Features

### Core Banking
| Feature                  | Description                                                  |
|--------------------------|--------------------------------------------------------------|
| Create Account           | Open a Savings or Current account with an opening deposit    |
| Deposit Money            | Add funds to any account; transaction is recorded            |
| Withdraw Money           | Remove funds; business rules enforced (min balance/overdraft)|
| Transfer Money           | Atomic transfer between two accounts with rollback on failure|
| Check Balance            | Instant balance query                                        |
| Transaction History      | Full per-account audit trail with type, amount, timestamp    |
| View Account Details     | All account fields including type-specific settings          |
| List All Accounts        | Sorted tabular view of every account in the bank             |
| Delete Account           | Permanent removal with typed confirmation; cleans up files   |

### Dashboard (shown on every menu screen)
- Total accounts, total balance, total transactions
- Savings vs Current account count with a proportional bar chart
- Last 5 transactions across the entire bank (newest first)
- Live timestamp refreshed on every screen

### Data Persistence
- All data saved automatically after every operation
- Atomic writes (write to `.tmp`, then `rename`) — crash-safe
- Data survives application restarts
- Transaction files are cleaned up when an account is deleted

---

## 3. Project Structure

```
Banking System/
├── main.cpp               Entry point, console UI, menu loop, dashboard
│
├── Utils.h                Shared utility declarations
├── Utils.cpp              formatMoney(), currentTimestamp(), generateUniqueId(),
│                          validateField()
│
├── Transaction.h          Transaction class declaration
├── Transaction.cpp        Serialization, deserialization, display, type helpers
│
├── Account.h              Abstract base class declaration (pure virtual interface)
├── Account.cpp            Shared non-virtual logic: display, history management,
│                          rollback support
│
├── SavingsAccount.h       SavingsAccount declaration
├── SavingsAccount.cpp     deposit/withdraw with minimum-balance enforcement,
│                          interest application
│
├── CurrentAccount.h       CurrentAccount declaration
├── CurrentAccount.cpp     deposit/withdraw with overdraft support,
│                          maintenance fee with limit check
│
├── DataManager.h          Persistence layer declaration
├── DataManager.cpp        Atomic file saves (temp+rename), load with duplicate
│                          detection, transaction file cleanup
│
├── Bank.h                 Bank service layer declaration + DashboardStats struct
├── Bank.cpp               All business operations, atomic transfer with rollback,
│                          dashboard stats aggregation
│
├── build.bat              One-click Windows build script
│
└── data/                  Auto-created at first run
    ├── accounts.dat        All account records (one per line, pipe-delimited)
    ├── txn_ACC100001.dat   Transaction history for ACC100001
    ├── txn_ACC100002.dat   Transaction history for ACC100002
    └── ...
```

---

## 4. Architecture

The system is organised into four clean layers:

```
┌─────────────────────────────────────────────────────┐
│                  Presentation Layer                  │
│  main.cpp  — menu loop, input validation, dashboard  │
└───────────────────────┬─────────────────────────────┘
                        │ calls
┌───────────────────────▼─────────────────────────────┐
│                   Service Layer                      │
│  Bank  — orchestrates all operations, owns accounts  │
└──────────────┬──────────────────────┬───────────────┘
               │ owns                 │ delegates I/O
┌──────────────▼──────────┐  ┌────────▼──────────────┐
│      Domain Layer       │  │   Persistence Layer    │
│  Account (abstract)     │  │   DataManager          │
│  SavingsAccount         │  │   (atomic file I/O)    │
│  CurrentAccount         │  └───────────────────────┘
│  Transaction            │
└─────────────────────────┘
```

### Layer responsibilities

| Layer        | Class(es)              | Responsibility                                      |
|--------------|------------------------|-----------------------------------------------------|
| Presentation | `main.cpp`             | User interaction, input validation, screen rendering|
| Service      | `Bank`                 | Business rules, account lifecycle, transfer atomicity|
| Domain       | `Account`, derived, `Transaction` | State, invariants, serialization          |
| Persistence  | `DataManager`          | File I/O only — no business logic                   |
| Utility      | `Utils`                | Stateless helpers shared across all layers          |

---

## 5. UML Class Diagram

```
┌──────────────────────────────────────────────────────────┐
│                     <<abstract>>                         │
│                       Account                            │
├──────────────────────────────────────────────────────────┤
│ # accountNumber  : string                                │
│ # customerName   : string                                │
│ # phoneNumber    : string                                │
│ # balance        : double                                │
│ # dateCreated    : string                                │
│ # transactions   : vector<Transaction>                   │
├──────────────────────────────────────────────────────────┤
│ + getAccountType() : string   {pure virtual}             │
│ + deposit(amount)             {pure virtual}             │
│ + withdraw(amount)            {pure virtual}             │
│ + serialize() : string        {pure virtual}             │
│ + displayExtraInfo()          {pure virtual}             │
│ + displayDetails()                                       │
│ + displayTransactionHistory()                            │
│ + addTransaction(txn)                                    │
│ + relabelLastTransaction(type, desc)                     │
│ - rollbackTransaction(count, balance) {friend Bank}      │
└─────────────────┬──────────────────────────────────────-─┘
                  │ inherits
        ┌─────────┴──────────┐
        ▼                    ▼
┌────────────────┐   ┌──────────────────┐
│ SavingsAccount │   │  CurrentAccount  │
├────────────────┤   ├──────────────────┤
│ interestRate   │   │ overdraftLimit   │
│ minimumBalance │   │ maintenanceFee   │
├────────────────┤   ├──────────────────┤
│ deposit()      │   │ deposit()        │
│ withdraw()     │   │ withdraw()       │
│ applyInterest()│   │ chargeFee()      │
│ serialize()    │   │ serialize()      │
└────────────────┘   └──────────────────┘


┌───────────────────────────────────────┐
│              Transaction              │
├───────────────────────────────────────┤
│ - transactionId  : string             │
│ - type           : TransactionType    │
│ - amount         : double             │
│ - timestamp      : string             │
│ - description    : string             │
│ - correlationId  : string             │
├───────────────────────────────────────┤
│ + serialize() : string                │
│ + deserialize(line) : Transaction     │  {static}
│ + typeToString(type) : string         │  {static}
│ + stringToType(str) : TransactionType │  {static}
│ + display()                           │
└───────────────────────────────────────┘


┌───────────────────────────────────────┐
│                 Bank                  │
├───────────────────────────────────────┤
│ - bankName      : string              │
│ - accounts      : unordered_map       │
│ - nextAccountId : int                 │
├───────────────────────────────────────┤
│ + init()                              │
│ + createAccount(...) : string         │
│ + deleteAccount(accNum)               │
│ + deposit(accNum, amount)             │
│ + withdraw(accNum, amount)            │
│ + transfer(src, dst, amount)          │
│ + checkBalance(accNum) : double       │
│ + viewAccountDetails(accNum)          │
│ + viewTransactionHistory(accNum)      │
│ + listAllAccounts()                   │
│ + getDashboardStats() : DashboardStats│
│ - findAccount(accNum) : Account&      │
│ - persistAll()                        │
└───────────────────────────────────────┘
        │ uses                   │ delegates
        ▼                        ▼
┌──────────────┐       ┌──────────────────────┐
│     Utils    │       │     DataManager       │
├──────────────┤       ├──────────────────────┤
│ formatMoney()│       │ saveAccounts()        │
│ currentTime()│       │ loadAccounts()        │
│ genUniqueId()│       │ saveTransactions()    │
│ validateField│       │ loadTransactions()    │
└──────────────┘       │ deleteTransactionFile │
                       │ saveAll()             │
                       └──────────────────────┘


enum class TransactionType {
    DEPOSIT, WITHDRAW, TRANSFER_IN, TRANSFER_OUT
}
```

---

## 6. OOP Concepts Used

### Encapsulation
- All account state (`balance`, `transactions`, etc.) is `protected` — only accessible
  through the class interface
- `setBalance()` was intentionally removed from the public API; balance can only change
  through validated `deposit()` / `withdraw()` calls
- `rollbackTransaction()` is `private` and accessible only to `friend class Bank`

### Inheritance
```
Account  (abstract base)
   ├── SavingsAccount   (minimum balance rule)
   └── CurrentAccount   (overdraft facility)
```

### Polymorphism
- `Account*` / `unique_ptr<Account>` pointers are used everywhere in `Bank` and `DataManager`
- Virtual dispatch selects the correct `deposit()`, `withdraw()`, `serialize()`,
  `displayExtraInfo()` at runtime depending on the actual account type
- Adding a third account type requires zero changes to `Bank` or `DataManager` beyond
  registering the new type string

### Abstraction
- `Account` declares a pure virtual interface; callers never need to know whether they
  are dealing with a Savings or Current account
- `DataManager` hides all file-system details behind four simple method calls
- `Utils` abstracts time, ID generation, and money formatting away from every class

---

## 7. File Persistence Format

### `data/accounts.dat`

One record per line, pipe (`|`) delimited. Sorted by account number.

**Savings:**
```
SAVINGS|ACC100001|Alice Johnson|9876543210|4800.00|2026-06-29 10:00:00|0.035000|500.00
```

**Current:**
```
CURRENT|ACC100002|Bob Smith|9123456789|2500.00|2026-06-29 10:05:00|1000.00|10.00
```

| Field          | Savings position | Current position | Description                    |
|----------------|-----------------|-----------------|--------------------------------|
| type           | 1               | 1               | `SAVINGS` or `CURRENT`         |
| accountNumber  | 2               | 2               | `ACC` + sequential integer     |
| customerName   | 3               | 3               | No `|` or newline allowed      |
| phoneNumber    | 4               | 4               | No `|` or newline allowed      |
| balance        | 5               | 5               | 2 decimal places               |
| dateCreated    | 6               | 6               | `YYYY-MM-DD HH:MM:SS`          |
| interestRate   | 7               | —               | 6 decimal places               |
| minimumBalance | 8               | —               | 2 decimal places               |
| overdraftLimit | —               | 7               | 2 decimal places               |
| maintenanceFee | —               | 8               | 2 decimal places               |

### `data/txn_<accountNumber>.dat`

One transaction per line.

```
TXN17194321450001|DEPOSIT|5000.00|2026-06-29 10:00:05|Deposit to ACC100001|
TXN17194321450002|TRANSFER_OUT|500.00|2026-06-29 11:30:00|Transfer to ACC100002|TRF17194321450012
```

| Field         | Position | Description                                              |
|---------------|----------|----------------------------------------------------------|
| transactionId | 1        | `TXN` + millisecond timestamp + 4-digit counter          |
| type          | 2        | `DEPOSIT`, `WITHDRAW`, `TRANSFER_IN`, `TRANSFER_OUT`     |
| amount        | 3        | Always positive (direction indicated by type)            |
| timestamp     | 4        | `YYYY-MM-DD HH:MM:SS`                                    |
| description   | 5        | Human-readable note                                      |
| correlationId | 6        | Shared `TRF...` ID linking a transfer pair (may be empty)|

### Atomic write strategy

```
Write ──► accounts.dat.tmp   ──► fs::rename ──► accounts.dat
                                 (atomic on
                                  same filesystem)
```
If the process crashes during the write, the original `accounts.dat` is never touched.

---

## 8. Exception Handling

| Situation                              | Exception type             | Thrown by           |
|----------------------------------------|----------------------------|---------------------|
| Account not found                      | `std::invalid_argument`    | `Bank::findAccount` |
| Deposit/withdraw amount ≤ 0            | `std::invalid_argument`    | `SavingsAccount`, `CurrentAccount` |
| Withdrawal exceeds balance             | `std::runtime_error`       | `SavingsAccount`    |
| Withdrawal would breach minimum balance| `std::runtime_error`       | `SavingsAccount`    |
| Withdrawal exceeds balance + overdraft | `std::runtime_error`       | `CurrentAccount`    |
| Maintenance fee exceeds overdraft limit| `std::runtime_error`       | `CurrentAccount`    |
| Transfer: same source and destination  | `std::invalid_argument`    | `Bank::transfer`    |
| Transfer: destination deposit fails    | — rolls back source, rethrows | `Bank::transfer` |
| Name/phone contains `|` or newline     | `std::invalid_argument`    | `Utils::validateField` |
| Transaction amount not positive/finite | `std::invalid_argument`    | `Transaction` ctor  |
| Cannot create data directory           | `std::runtime_error`       | `DataManager`       |
| File open failure                      | `std::runtime_error`       | `DataManager`       |
| File rename failure (atomic save)      | `std::runtime_error`       | `DataManager`       |
| Malformed record in data file          | Warning printed to stderr; record skipped | `DataManager` |

All exceptions are caught at the UI boundary in `main.cpp` and displayed with an
`[ERROR]` prefix. The application never crashes on invalid user input.

---

## 9. Installation & Compilation

### Step 1 — Install MinGW-w64 (Windows)

1. Download from: https://github.com/niXman/mingw-builds-binaries/releases
   - Pick the file containing: `x86_64`, `posix`, `seh`
   - Example: `x86_64-14.x.x-release-posix-seh-msvcrt-rt_v12-rev0.7z`

2. Extract using **7-Zip** (https://www.7-zip.org) to `C:\mingw64`

3. Add `C:\mingw64\bin` to your **System PATH**:
   - Windows search → *Edit the system environment variables*
   - Environment Variables → System variables → Path → Edit → New
   - Type: `C:\mingw64\bin` → OK → OK → OK

4. Open a **new** Command Prompt and verify:
   ```
   g++ --version
   ```
   You should see a version line like `g++ (x86_64-posix-seh-rev0) 14.x.x`

### Step 2 — Build

Open **Command Prompt** (not PowerShell) in the project folder:

```bat
cd "C:\Users\sagarda\Banking System"
build.bat
```

#### Manual compile command (Windows)
```bat
g++ -std=c++17 -Wall -Wextra -O2 ^
    main.cpp Utils.cpp Account.cpp Transaction.cpp ^
    SavingsAccount.cpp CurrentAccount.cpp ^
    DataManager.cpp Bank.cpp ^
    -o BankingSystem.exe
```

#### Manual compile command (Linux / macOS)
```bash
g++ -std=c++17 -Wall -Wextra -O2 \
    main.cpp Utils.cpp Account.cpp Transaction.cpp \
    SavingsAccount.cpp CurrentAccount.cpp \
    DataManager.cpp Bank.cpp \
    -o BankingSystem
```

> **Minimum compiler:** GCC 8+ or Clang 7+ with `-std=c++17`
> (`std::filesystem` requires GCC 8 / Clang 7 at minimum)

---

## 10. Running the Application

```bat
BankingSystem.exe
```

On the very first run, the `data/` directory is created automatically.
All subsequent runs load existing accounts and transaction history from disk.

### Menu navigation
```
Enter your choice:  <number 0–9> + Enter
```

### Input rules
| Field           | Constraint                                          |
|-----------------|-----------------------------------------------------|
| Customer name   | Non-empty; no `|` character; no newlines            |
| Phone number    | Non-empty; no `|` character; no newlines            |
| Account type    | Must be exactly `SAVINGS` or `CURRENT` (case-insensitive) |
| Deposit amount  | Must be > 0                                         |
| Initial deposit | Savings: ≥ $500.00 &nbsp; Current: ≥ $0.00          |
| Withdraw amount | Must be > 0; subject to balance/overdraft rules     |
| Transfer amount | Must be > 0; src ≠ dst                              |
| Delete confirm  | Must type exactly `CONFIRM`                         |

---

## 11. Sample Execution Output

### Create a Savings Account
```
  ── Create New Account ──
  Customer Name  : Alice Johnson
  Phone Number   : 9876543210
  Account Type (SAVINGS / CURRENT): SAVINGS
  Initial Deposit ($): 5000

  [SUCCESS] Account created successfully!
  Account Number : ACC100001
  Account Type   : SAVINGS
  Opening Balance: $5000.00
```

### View Account Details
```
  ┌─────────────────────────────────────────┐
  │           ACCOUNT DETAILS               │
  ├─────────────────────────────────────────┤
  │ Account Number : ACC100001             │
  │ Account Type   : SAVINGS               │
  │ Customer Name  : Alice Johnson         │
  │ Phone Number   : 9876543210            │
  │ Balance        : $4800.00              │
  │ Date Created   : 2026-06-29 10:00:00   │
  │ Interest Rate  : 3.50%                 │
  │ Min. Balance   : $500.00               │
  └─────────────────────────────────────────┘
```

### Transfer Money
```
  ── Transfer Money ──
  From Account Number: ACC100001
  To Account Number  : ACC100002
  Transfer Amount ($): 500

  [SUCCESS] $500.00 transferred from ACC100001 to ACC100002
  ACC100001 Balance: $4300.00
  ACC100002 Balance: $3000.00
```

### Transaction History
```
  ── Transaction History for ACC100001 ──
  Transaction ID        Type            Amount          Timestamp              Description
  ───────────────────────────────────────────────────────────────────────────────────────────────
  TXN17194321450001   DEPOSIT         (+) $5000.00    2026-06-29 10:00:05    Deposit to ACC100001
  TXN17194321450004   WITHDRAW        (-) $200.00     2026-06-29 10:15:00    Withdrawal from ACC100001
  TXN17194321450007   TRANSFER_OUT    (-) $500.00     2026-06-29 11:30:00    Transfer to ACC100002
```

### Withdrawal denied (min balance)
```
  [ERROR] Withdrawal denied: balance would fall below the minimum required
          balance of $500.00. Maximum withdrawable: $3800.00.
```

### Withdrawal denied (overdraft exceeded)
```
  [ERROR] Withdrawal denied: exceeds available funds ($200.00) plus overdraft
          limit ($1000.00). Maximum withdrawable: $1200.00.
```

---

## 12. Dashboard

The dashboard is displayed automatically **above the main menu** on every screen refresh.

```
  ┌───────────────────┬───────────────────┬───────────────────┐
  │   Total Accounts  │  Total Balance    │  Total Txns       │
  ├───────────────────┼───────────────────┼───────────────────┤
  │        3          │   $18500.00       │        9          │
  └───────────────────┴───────────────────┴───────────────────┘

  ┌──────────────────────────────────────────────────────────┐
  │  Account Breakdown                                       │
  ├──────────────────────────────────────────────────────────┤
  │  Savings  [2   ]  [########################------------] │
  │  Current  [1   ]  [------------------------############] │
  └──────────────────────────────────────────────────────────┘

  ┌──────────────────────────────────────────────────────────┐
  │  Recent Activity (last 5 transactions)                   │
  ├────────────┬──────────────┬──────────┬───────────────────┤
  │ Account    │ Type         │ Amount   │ Timestamp         │
  ├────────────┼──────────────┼──────────┼───────────────────┤
  │ ACC100003  │ TRANSFER_IN  │ (+)$500  │ 2026-06-29 11:30  │
  │ ACC100002  │ TRANSFER_OUT │ (-)$500  │ 2026-06-29 11:30  │
  │ ACC100001  │ WITHDRAW     │ (-)$200  │ 2026-06-29 10:15  │
  └────────────┴──────────────┴──────────┴───────────────────┘

  Last updated: 2026-06-29 11:31:45
```

---

## 13. Account Types

### Savings Account

| Property        | Default | Behaviour                                               |
|-----------------|---------|---------------------------------------------------------|
| Interest Rate   | 3.5%    | Applied on demand via `applyInterest()`                 |
| Minimum Balance | $500.00 | Withdrawals that would breach this are rejected         |
| Opening Deposit | ≥ $500  | Enforced at account creation                            |

### Current Account

| Property        | Default  | Behaviour                                               |
|-----------------|----------|---------------------------------------------------------|
| Overdraft Limit | $1000.00 | Balance may go negative up to this amount               |
| Maintenance Fee | $10.00   | Deducted via `chargeMaintenanceFee()`; respects limit   |
| Opening Deposit | ≥ $0     | No minimum required                                     |

---

## 14. Transaction Types

| Type           | Direction | When created                                       |
|----------------|-----------|----------------------------------------------------|
| `DEPOSIT`      | Credit    | `deposit()` call or opening deposit                |
| `WITHDRAW`     | Debit     | `withdraw()` call or maintenance fee               |
| `TRANSFER_OUT` | Debit     | Source account in a `transfer()` call              |
| `TRANSFER_IN`  | Credit    | Destination account in a `transfer()` call         |

Transfer pairs share a `correlationId` (format: `TRF` + timestamp + counter) so they
can be matched in audit logs.

---

## 15. Known Limitations

| Limitation                        | Notes                                                  |
|-----------------------------------|--------------------------------------------------------|
| No authentication                 | Any user can access any account from the console       |
| `double` for monetary amounts     | Floating-point rounding may accumulate over many ops   |
| Single-threaded only              | No locking; concurrent access would corrupt state      |
| Cross-file save not fully atomic  | Each `.dat` file is saved atomically but the set of files is not transactional |
| Display logic in domain classes   | `displayDetails()` writes to `cout` inside `Account`   |
| No pagination for large histories | All transactions printed at once                       |
| `applyInterest()` not scheduled   | Must be called manually; no timer/scheduler            |

---

## 16. Design Decisions

### Why `friend class Bank` in `Account`?
The transfer rollback needs to restore source balance + history if the destination
deposit fails. Making this a completely public method would expose raw balance mutation
to every caller. `friend` restricts it to exactly one trusted class.

### Why pipe `|` as delimiter?
Simple to implement and debug. The trade-off (cannot store `|` in user fields) is
handled by `Utils::validateField()` which rejects the character at input time.

### Why write-temp-then-rename?
`std::ofstream` with `std::ios::trunc` creates a window where the file is empty.
A crash during that window destroys data. Rename is atomic on POSIX and on the same
NTFS volume on Windows, so the original file is never touched until the write completes.

### Why not use a database (SQLite)?
This is an educational project demonstrating file I/O, STL containers, and OOP
without third-party dependencies. A production system would use a database with ACID
transactions.

### Why `std::unordered_map<string, unique_ptr<Account>>`?
- `unordered_map` gives O(1) average-case account lookup by number
- `unique_ptr` expresses sole ownership clearly, prevents double-free, and enables
  polymorphic storage of `SavingsAccount` / `CurrentAccount` objects without slicing

---

## Quick Reference Card

```
┌──────────────────────────────────────────────────────┐
│                COMPILE & RUN                         │
│                                                      │
│  build.bat              (Windows, one click)         │
│                                                      │
│  g++ -std=c++17 -O2 -o BankingSystem.exe \          │
│    main.cpp Utils.cpp Account.cpp Transaction.cpp \  │
│    SavingsAccount.cpp CurrentAccount.cpp \           │
│    DataManager.cpp Bank.cpp                          │
│                                                      │
│  BankingSystem.exe                                   │
├──────────────────────────────────────────────────────┤
│                MENU SHORTCUTS                        │
│  1 Create   2 Deposit   3 Withdraw   4 Transfer      │
│  5 Balance  6 History   7 Details   8 List All       │
│  9 Delete   0 Exit                                   │
├──────────────────────────────────────────────────────┤
│                BUSINESS RULES                        │
│  Savings  min balance  : $500.00                     │
│  Savings  interest rate: 3.5% p.a.                   │
│  Current  overdraft    : $1000.00                    │
│  Current  monthly fee  : $10.00                      │
│  Opening deposit min   : Savings $500, Current $0    │
└──────────────────────────────────────────────────────┘
```

---

*Built with C++17 — no third-party libraries required.*
