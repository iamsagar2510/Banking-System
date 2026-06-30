// Transaction.h
// Immutable-by-convention record of a single financial operation.
// Fix summary vs original:
//   - Constructor now validates amount (must be positive and finite)
//   - correlationId field links the two halves of a transfer pair
//   - typeToString throws on invalid enum instead of returning "UNKNOWN"
//   - deserialize handles both 5-field (legacy) and 6-field records

#pragma once

#include <string>

enum class TransactionType {
    DEPOSIT,
    WITHDRAW,
    TRANSFER_IN,    // funds received from another account
    TRANSFER_OUT    // funds sent to another account
};

class Transaction {
private:
    std::string     transactionId;
    TransactionType type;
    double          amount;
    std::string     timestamp;
    std::string     description;
    std::string     correlationId; // shared ID linking TRANSFER_OUT ↔ TRANSFER_IN pair

public:
    // Throws std::invalid_argument if amount is not a positive, finite number.
    Transaction(const std::string& id,
                TransactionType    type,
                double             amount,
                const std::string& timestamp,
                const std::string& description,
                const std::string& correlationId = "");

    // ── Accessors ────────────────────────────────────────────────────────────
    std::string     getTransactionId() const { return transactionId;  }
    TransactionType getType()          const { return type;           }
    double          getAmount()        const { return amount;         }
    std::string     getTimestamp()     const { return timestamp;      }
    std::string     getDescription()   const { return description;    }
    std::string     getCorrelationId() const { return correlationId;  }

    // ── Type helpers ─────────────────────────────────────────────────────────
    // Throws std::invalid_argument for an out-of-range enum value
    static std::string     typeToString(TransactionType t);
    static TransactionType stringToType(const std::string& s);

    // ── Serialization ────────────────────────────────────────────────────────
    // Format: id|type|amount|timestamp|description|correlationId
    std::string        serialize()                        const;
    static Transaction deserialize(const std::string& line);

    void display() const;
};
