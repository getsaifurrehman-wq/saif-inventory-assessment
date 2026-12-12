#ifndef STORAGE_MANAGER_H
#define STORAGE_MANAGER_H

#include "InventoryManager.h"
#include "TransactionManager.h"
#include <string>
#include <vector>

struct IntegrityReport {
    bool isValid = true;
    bool requiresManualIntervention = false;
    std::vector<std::string> warnings;
    std::vector<std::string> errors;
};

class StorageManager {
public:
    static constexpr int FORMAT_VERSION = 1;

    static bool saveState(const std::string& filePath,
                          const InventoryManager& inventory,
                          const TransactionManager& txManager,
                          std::string& error);

    static bool loadState(const std::string& filePath,
                          InventoryManager& inventory,
                          TransactionManager& txManager,
                          IntegrityReport& report);

    static IntegrityReport verifyAndReconstruct(InventoryManager& inventory,
                                                const TransactionManager& txManager,
                                                bool autoRepairQuantities);
};

#endif
