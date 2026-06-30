// SavingsAccount.h
// Savings account — enforces a minimum balance on every withdrawal.
//
// Fix summary vs original:
//   - deposit() / withdraw() are now exception-safe:
//     transaction is built and appended BEFORE the balance is updated,
//     so if any allocation throws, the balance is left unchanged.
//   - Broken ostringstream temporaries replaced by Utils::formatMoney
//   - applyInterest() guards against zero/negative interest
//   - interestRate validated at construction (must be non-negative)

#pragma once

#include "Account.h"

class SavingsAccount : public Account {
private:
    double interestRate;   // Annual rate, e.g. 0.035 = 3.5 %
    double minimumBalance; // Balance may never fall below this value

public:
    SavingsAccount(const std::string& accNum,
                   const std::string& name,
                   const std::string& phone,
                   double             initialBalance,
                   const std::string& date,
                   double             interestRate   = 0.035,
                   double             minimumBalance = 500.0);

    // ── Overrides ────────────────────────────────────────────────────────────
    std::string getAccountType()  const override { return "SAVINGS"; }
    void        deposit(double amount)   override;
    void        withdraw(double amount)  override;
    std::string serialize()       const  override;
    void        displayExtraInfo() const override;

    // ── Getters ──────────────────────────────────────────────────────────────
    double getInterestRate()   const { return interestRate;   }
    double getMinimumBalance() const { return minimumBalance; }

    // Applies accrued interest directly to the balance and records a transaction.
    // No-op if interest would be zero or negative (e.g. zero balance).
    void applyInterest();
};
