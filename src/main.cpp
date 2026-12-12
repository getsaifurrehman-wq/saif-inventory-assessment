#include <fstream>
#include "InventoryManager.h"
#include "Money.h"
#include "ReportGenerator.h"
#include "StorageManager.h"
#include "TransactionManager.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace {

const std::string DB_FILE = "data/inventory.db";
const std::string REPORT_FILE = "reports/inventory_report.html";

bool readLineSafe(const std::string& prompt, std::string& out) {
    std::cout << prompt;
    if (!std::getline(std::cin, out)) {
        return false;
    }
    return true;
}

bool readIntSafe(const std::string& prompt, int& out, bool& eof) {
    std::string line;
    if (!readLineSafe(prompt, line)) {
        eof = true;
        return false;
    }
    std::istringstream iss(line);
    char extra;
    if (!(iss >> out) || (iss >> extra)) {
        std::cout << "Invalid integer input.\n";
        return false;
    }
    return true;
}

bool readInt64Safe(const std::string& prompt, int64_t& out, bool& eof) {
    std::string line;
    if (!readLineSafe(prompt, line)) {
        eof = true;
        return false;
    }
    std::istringstream iss(line);
    char extra;
    if (!(iss >> out) || (iss >> extra)) {
        std::cout << "Invalid whole number input.\n";
        return false;
    }
    return true;
}

bool persistOrRollback(const InventoryManager& inv,
                       const TransactionManager& txMgr,
                       const InventoryManager& backupInv,
                       const TransactionManager& backupTxMgr,
                       InventoryManager& liveInv,
                       TransactionManager& liveTxMgr) {
    std::string saveErr;
    if (!StorageManager::saveState(DB_FILE, inv, txMgr, saveErr)) {
        liveInv = backupInv;
        liveTxMgr = backupTxMgr;
        std::cout << "Persistence failed (" << saveErr << "). Operation rolled back.\n";
        return false;
    }
    return true;
}

void printProductsTable(const std::vector<Product>& list) {
    if (list.empty()) {
        std::cout << "No matching products found.\n";
        return;
    }
    std::cout << "\n" << std::left
              << std::setw(7) << "ID"
              << std::setw(18) << "Name"
              << std::setw(15) << "Category"
              << std::setw(14) << "Price (Rs)"
              << std::setw(10) << "Qty"
              << std::setw(10) << "Thresh"
              << "Status\n";
    std::cout << std::string(86, '-') << "\n";
    for (const auto& p : list) {
        std::string status = p.isArchived() ? "Archived" : p.getStockStatusString();
        std::cout << std::left
                  << std::setw(7) << p.getId()
                  << std::setw(18) << p.getName().substr(0, 17)
                  << std::setw(15) << p.getCategory().substr(0, 14)
                  << std::setw(14) << Money::formatMinorUnits(p.getUnitPriceMinor())
                  << std::setw(10) << p.getQuantity()
                  << std::setw(10) << p.getLowStockThreshold()
                  << status << "\n";
    }
}

void printTransactionsTable(const std::vector<Transaction>& txs) {
    if (txs.empty()) {
        std::cout << "No transactions found.\n";
        return;
    }
    std::cout << "\n" << std::left
              << std::setw(7) << "TX"
              << std::setw(7) << "Prod"
              << std::setw(12) << "Type"
              << std::setw(8) << "Prev"
              << std::setw(9) << "Delta"
              << std::setw(8) << "Result"
              << std::setw(12) << "Batch"
              << "Timestamp\n";
    std::cout << std::string(82, '-') << "\n";
    for (const auto& tx : txs) {
        std::string deltaStr = (tx.getQuantityDelta() > 0 ? "+" : "") + std::to_string(tx.getQuantityDelta());
        std::cout << std::left
                  << std::setw(7) << tx.getId()
                  << std::setw(7) << tx.getProductId()
                  << std::setw(12) << tx.getTypeString()
                  << std::setw(8) << tx.getPreviousQuantity()
                  << std::setw(9) << deltaStr
                  << std::setw(8) << tx.getResultingQuantity()
                  << std::setw(12) << (tx.getBatchId().empty() ? "-" : tx.getBatchId())
                  << tx.getTimestamp() << "\n";
    }
}

void seedInitialCatalog(InventoryManager& inv, TransactionManager& txMgr) {
    struct SeedItem {
        int id;
        std::string name;
        std::string desc;
        std::string cat;
        int64_t priceMinor;
        int64_t thresh;
        int64_t initialQty;
    };

    std::vector<SeedItem> seeds = {
        {101, "Laptop", "15-inch business laptop", "Computers", 12000000, 5, 12},
        {102, "Keyboard", "Mechanical wired keyboard", "Accessories", 250000, 5, 4},
        {103, "Mouse", "Wireless optical mouse", "Accessories", 150000, 5, 20},
        {104, "Monitor", "24-inch IPS display", "Displays", 3500000, 5, 8},
        {105, "Headphones", "Noise-isolating headset", "Audio", 500000, 5, 0},
        {106, "Printer", "Laser office printer", "Office", 2800000, 5, 3},
        {107, "USB Drive", "64GB USB 3.0 flash drive", "Storage", 120000, 5, 15},
        {108, "Speakers", "Stereo desktop speakers", "Audio", 450000, 5, 6},
        {109, "Webcam", "1080p HD USB webcam", "Accessories", 650000, 5, 5},
        {110, "Charger", "65W USB-C fast charger", "Accessories", 200000, 5, 10}
    };

    std::string err;
    for (const auto& s : seeds) {
        Product p(s.id, s.name, s.desc, s.cat, s.priceMinor, s.thresh);
        inv.addProduct(p, err);
        if (s.initialQty > 0) {
            txMgr.recordReceipt(inv, s.id, s.initialQty, "Initial opening stock", "INIT-SEED", err);
        }
    }
}

}

int main() {
    InventoryManager inventory;
    TransactionManager txManager;
    IntegrityReport integrity;

    std::ifstream checkFile(DB_FILE);
    bool dbExists = checkFile.good();
    checkFile.close();

    if (dbExists) {
        if (!StorageManager::loadState(DB_FILE, inventory, txManager, integrity)) {
            std::cout << "CRITICAL STORAGE ERROR:\n";
            for (const auto& e : integrity.errors) {
                std::cout << " - " << e << "\n";
            }
            std::cout << "Refusing to overwrite damaged data. Please inspect " << DB_FILE << ".\n";
            return 1;
        }
        for (const auto& w : integrity.warnings) {
            std::cout << "RECOVERY WARNING: " << w << "\n";
        }
    } else {
        seedInitialCatalog(inventory, txManager);
        std::string initErr;
        if (!StorageManager::saveState(DB_FILE, inventory, txManager, initErr)) {
            std::cout << "Initial persistence warning: " << initErr << "\n";
        }
    }

    bool eof = false;
    int choice = 0;

    while (!eof) {
        std::cout << "\n===== ADVANCED INVENTORY & TRANSACTION SYSTEM (SAIF-007) =====\n"
                  << "1. Create Product\n"
                  << "2. Modify Product\n"
                  << "3. Archive / Unarchive Product\n"
                  << "4. List / Sort Products\n"
                  << "5. Search / Filter Products\n"
                  << "6. Record Stock Receipt\n"
                  << "7. Record Stock Issuance\n"
                  << "8. Record Stock Adjustment\n"
                  << "9. Process Atomic Batch Transaction\n"
                  << "10. View Transaction History\n"
                  << "11. Inventory Summary & Category Valuation\n"
                  << "12. Verify / Reconstruct Inventory Integrity\n"
                  << "13. Generate HTML Audit Report\n"
                  << "0. Exit\n";

        if (!readIntSafe("Select option: ", choice, eof)) {
            if (eof) break;
            continue;
        }

        if (choice == 0) {
            std::cout << "Exiting application safely.\n";
            break;
        }

        if (choice == 1) {
            int id = 0;
            int64_t priceMinor = 0, threshold = 5;
            std::string name, desc, cat, priceStr;

            if (!readIntSafe("Product ID: ", id, eof)) continue;
            if (!readLineSafe("Name: ", name) ||
                !readLineSafe("Description: ", desc) ||
                !readLineSafe("Category: ", cat) ||
                !readLineSafe("Unit Price (e.g. 1500.00): ", priceStr)) {
                eof = true;
                break;
            }
            if (!Money::parseMinorUnits(priceStr, priceMinor)) {
                std::cout << "Invalid monetary value.\n";
                continue;
            }
            if (!readInt64Safe("Low-stock threshold: ", threshold, eof)) continue;

            try {
                Product p(id, name, desc, cat, priceMinor, threshold);
                InventoryManager backupInv = inventory;
                std::string err;
                if (!inventory.addProduct(p, err)) {
                    std::cout << "Error: " << err << "\n";
                    continue;
                }
                if (persistOrRollback(inventory, txManager, backupInv, txManager, inventory, txManager)) {
                    std::cout << "Product created with 0 initial stock.\n";
                }
            } catch (const std::exception& ex) {
                std::cout << "Validation Error: " << ex.what() << "\n";
            }
        } else if (choice == 2) {
            int id = 0;
            int64_t priceMinor = 0, threshold = 5;
            std::string name, desc, cat, priceStr;

            if (!readIntSafe("Product ID to modify: ", id, eof)) continue;
            if (!inventory.productExists(id)) {
                std::cout << "Product not found.\n";
                continue;
            }
            if (!readLineSafe("New Name: ", name) ||
                !readLineSafe("New Description: ", desc) ||
                !readLineSafe("New Category: ", cat) ||
                !readLineSafe("New Unit Price (e.g. 1500.00): ", priceStr)) {
                eof = true;
                break;
            }
            if (!Money::parseMinorUnits(priceStr, priceMinor)) {
std::cout << "Invalid monetary value.\n";
continue;
}
if (!readInt64Safe("New Low-stock threshold: ", threshold, eof)) continue;
InventoryManager backupInv = inventory;
std::string err;
if (!inventory.updateProduct(id, name, desc, cat, priceMinor, threshold, err)) {
std::cout << "Error: " << err << "\n";
continue;
}
if (persistOrRollback(inventory, txManager, backupInv, txManager, inventory, txManager)) {
std::cout << "Product updated successfully.\n";
}
} else if (choice == 3) {
int id = 0, action = 0;
if (!readIntSafe("Product ID: ", id, eof)) continue;
if (!readIntSafe("1 = Archive, 2 = Unarchive: ", action, eof)) continue;
InventoryManager backupInv = inventory;
std::string err;
bool ok = (action == 1) ? inventory.archiveProduct(id, err) : inventory.unarchiveProduct(id, err);
if (!ok) {
std::cout << "Error: " << err << "\n";
continue;
}
if (persistOrRollback(inventory, txManager, backupInv, txManager, inventory, txManager)) {
std::cout << "Archive status updated.\n";
}
} else if (choice == 4) {
int sortOpt = 1, dirOpt = 1, incArch = 0;
if (!readIntSafe("Sort by (1=ID, 2=Name, 3=Category, 4=Price, 5=Qty): ", sortOpt, eof)) continue;
if (!readIntSafe("Order (1=Asc, 2=Desc): ", dirOpt, eof)) continue;
if (!readIntSafe("Include archived? (0=No, 1=Yes): ", incArch, eof)) continue;
ProductSortField field = ProductSortField::Id;
if (sortOpt == 2) field = ProductSortField::Name;
else if (sortOpt == 3) field = ProductSortField::Category;
else if (sortOpt == 4) field = ProductSortField::Price;
else if (sortOpt == 5) field = ProductSortField::Quantity;
auto list = inventory.sortProducts(inventory.getAllProducts(incArch == 1), field, dirOpt != 2);
printProductsTable(list);
} else if (choice == 5) {
int mode = 1;
if (!readIntSafe("1=Search keyword, 2=Filter category, 3=Low stock, 4=Out of stock: ", mode, eof)) continue;
if (mode == 1) {
std::string q;
if (!readLineSafe("Search query: ", q)) { eof = true; break; }
printProductsTable(inventory.searchProducts(q, true));
} else if (mode == 2) {
std::string cat;
if (!readLineSafe("Category: ", cat)) { eof = true; break; }
printProductsTable(inventory.filterByCategory(cat, false));
} else if (mode == 3) {
printProductsTable(inventory.getLowStockProducts());
} else if (mode == 4) {
printProductsTable(inventory.getOutOfStockProducts());
}
} else if (choice == 6 || choice == 7 || choice == 8) {
int id = 0;
int64_t qty = 0;
std::string desc, ref;
if (!readIntSafe("Product ID: ", id, eof)) continue;
if (!readInt64Safe(choice == 8 ? "Adjustment Delta (+ or -): " : "Quantity: ", qty, eof)) continue;
if (!readLineSafe("Description: ", desc) || !readLineSafe("Reference: ", ref)) {
eof = true;
break;
}
InventoryManager backupInv = inventory;
TransactionManager backupTx = txManager;
std::string err;
bool ok = false;
if (choice == 6) ok = txManager.recordReceipt(inventory, id, qty, desc, ref, err);
else if (choice == 7) ok = txManager.recordIssuance(inventory, id, qty, desc, ref, err);
else ok = txManager.recordAdjustment(inventory, id, qty, desc, ref, err);
if (!ok) {
std::cout << "Transaction rejected: " << err << "\n";
continue;
}
if (persistOrRollback(inventory, txManager, backupInv, backupTx, inventory, txManager)) {
std::cout << "Transaction committed successfully.\n";
}
} else if (choice == 9) {
int count = 0;
if (!readIntSafe("Number of movements in batch: ", count, eof)) continue;
if (count <= 0) {
std::cout << "Batch must contain at least 1 item.\n";
continue;
}
std::vector<BatchItemRequest> items;
bool inputOk = true;
for (int i = 0; i < count; ++i) {
std::cout << "-- Item #" << (i + 1) << " --\n";
int pid = 0, tOpt = 0;
int64_t qty = 0;
std::string desc, ref;
if (!readIntSafe("Product ID: ", pid, eof) ||
!readIntSafe("Type (1=Receipt, 2=Issuance, 3=Adjustment): ", tOpt, eof) ||
!readInt64Safe("Quantity / Delta: ", qty, eof)) {
inputOk = false;
break;
}
if (!readLineSafe("Description: ", desc) || !readLineSafe("Reference: ", ref)) {
eof = true;
inputOk = false;
break;
}
TransactionType type = TransactionType::Receipt;
if (tOpt == 2) type = TransactionType::Issuance;
else if (tOpt == 3) type = TransactionType::Adjustment;
else if (tOpt != 1) {
std::cout << "Invalid transaction type.\n";
inputOk = false;
break;
}
items.push_back({pid, type, qty, desc, ref});
}
if (!inputOk) continue;
InventoryManager backupInv = inventory;
TransactionManager backupTx = txManager;
std::string batchId, err;
if (!txManager.processBatch(inventory, items, batchId, err)) {
std::cout << "Atomic Batch Rejected: " << err << "\n";
continue;
}
if (persistOrRollback(inventory, txManager, backupInv, backupTx, inventory, txManager)) {
std::cout << "Batch committed atomically. Batch ID: " << batchId << "\n";
}
} else if (choice == 10) {
int mode = 1;
if (!readIntSafe("1 = All transactions, 2 = By Product ID: ", mode, eof)) continue;
if (mode == 1) {
printTransactionsTable(txManager.getAllTransactions());
} else {
int pid = 0;
if (!readIntSafe("Product ID: ", pid, eof)) continue;
printTransactionsTable(txManager.getProductTransactions(pid));
}
} else if (choice == 11) {
int64_t totalVal = 0;
std::string valErr;
bool valOk = inventory.getTotalInventoryValuation(totalVal, valErr);
std::cout << "\n--- Inventory Summary ---\n"
<< "Total Registered: " << inventory.getTotalRegisteredCount() << "\n"
<< "Active Products:  " << inventory.getActiveProductCount() << "\n"
<< "Archived:         " << inventory.getArchivedProductCount() << "\n"
<< "Available Stock:  " << inventory.getTotalAvailableStock() << "\n"
<< "Total Valuation:  Rs. " << (valOk ? Money::formatMinorUnits(totalVal) : valErr) << "\n";
bool catOverflow = false;
auto cats = inventory.getCategorySummaries(catOverflow);
std::cout << "\n--- Category Breakdown ---\n";
for (const auto& c : cats) {
std::cout << c.category << " | Active: " << c.activeProducts
<< " | Stock: " << c.totalQuantity
<< " | Low: " << c.lowStockCount
<< " | Out: " << c.outOfStockCount
<< " | Value: Rs. " << Money::formatMinorUnits(c.totalValuationMinor) << "\n";
}
} else if (choice == 12) {
int repair = 0;
if (!readIntSafe("Auto-repair mismatches from transaction log? (0=Verify Only, 1=Auto-Repair): ", repair, eof)) continue;
InventoryManager backupInv = inventory;
integrity = StorageManager::verifyAndReconstruct(inventory, txManager, repair == 1);
if (integrity.requiresManualIntervention) {
std::cout << "INTEGRITY FAILURE (Manual intervention required):\n";
for (const auto& e : integrity.errors) std::cout << " - " << e << "\n";
} else if (!integrity.warnings.empty()) {
for (const auto& w : integrity.warnings) std::cout << "WARNING: " << w << "\n";
if (repair == 1) {
persistOrRollback(inventory, txManager, backupInv, txManager, inventory, txManager);
}
} else {
std::cout << "Integrity check passed: 100% consistent.\n";
}
} else if (choice == 13) {
std::string repErr;
if (ReportGenerator::generateHtmlReport(REPORT_FILE, inventory, txManager, integrity, repErr)) {
std::cout << "HTML report generated at: " << REPORT_FILE << "\n";
} else {
std::cout << "Report generation failed: " << repErr << "\n";
}
} else {
std::cout << "Invalid option.\n";
}
}
return 0;
}