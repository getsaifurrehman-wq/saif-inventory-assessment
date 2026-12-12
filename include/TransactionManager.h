#ifndef TRANSACTION_MANAGER_H
#define TRANSACTION_MANAGER_H

#include "InventoryManager.h"
#include "Transaction.h"
#include <cstdint>
#include <string>
#include <vector>

struct BatchItemRequest {
    int productId;
    TransactionType type;
    int64_t quantityDelta;
    std::string description;
    std::string reference;
};

struct BatchSummary {
    std::string batchId;
    int itemCount = 0;
    std::string timestamp;
};

class TransactionManager {
private:
    std::vector<Transaction> transactions_;
    int nextTransactionId_ = 1;
    int nextBatchNumber_ = 1;

    bool computeNewQuantity(int64_t currentQty,
                            TransactionType type,
                            int64_t delta,
                            int64_t& outNewQty,
                            std::string& error) const;

public:
    bool recordReceipt(InventoryManager& inventory,
                       int productId,
                       int64_t quantity,
                       const std::string& description,
                       const std::string& reference,
                       std::string& error);

    bool recordIssuance(InventoryManager& inventory,
                        int productId,
                        int64_t quantity,
                        const std::string& description,
                        const std::string& reference,
                        std::string& error);

    bool recordAdjustment(InventoryManager& inventory,
                          int productId,
                          int64_t delta,
                          const std::string& description,
                          const std::string& reference,
                          std::string& error);

    bool processBatch(InventoryManager& inventory,
                      const std::vector<BatchItemRequest>& items,
                      std::string& outBatchId,
                      std::string& error);

    const std::vector<Transaction>& getAllTransactions() const;
    std::vector<Transaction> getProductTransactions(int productId) const;
    std::vector<Transaction> getRecentTransactions(size_t limit) const;
    std::vector<BatchSummary> getBatchSummaries() const;
    const Transaction* findTransactionById(int id) const;

    void clear();
    bool restoreTransaction(const Transaction& tx, std::string& error);
};

#endif

