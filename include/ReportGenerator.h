#ifndef REPORT_GENERATOR_H
#define REPORT_GENERATOR_H

#include "InventoryManager.h"
#include "StorageManager.h"
#include "TransactionManager.h"
#include <string>

class ReportGenerator {
public:
    static std::string escapeHtml(const std::string& raw);

    static bool generateHtmlReport(const std::string& outputPath,
                                   const InventoryManager& inventory,
                                   const TransactionManager& txManager,
                                   const IntegrityReport& integrity,
                                   std::string& error);
};

#endif
