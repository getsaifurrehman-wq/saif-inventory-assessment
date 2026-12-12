#include "Transaction.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

Transaction::Transaction(int id,
                         int productId,
                         TransactionType type,
                         int64_t previousQuantity,
                         int64_t quantityDelta,
                         int64_t resultingQuantity,
                         const std::string& description,
                         const std::string& reference,
                         const std::string& batchId,
                         const std::string& timestamp)
    : id_(id),
      productId_(productId),
      type_(type),
      previousQuantity_(previousQuantity),
      quantityDelta_(quantityDelta),
      resultingQuantity_(resultingQuantity),
      description_(description),
      reference_(reference),
      batchId_(batchId),
      timestamp_(timestamp.empty() ? currentTimestamp() : timestamp) {
    if (id_ <= 0) {
        throw std::invalid_argument("Transaction ID must be positive.");
    }
    if (productId_ <= 0) {
        throw std::invalid_argument("Product ID must be positive.");
    }
    if (previousQuantity_ < 0 || resultingQuantity_ < 0) {
        throw std::invalid_argument("Quantities cannot be negative.");
    }
}

int Transaction::getId() const { return id_; }
int Transaction::getProductId() const { return productId_; }
TransactionType Transaction::getType() const { return type_; }
std::string Transaction::getTypeString() const { return typeToString(type_); }
int64_t Transaction::getPreviousQuantity() const { return previousQuantity_; }
int64_t Transaction::getQuantityDelta() const { return quantityDelta_; }
int64_t Transaction::getResultingQuantity() const { return resultingQuantity_; }
const std::string& Transaction::getDescription() const { return description_; }
const std::string& Transaction::getReference() const { return reference_; }
const std::string& Transaction::getBatchId() const { return batchId_; }
const std::string& Transaction::getTimestamp() const { return timestamp_; }

std::string Transaction::currentTimestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t nowTime = std::chrono::system_clock::to_time_t(now);
    std::tm tmBuf{};
#ifdef _WIN32
    localtime_s(&tmBuf, &nowTime);
#else
    localtime_r(&nowTime, &tmBuf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmBuf, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string Transaction::typeToString(TransactionType type) {
    switch (type) {
        case TransactionType::Receipt:    return "RECEIPT";
        case TransactionType::Issuance:   return "ISSUANCE";
        case TransactionType::Adjustment: return "ADJUSTMENT";
    }
    return "UNKNOWN";
}

bool Transaction::stringToType(const std::string& str, TransactionType& outType) {
    if (str == "RECEIPT") {
        outType = TransactionType::Receipt;
        return true;
    }
    if (str == "ISSUANCE") {
        outType = TransactionType::Issuance;
        return true;
    }
    if (str == "ADJUSTMENT") {
        outType = TransactionType::Adjustment;
        return true;
    }
    return false;
}
