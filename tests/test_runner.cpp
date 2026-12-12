#include "InventoryManager.h"
#include <iterator>
#include "Money.h"
#include "ReportGenerator.h"
#include "StorageManager.h"
#include "TransactionManager.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {

int testsPassed = 0;
int testsFailed = 0;

void assertTrue(bool condition, const std::string& testName, const std::string& detail = "") {
    if (condition) {
        testsPassed++;
        std::cout << "[PASS] " << testName << "\n";
    } else {
        testsFailed++;
        std::cout << "[FAIL] " << testName << (detail.empty() ? "" : " -> " + detail) << "\n";
    }
}

void test01_ProductCreation() {
    InventoryManager inv;
    std::string err;
    Product p(1, "Laptop", "Gaming laptop", "Computers", 15000000, 3);
    bool ok = inv.addProduct(p, err);
    const Product* stored = inv.findProduct(1);
    assertTrue(ok && stored != nullptr && stored->getQuantity() == 0 && stored->getStockStatus() == StockStatus::OutOfStock,
               "T01: Successful product creation begins with zero stock");
}

void test02_DuplicateProductRejection() {
    InventoryManager inv;
    std::string err;
    inv.addProduct(Product(1, "Laptop", "Desc", "Computers", 10000, 5), err);
    bool dupOk = inv.addProduct(Product(1, "Mouse", "Desc", "Accessories", 2000, 5), err);
    assertTrue(!dupOk && inv.getTotalRegisteredCount() == 1,
               "T02: Duplicate product ID rejection");
}

void test03_InvalidProductInfo() {
    bool threwEmptyName = false;
    try {
        Product p(1, "", "Desc", "Cat", 1000, 5);
    } catch (const std::invalid_argument&) {
        threwEmptyName = true;
    }

    bool threwNegPrice = false;
    try {
        Product p(2, "Item", "Desc", "Cat", -50, 5);
    } catch (const std::invalid_argument&) {
        threwNegPrice = true;
    }

    int64_t parsed = 0;
    bool badMoney = Money::parseMinorUnits("12.345", parsed);
    assertTrue(threwEmptyName && threwNegPrice && !badMoney,
               "T03: Invalid product information and monetary format rejection");
}

void test04_ValidStockReceipt() {
    InventoryManager inv;
    TransactionManager tx;
    std::string err;
    inv.addProduct(Product(1, "Keyboard", "Desc", "Accessories", 250000, 5), err);
    bool ok = tx.recordReceipt(inv, 1, 10, "Supplier delivery", "PO-100", err);
    assertTrue(ok && inv.findProduct(1)->getQuantity() == 10 && tx.getAllTransactions().size() == 1,
               "T04: Valid stock receipt updates quantity and logs transaction");
}

void test05_ValidStockIssuance() {
    InventoryManager inv;
    TransactionManager tx;
    std::string err;
    inv.addProduct(Product(1, "Keyboard", "Desc", "Accessories", 250000, 5), err);
    tx.recordReceipt(inv, 1, 10, "Init", "PO-1", err);
    bool ok = tx.recordIssuance(inv, 1, 6, "Customer order", "SO-1", err);
    const Product* p = inv.findProduct(1);
    assertTrue(ok && p->getQuantity() == 4 && p->getStockStatus() == StockStatus::LowStock,
               "T05: Valid stock issuance reduces quantity and updates status to Low Stock");
}

void test06_InsufficientStockRejection() {
    InventoryManager inv;
    TransactionManager tx;
    std::string err;
    inv.addProduct(Product(1, "Mouse", "Desc", "Accessories", 150000, 5), err);
    tx.recordReceipt(inv, 1, 5, "Init", "PO-1", err);
    bool ok = tx.recordIssuance(inv, 1, 6, "Too large", "SO-2", err);
    assertTrue(!ok && inv.findProduct(1)->getQuantity() == 5 && tx.getAllTransactions().size() == 1,
               "T06: Insufficient stock issuance rejected without altering state");
}

void test07_InvalidStockAdjustments() {
    InventoryManager inv;
    TransactionManager tx;
    std::string err;
    inv.addProduct(Product(1, "Monitor", "Desc", "Displays", 3500000, 5), err);
    tx.recordReceipt(inv, 1, 3, "Init", "PO-1", err);
    bool zeroAdj = tx.recordAdjustment(inv, 1, 0, "Zero", "ADJ-1", err);
    bool negBelowZero = tx.recordAdjustment(inv, 1, -4, "Too negative", "ADJ-2", err);
    bool validNeg = tx.recordAdjustment(inv, 1, -2, "Damaged unit", "ADJ-3", err);
    assertTrue(!zeroAdj && !negBelowZero && validNeg && inv.findProduct(1)->getQuantity() == 1,
               "T07: Invalid stock adjustments rejected and valid negative adjustment accepted");
}

void test08_NumericOverflowProtection() {
    int64_t res = 0;
    int64_t maxVal = std::numeric_limits<int64_t>::max();
    bool addOverflow = Money::safeAdd(maxVal - 5, 10, res);
    bool mulOverflow = Money::safeMultiply(maxVal / 2, 3, res);

    InventoryManager inv;
    TransactionManager tx;
    std::string err;
    inv.addProduct(Product(1, "Gold Server", "Desc", "Hardware", maxVal / 2, 1), err);
    tx.recordReceipt(inv, 1, 3, "Init", "PO-1", err);
    int64_t totalVal = 0;
    bool valOk = inv.getTotalInventoryValuation(totalVal, err);

    assertTrue(!addOverflow && !mulOverflow && !valOk,
               "T08: Numeric overflow protection in arithmetic and valuation");
}

void test09_SuccessfulBatchProcessing() {
    InventoryManager inv;
    TransactionManager tx;
    std::string err, batchId;
    inv.addProduct(Product(1, "P1", "D", "C", 1000, 2), err);
    inv.addProduct(Product(2, "P2", "D", "C", 2000, 2), err);

    std::vector<BatchItemRequest> items = {
        {1, TransactionType::Receipt, 10, "Batch in", "B1"},
        {2, TransactionType::Receipt, 8, "Batch in", "B1"},
        {1, TransactionType::Issuance, 3, "Batch out", "B1"}
    };
    bool ok = tx.processBatch(inv, items, batchId, err);
    assertTrue(ok && !batchId.empty() && inv.findProduct(1)->getQuantity() == 7 && inv.findProduct(2)->getQuantity() == 8,
               "T09: Successful atomic batch processing commits all items with shared batch ID");
}

void test10_CompleteRejectionOfInvalidBatch() {
    InventoryManager inv;
    TransactionManager tx;
    std::string err, batchId;
    inv.addProduct(Product(1, "P1", "D", "C", 1000, 2), err);
    inv.addProduct(Product(2, "P2", "D", "C", 2000, 2), err);
    tx.recordReceipt(inv, 1, 5, "Seed", "S1", err);

    std::vector<BatchItemRequest> items = {
        {1, TransactionType::Receipt, 10, "Valid step 1", "B2"},
        {2, TransactionType::Receipt, 5, "Valid step 2", "B2"},
        {2, TransactionType::Issuance, 99, "Invalid step 3", "B2"}
    };
    bool ok = tx.processBatch(inv, items, batchId, err);
    assertTrue(!ok && inv.findProduct(1)->getQuantity() == 5 && inv.findProduct(2)->getQuantity() == 0 && tx.getAllTransactions().size() == 1,
               "T10: Complete rejection of invalid batch leaves prior state untouched");
}

void test11_CumulativeBatchValidationSameProduct() {
    InventoryManager inv;
    TransactionManager tx;
    std::string err, batchId;
    inv.addProduct(Product(1, "P1", "D", "C", 1000, 2), err);
    tx.recordReceipt(inv, 1, 10, "Seed", "S1", err);

    std::vector<BatchItemRequest> items = {
        {1, TransactionType::Issuance, 6, "First out", "B3"},
        {1, TransactionType::Issuance, 6, "Cumulative exceeds 10", "B3"}
    };
    bool ok = tx.processBatch(inv, items, batchId, err);
    assertTrue(!ok && inv.findProduct(1)->getQuantity() == 10,
               "T11: Cumulative validation across multiple movements on same product");
}

void test12_StorageAndRestart() {
    const std::string path = "data/test_restart.db";
    std::remove(path.c_str());

    InventoryManager inv1;
    TransactionManager tx1;
    std::string err;
    inv1.addProduct(Product(10, "Router|WiFi", "Dual-band\nrouter", "Networking", 850000, 3), err);
    tx1.recordReceipt(inv1, 10, 7, "Initial", "R1", err);
    bool saved = StorageManager::saveState(path, inv1, tx1, err);

    InventoryManager inv2;
    TransactionManager tx2;
    IntegrityReport rep;
    bool loaded = StorageManager::loadState(path, inv2, tx2, rep);
    const Product* p = inv2.findProduct(10);
    std::remove(path.c_str());

    assertTrue(saved && loaded && p != nullptr && p->getQuantity() == 7 && p->getName() == "Router|WiFi" && tx2.getAllTransactions().size() == 1,
               "T12: Successful persistent storage, escaping, and state reconstruction on restart");
}

void test13_MalformedStorageRecords() {
    const std::string path = "data/test_malformed.db";
    {
        std::ofstream out(path);
        out << "SAIF_INVENTORY_DB|1\n"
            << "COUNTS|1|0\n"
            << "PROD|1|BrokenRecordWithoutAllFields\n"
            << "END|1|0\n";
    }
    InventoryManager inv;
    TransactionManager tx;
    IntegrityReport rep;
    bool loaded = StorageManager::loadState(path, inv, tx, rep);
    std::remove(path.c_str());
    assertTrue(!loaded && rep.requiresManualIntervention,
               "T13: Malformed storage records rejected safely");
}

void test14_DuplicateTransactionRecords() {
    const std::string path = "data/test_dup_tx.db";
    {
        std::ofstream out(path);
        out << "SAIF_INVENTORY_DB|1\n"
            << "COUNTS|1|2\n"
            << "PROD|1|Item|Desc|Cat|1000|2|10|0\n"
            << "TX|1|1|RECEIPT|0|5|5|D1|R1||2026-12-11 10:00:00\n"
            << "TX|1|1|RECEIPT|5|5|10|D2|R2||2026-12-11 10:01:00\n"
            << "END|1|2\n";
    }
    InventoryManager inv;
    TransactionManager tx;
    IntegrityReport rep;
    bool loaded = StorageManager::loadState(path, inv, tx, rep);
    std::remove(path.c_str());
    assertTrue(!loaded && rep.requiresManualIntervention,
               "T14: Duplicate transaction IDs in storage detected and rejected");
}

void test15_InvalidTransactionReferences() {
    const std::string path = "data/test_bad_ref.db";
    {
        std::ofstream out(path);
        out << "SAIF_INVENTORY_DB|1\n"
            << "COUNTS|1|1\n"
            << "PROD|1|Item|Desc|Cat|1000|2|0|0\n"
            << "TX|1|999|RECEIPT|0|5|5|D1|R1||2026-12-11 10:00:00\n"
            << "END|1|1\n";
    }
    InventoryManager inv;
    TransactionManager tx;
    IntegrityReport rep;
    bool loaded = StorageManager::loadState(path, inv, tx, rep);
std::remove(path.c_str());
assertTrue(!loaded && rep.requiresManualIntervention,
"T15: Invalid product reference in transaction rejected");
}
void test16_SimulatedStorageWriteFailure() {
InventoryManager inv;
TransactionManager tx;
std::string err;
inv.addProduct(Product(1, "Item", "Desc", "Cat", 1000, 2), err);
bool saved = StorageManager::saveState("non_existent_dir_xyz/fail.db", inv, tx, err);
assertTrue(!saved && !err.empty(),
"T16: Simulated storage write failure handled cleanly without crash");
}
void test17_HistoricalTransactionPreservationAndArchivalRule() {
InventoryManager inv;
TransactionManager tx;
std::string err;
inv.addProduct(Product(1, "Item", "Desc", "Cat", 1000, 2), err);
tx.recordReceipt(inv, 1, 5, "In", "R1", err);
bool archWithStock = inv.archiveProduct(1, err);
tx.recordIssuance(inv, 1, 5, "Out", "R2", err);
bool archZeroStock = inv.archiveProduct(1, err);
assertTrue(!archWithStock && archZeroStock && tx.getProductTransactions(1).size() == 2,
"T17: Archival blocked while stock remains and historical transactions preserved");
}
void test18_InventoryReconstruction() {
InventoryManager inv;
TransactionManager tx;
std::string err;
inv.addProduct(Product(1, "SSD", "1TB", "Storage", 1500000, 2), err);
tx.recordReceipt(inv, 1, 12, "In", "R1", err);
tx.recordIssuance(inv, 1, 4, "Out", "R2", err);
inv.findProductMutable(1)->setQuantityInternal(999);
IntegrityReport verifyOnly = StorageManager::verifyAndReconstruct(inv, tx, false);
IntegrityReport repaired = StorageManager::verifyAndReconstruct(inv, tx, true);
assertTrue(!verifyOnly.isValid && repaired.isValid && inv.findProduct(1)->getQuantity() == 8,
"T18: Inventory quantity discrepancy detected and reconstructed from transaction log");
}
void test19_AccurateReportCalculations() {
InventoryManager inv;
TransactionManager tx;
std::string err;
inv.addProduct(Product(1, "A", "D", "Cat1", 10050, 2), err);
inv.addProduct(Product(2, "B", "D", "Cat2", 20000, 5), err);
tx.recordReceipt(inv, 1, 2, "In", "R1", err);
tx.recordReceipt(inv, 2, 3, "In", "R2", err);
int64_t totalVal = 0;
inv.getTotalInventoryValuation(totalVal, err);
bool catOverflow = false;
auto cats = inv.getCategorySummaries(catOverflow);
assertTrue(totalVal == 80100 && !catOverflow && cats.size() == 2 && inv.getTotalAvailableStock() == 5,
"T19: Accurate report calculations for valuation and category summaries");
}
void test20_HtmlSpecialCharacterEscaping() {
const std::string repPath = "reports/test_xss_report.html";
std::remove(repPath.c_str());
InventoryManager inv;
TransactionManager tx;
IntegrityReport integrity;
std::string err;
inv.addProduct(Product(1, "<script>alert('xss')</script>", "A & B \"Quote\"", "Cat>1", 5000, 2), err);
tx.recordReceipt(inv, 1, 4, "Desc ", "Ref&1", err);
bool ok = ReportGenerator::generateHtmlReport(repPath, inv, tx, integrity, err);
std::ifstream in(repPath);
std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
in.close();
std::remove(repPath.c_str());
bool noRawScript = content.find("<script>alert('xss')</script>") == std::string::npos;
bool hasEscaped = content.find("&lt;script&gt;alert(&#39;xss&#39;)&lt;/script&gt;") != std::string::npos;
assertTrue(ok && noRawScript && hasEscaped,
"T20: HTML special characters safely escaped in generated report");
}
}
int main() {
test01_ProductCreation();
test02_DuplicateProductRejection();
test03_InvalidProductInfo();
test04_ValidStockReceipt();
test05_ValidStockIssuance();
test06_InsufficientStockRejection();
test07_InvalidStockAdjustments();
test08_NumericOverflowProtection();
test09_SuccessfulBatchProcessing();
test10_CompleteRejectionOfInvalidBatch();
test11_CumulativeBatchValidationSameProduct();
test12_StorageAndRestart();
test13_MalformedStorageRecords();
test14_DuplicateTransactionRecords();
test15_InvalidTransactionReferences();
test16_SimulatedStorageWriteFailure();
test17_HistoricalTransactionPreservationAndArchivalRule();
test18_InventoryReconstruction();
test19_AccurateReportCalculations();
test20_HtmlSpecialCharacterEscaping();
std::cout << "\nSummary: " << testsPassed << " passed, " << testsFailed << " failed.\n";
return (testsFailed == 0) ? 0 : 1;
}