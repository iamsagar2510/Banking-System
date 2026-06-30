// Utils.cpp

#include "Utils.h"

#include <sstream>
#include <iomanip>
#include <chrono>
#include <ctime>
#include <atomic>
#include <stdexcept>

namespace Utils {

// ── Formatting ───────────────────────────────────────────────────────────────

std::string formatMoney(double amount) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << amount;
    return oss.str();
}

// ── Time ─────────────────────────────────────────────────────────────────────

std::string currentTimestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[20];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);
    return std::string(buf);
}

// ── ID generation ────────────────────────────────────────────────────────────

std::string generateUniqueId(const std::string& prefix) {
    // Monotonic counter prevents collisions within the same millisecond
    static std::atomic<uint64_t> counter{0};
    auto epoch = std::chrono::system_clock::now().time_since_epoch();
    uint64_t ms  = std::chrono::duration_cast<std::chrono::milliseconds>(epoch).count();
    uint64_t seq = ++counter;

    std::ostringstream oss;
    oss << prefix << ms << std::setw(4) << std::setfill('0') << (seq % 10000);
    return oss.str();
}

// ── Input validation ─────────────────────────────────────────────────────────

void validateField(const std::string& value, const std::string& fieldName) {
    if (value.find('|') != std::string::npos)
        throw std::invalid_argument(fieldName + " must not contain the '|' character.");
    if (value.find('\n') != std::string::npos || value.find('\r') != std::string::npos)
        throw std::invalid_argument(fieldName + " must not contain newline characters.");
}

} // namespace Utils
