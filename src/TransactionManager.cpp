#include "TransactionManager.h"
#include "Money.h"
#include <iomanip>
#include <map>
#include <sstream>
#include <unordered_map>

bool TransactionManager::computeNewQuantity(int64_t currentQty,
                                            TransactionType type,
                                            int64_t delta,
                                            int64_t& outNewQty,
                                            std::string& error) const {
    if (type == TransactionType::Receipt) {
        if (delta <= 0) {
            error = "Receipt quantity must be greater than zero.";
            return false;
        }
        if (!Money::safeAdd(currentQty, delta, outNewQty)) {
            error = "Numeric overflow during stock receipt.";
            return false;
        }
        return true;
    }

    if (type == TransactionType::Issuance) {
        if (delta <= 0) {
            error = "Issuance quantity must be greater than zero.";
            return false;
        }
        if (delta > currentQty) {
            error = "Insufficient stock available for issuance.";
            return false;
        }
        outNewQty = currentQty - delta;
        return true;
    }

    if (type == TransactionType::Adjustment) {
        if (delta == 0) {
            error = "Adjustment quantity cannot be zero.";
            return false;
        }
        if (!Money::safeAdd(currentQty, delta, outNewQty)) {
            error = "Numeric overflow during stock adjustment.";
            return false;
        }
        if (outNewQty < 0) {
            error = "Stock adjustment cannot result in negative quantity.";
            return false;
        }
        return true;
    }

    error = "Unsupported transaction type.";
    return false;
}

bool TransactionManager::recordReceipt(InventoryManager& inventory,
                                       int productId,
                                       int64_t quantity,
                                       const std::string& description,
                                       const std::string& reference,
                                       std::string& error) {
    BatchItemRequest req{productId, TransactionType::Receipt, quantity, description, reference};
    std::string dummyBatch;
    Product* p = inventory.findProductMutable(productId);
    if (!p) {
        error = "Product not found.";
        return false;
    }
    if (p->isArchived()) {
        error = "Cannot process transactions for an archived product.";
        return false;
    }
    int64_t prevQty = p->getQuantity();
    int64_t newQty = 0;
    if (!computeNewQuantity(prevQty, TransactionType::Receipt, quantity, newQty, error)) {
        return false;
    }
    p->setQuantityInternal(newQty);
    transactions_.emplace_back(nextTransactionId_++, productId, TransactionType::Receipt,
                               prevQty, quantity, newQty, description, reference, "", "");
    return true;
}

bool TransactionManager::recordIssuance(InventoryManager& inventory,
                                        int productId,
                                        int64_t quantity,
                                        const std::string& description,
                                        const std::string& reference,
                                        std::string& error) {
    Product* p = inventory.findProductMutable(productId);
    if (!p) {
        error = "Product not found.";
        return false;
    }
    if (p->isArchived()) {
        error = "Cannot process transactions for an archived product.";
        return false;
    }
    int64_t prevQty = p->getQuantity();
    int64_t newQty = 0;
    if (!computeNewQuantity(prevQty, TransactionType::Issuance, quantity, newQty, error)) {
        return false;
    }
    p->setQuantityInternal(newQty);
    transactions_.emplace_back(nextTransactionId_++, productId, TransactionType::Issuance,
                               prevQty, -quantity, newQty, description, reference, "", "");
    return true;
}

bool TransactionManager::recordAdjustment(InventoryManager& inventory,
                                          int productId,
                                          int64_t delta,
                                          const std::string& description,
                                          const std::string& reference,
                                          std::string& error) {
    Product* p = inventory.findProductMutable(productId);
    if (!p) {
        error = "Product not found.";
        return false;
    }
    if (p->isArchived()) {
        error = "Cannot process transactions for an archived product.";
        return false;
    }
    int64_t prevQty = p->getQuantity();
    int64_t newQty = 0;
    if (!computeNewQuantity(prevQty, TransactionType::Adjustment, delta, newQty, error)) {
        return false;
    }
    p->setQuantityInternal(newQty);
    transactions_.emplace_back(nextTransactionId_++, productId, TransactionType::Adjustment,
                               prevQty, delta, newQty, description, reference, "", "");
    return true;
}

bool TransactionManager::processBatch(InventoryManager& inventory,
                                        const std::vector<BatchItemRequest>& items,
                                        std::string& outBatchId,
                                        std::string& error) {
    if (items.empty()) {
        error = "Batch cannot be empty.";
        return false;
    }

    std::unordered_map<int, int64_t> simulatedQuantities;
    struct PlannedStep {
        int productId;
        TransactionType type;
        int64_t prevQty;
        int64_t signedDelta;
        int64_t newQty;
        std::string description;
        std::string reference;
    };
    std::vector<PlannedStep> plan;
    plan.reserve(items.size());

    for (size_t i = 0; i < items.size(); ++i) {
        const BatchItemRequest& req = items[i];
        const Product* p = inventory.findProduct(req.productId);
        if (!p) {
            error = "Batch item #" + std::to_string(i + 1) + ": Product ID " + std::to_string(req.productId) + " not found.";
            return false;
        }
        if (p->isArchived()) {
            error = "Batch item #" + std::to_string(i + 1) + ": Product ID " + std::to_string(req.productId) + " is archived.";
            return false;
        }

        if (simulatedQuantities.find(req.productId) == simulatedQuantities.end()) {
            simulatedQuantities[req.productId] = p->getQuantity();
        }

        int64_t currentSimQty = simulatedQuantities[req.productId];
        int64_t nextSimQty = 0;
        std::string stepError;

        if (!computeNewQuantity(currentSimQty, req.type, req.quantityDelta, nextSimQty, stepError)) {
            error = "Batch item #" + std::to_string(i + 1) + " (Product " + std::to_string(req.productId) + "): " + stepError;
            return false;
        }

        int64_t signedDelta = (req.type == TransactionType::Issuance) ? -req.quantityDelta : req.quantityDelta;
        simulatedQuantities[req.productId] = nextSimQty;
        plan.push_back({req.productId, req.type, currentSimQty, signedDelta, nextSimQty, req.description, req.reference});
    }

    std::ostringstream oss;
    oss << "BATCH-" << std::setw(4) << std::setfill('0') << nextBatchNumber_++;
    outBatchId = oss.str();
    std::string batchTime = Transaction::currentTimestamp();

    for (const auto& step : plan) {
        Product* p = inventory.findProductMutable(step.productId);
        p->setQuantityInternal(step.newQty);
        transactions_.emplace_back(nextTransactionId_++, step.productId, step.type,
                                   step.prevQty, step.signedDelta, step.newQty,
                                   step.description, step.reference, outBatchId, batchTime);
    }

    return true;
}

const std::vector<Transaction>& TransactionManager::getAllTransactions() const {
    return transactions_;
}

std::vector<Transaction> TransactionManager::getProductTransactions(int productId) const {
    std::vector<Transaction> result;
    for (const auto& tx : transactions_) {
        if (tx.getProductId() == productId) {
            result.push_back(tx);
        }
    }
    return result;
}

std::vector<Transaction> TransactionManager::getRecentTransactions(size_t limit) const {
    std::vector<Transaction> result;
    if (transactions_.empty() || limit == 0) return result;

    size_t start = (transactions_.size() > limit) ? (transactions_.size() - limit) : 0;
    for (size_t i = transactions_.size(); i > start; --i) {
        result.push_back(transactions_[i - 1]);
    }
    return result;
}

std::vector<BatchSummary> TransactionManager::getBatchSummaries() const {
    std::map<std::string, BatchSummary> batches;
    for (const auto& tx : transactions_) {
        if (tx.getBatchId().empty()) continue;
        BatchSummary& bs = batches[tx.getBatchId()];
        bs.batchId = tx.getBatchId();
        bs.itemCount++;
        bs.timestamp = tx.getTimestamp();
    }
    std::vector<BatchSummary> result;
    for (const auto& kv : batches) {
        result.push_back(kv.second);
    }
    return result;
}

const Transaction* TransactionManager::findTransactionById(int id) const {
    for (const auto& tx : transactions_) {
        if (tx.getId() == id) return &tx;
    }
    return nullptr;
}

void TransactionManager::clear() {
    transactions_.clear();
    nextTransactionId_ = 1;
    nextBatchNumber_ = 1;
}

bool TransactionManager::restoreTransaction(const Transaction& tx, std::string& error) {
    if (findTransactionById(tx.getId()) != nullptr) {
        error = "Duplicate transaction ID: " + std::to_string(tx.getId());
        return false;
    }
    transactions_.push_back(tx);
    if (tx.getId() >= nextTransactionId_) {
        nextTransactionId_ = tx.getId() + 1;
    }
    if (tx.getBatchId().rfind("BATCH-", 0) == 0 && tx.getBatchId().size() > 6) {
        try {
int bNum = std::stoi(tx.getBatchId().substr(6));
if (bNum >= nextBatchNumber_) {
nextBatchNumber_ = bNum + 1;
}
} catch (...) {
}
}
return true;
}