// Transaction.cpp

#include "Transaction.h"

#include <iostream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <cmath>

// ── Constructor ──────────────────────────────────────────────────────────────

Transaction::Transaction(const std::string& id,
                         TransactionType    type,
                         double             amount,
                         const std::string& timestamp,
                         const std::string& description,
                         const std::string& correlationId)
    : transactionId(id),
      type(type),
      amount(amount),
      timestamp(timestamp),
      description(description),
      correlationId(correlationId)
{
    // Guard: amount must be a positive, finite number
    if (!std::isfinite(amount) || amount <= 0.0)
        throw std::invalid_argument("Transaction amount must be a positive finite number.");
}

// ── Type helpers ─────────────────────────────────────────────────────────────

std::string Transaction::typeToString(TransactionType t) {
    switch (t) {
        case TransactionType::DEPOSIT:      return "DEPOSIT";
        case TransactionType::WITHDRAW:     return "WITHDRAW";
        case TransactionType::TRANSFER_IN:  return "TRANSFER_IN";
        case TransactionType::TRANSFER_OUT: return "TRANSFER_OUT";
    }
    // Reaching here means an invalid enum value was cast from corrupted data
    throw std::invalid_argument("Invalid TransactionType enum value: " +
                                std::to_string(static_cast<int>(t)));
}

TransactionType Transaction::stringToType(const std::string& s) {
    if (s == "DEPOSIT")      return TransactionType::DEPOSIT;
    if (s == "WITHDRAW")     return TransactionType::WITHDRAW;
    if (s == "TRANSFER_IN")  return TransactionType::TRANSFER_IN;
    if (s == "TRANSFER_OUT") return TransactionType::TRANSFER_OUT;
    throw std::invalid_argument("Unknown transaction type: '" + s + "'");
}

// ── Serialization ────────────────────────────────────────────────────────────

// Format: id|type|amount|timestamp|description|correlationId
std::string Transaction::serialize() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << transactionId     << "|"
        << typeToString(type) << "|"
        << amount             << "|"
        << timestamp          << "|"
        << description        << "|"
        << correlationId;
    return oss.str();
}

Transaction Transaction::deserialize(const std::string& line) {
    std::istringstream ss(line);
    std::string id, typeStr, amountStr, ts, desc, corrId;

    if (!std::getline(ss, id,        '|') ||
        !std::getline(ss, typeStr,   '|') ||
        !std::getline(ss, amountStr, '|') ||
        !std::getline(ss, ts,        '|') ||
        !std::getline(ss, desc,      '|'))
    {
        throw std::runtime_error("Malformed transaction record (fewer than 5 fields): " + line);
    }

    // correlationId is optional — old files may omit it
    std::getline(ss, corrId);

    double amount = std::stod(amountStr);

    return Transaction(id, stringToType(typeStr), amount, ts, desc, corrId);
}

// ── Display ──────────────────────────────────────────────────────────────────

void Transaction::display() const {
    std::string typeLabel = typeToString(type);
    std::string arrow = (type == TransactionType::DEPOSIT ||
                         type == TransactionType::TRANSFER_IN) ? "(+)" : "(-)";

    std::cout << "  " << std::left
              << std::setw(20) << transactionId
              << std::setw(16) << typeLabel
              << arrow << " $" << std::fixed << std::setprecision(2)
              << std::setw(12) << amount
              << "  " << timestamp
              << "  " << description;

    if (!correlationId.empty())
        std::cout << "  [ref:" << correlationId << "]";

    std::cout << "\n";
}
