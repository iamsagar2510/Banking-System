// Utils.h
// Shared, stateless utility functions used across all layers.
// Centralising these here eliminates the duplicate timestamp logic in
// Account.cpp and Bank.cpp and gives every layer consistent formatting.

#pragma once

#include <string>
#include <cstdint>

namespace Utils {

// ── Formatting ───────────────────────────────────────────────────────────────

// Returns amount formatted to exactly 2 decimal places, e.g. "1234.56"
std::string formatMoney(double amount);

// ── Time ─────────────────────────────────────────────────────────────────────

// Returns current local time as "YYYY-MM-DD HH:MM:SS"
std::string currentTimestamp();

// ── ID generation ────────────────────────────────────────────────────────────

// Generates a unique, monotonically increasing ID.
// prefix : e.g. "TXN", "TRF"
// Example output: "TXN17194321450001"
std::string generateUniqueId(const std::string& prefix);

// ── Input validation ─────────────────────────────────────────────────────────

// Throws std::invalid_argument if value contains '|', '\n', or '\r'.
// These characters would corrupt pipe-delimited persistence records.
void validateField(const std::string& value, const std::string& fieldName);

} // namespace Utils
