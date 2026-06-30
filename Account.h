// Account.h
// Abstract base class for all account types.
//
// Fix summary vs original:
//   - Copy constructor and copy-assignment deleted (prevents polymorphic slicing)
//   - Public setBalance() removed (was an encapsulation hole)
//   - rollbackTransaction() added (private, accessible only to friend Bank)
//     → enables atomic transfer rollback without exposing raw state to everyone
//   - relabelLastTransaction() now throws on empty history instead of silently no-oping
//   - generateTransactionId() and currentTimestamp() replaced by Utils calls
//   - displayDetails() uses Utils::formatMoney (no more broken ostringstream temporaries)

#pragma once

#include <string>
#include <vector>
#include <cstddef>
#include "Transaction.h"

class Account {
    // Bank needs to call rollbackTransaction() for atomic transfer rollback
    friend class Bank;

protected:
    std::string accountNumber;
    std::string customerName;
    std::string phoneNumber;
    double      balance;
    std::string dateCreated;
    std::vector<Transaction> transactions;

public:
    Account(const std::string& accNum,
            const std::string& name,
            const std::string& phone,
            double             initialBalance,
            const std::string& date);

    virtual ~Account() = default;

    // ── Non-copyable (polymorphic base — copy would silently slice) ───────────
    Account(const Account&)            = delete;
    Account& operator=(const Account&) = delete;
    Account(Account&&)                 = default;
    Account& operator=(Account&&)      = default;

    // ── Pure virtual interface ───────────────────────────────────────────────
    virtual std::string getAccountType()  const = 0;
    virtual void        deposit(double amount)   = 0;
    virtual void        withdraw(double amount)  = 0;
    virtual std::string serialize()       const = 0;
    virtual void        displayExtraInfo() const = 0;

    // ── Accessors ────────────────────────────────────────────────────────────
    std::string getAccountNumber() const { return accountNumber; }
    std::string getCustomerName()  const { return customerName;  }
    std::string getPhoneNumber()   const { return phoneNumber;   }
    double      getBalance()       const { return balance;       }
    std::string getDateCreated()   const { return dateCreated;   }

    const std::vector<Transaction>& getTransactions() const { return transactions; }

    // ── Mutators (limited, no raw balance setter) ────────────────────────────
    void setCustomerName(const std::string& name)  { customerName = name;  }
    void setPhoneNumber(const std::string& phone)  { phoneNumber  = phone; }

    // Replaces entire transaction history — used only by DataManager on load
    void setTransactions(const std::vector<Transaction>& txns) { transactions = txns; }

    // Appends one transaction record
    void addTransaction(const Transaction& txn);

    // Relabels the most-recently-added transaction with a new type and description.
    // Used by Bank::transfer to stamp TRANSFER_OUT / TRANSFER_IN correctly.
    // Throws std::logic_error if the history is empty (indicates a caller bug).
    void relabelLastTransaction(TransactionType newType, const std::string& description);

    // ── Display ──────────────────────────────────────────────────────────────
    virtual void displayDetails()          const;
    void         displayTransactionHistory() const;

private:
    // Restores balance and truncates transaction history to a saved snapshot.
    // Accessible only to friend Bank for transfer rollback.
    void rollbackTransaction(std::size_t originalTxnCount, double originalBalance);
};
