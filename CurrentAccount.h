// CurrentAccount.h
// Current (chequing) account with overdraft facility.
//
// Fix summary vs original:
//   - deposit() / withdraw() are now exception-safe (transaction appended first)
//   - chargeMaintenanceFee() now enforces the overdraft limit — previously it
//     could push the balance past the allowed negative floor
//   - Broken ostringstream temporaries replaced by Utils::formatMoney
//   - overdraftLimit and maintenanceFee validated at construction

#pragma once

#include "Account.h"

class CurrentAccount : public Account {
private:
    double overdraftLimit;  // Maximum negative balance permitted, e.g. 1000.00
    double maintenanceFee;  // Monthly fee deducted from the balance

public:
    CurrentAccount(const std::string& accNum,
                   const std::string& name,
                   const std::string& phone,
                   double             initialBalance,
                   const std::string& date,
                   double             overdraftLimit = 1000.0,
                   double             maintenanceFee = 10.0);

    // ── Overrides ────────────────────────────────────────────────────────────
    std::string getAccountType()  const override { return "CURRENT"; }
    void        deposit(double amount)   override;
    void        withdraw(double amount)  override;
    std::string serialize()       const  override;
    void        displayExtraInfo() const override;

    // ── Getters ──────────────────────────────────────────────────────────────
    double getOverdraftLimit() const { return overdraftLimit; }
    double getMaintenanceFee() const { return maintenanceFee; }

    // Deducts the monthly maintenance fee.
    // Throws if the fee would push the balance below -overdraftLimit.
    void chargeMaintenanceFee();
};
