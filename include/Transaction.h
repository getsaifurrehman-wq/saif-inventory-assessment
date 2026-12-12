#ifndef TRANSACTION_H
#define TRANSACTION_H

#include <cstdint>
#include <string>

enum class TransactionType {
    Receipt,
    Issuance,
    Adjustment
};

class Transaction {
private:
    int id_;
    int productId_;
    TransactionType type_;
    int64_t previousQuantity_;
    int64_t quantityDelta_;
    int64_t resultingQuantity_;
    std::string description_;
    std::string reference_;
    std::string batchId_;
    std::string timestamp_;

public:
    Transaction(int id,
                int productId,
                TransactionType type,
                int64_t previousQuantity,
                int64_t quantityDelta,
                int64_t resultingQuantity,
                const std::string& description,
                const std::string& reference,
                const std::string& batchId = "",
                const std::string& timestamp = "");

    int getId() const;
    int getProductId() const;
    TransactionType getType() const;
    std::string getTypeString() const;
    int64_t getPreviousQuantity() const;
    int64_t getQuantityDelta() const;
    int64_t getResultingQuantity() const;
    const std::string& getDescription() const;
    const std::string& getReference() const;
    const std::string& getBatchId() const;
    const std::string& getTimestamp() const;

    static std::string currentTimestamp();
    static std::string typeToString(TransactionType type);
    static bool stringToType(const std::string& str, TransactionType& outType);
};

#endif
