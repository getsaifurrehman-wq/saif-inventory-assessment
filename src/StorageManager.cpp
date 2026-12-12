#include "StorageManager.h"
#include "Money.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace {

std::string escapeField(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '|') out += "\\p";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else out += c;
    }
    return out;
}

bool unescapeField(const std::string& s, std::string& out) {
    out.clear();
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\') {
            if (i + 1 >= s.size()) return false;
            char next = s[++i];
            if (next == '\\') out += '\\';
            else if (next == 'p') out += '|';
            else if (next == 'n') out += '\n';
            else if (next == 'r') out += '\r';
            else return false;
        } else {
            out += s[i];
        }
    }
    return true;
}

std::vector<std::string> splitEscapedLine(const std::string& line) {
    std::vector<std::string> parts;
    std::string current;
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '\\' && i + 1 < line.size()) {
            current += line[i];
            current += line[++i];
        } else if (line[i] == '|') {
            parts.push_back(current);
            current.clear();
        } else {
            current += line[i];
        }
    }
    parts.push_back(current);
    return parts;
}

bool parseIntStrict(const std::string& s, int& out) {
    if (s.empty()) return false;
    std::istringstream iss(s);
    char extra;
    if (!(iss >> out) || (iss >> extra)) return false;
    return true;
}

bool parseInt64Strict(const std::string& s, int64_t& out) {
    if (s.empty()) return false;
    std::istringstream iss(s);
    char extra;
    if (!(iss >> out) || (iss >> extra)) return false;
    return true;
}

}

bool StorageManager::saveState(const std::string& filePath,
                               const InventoryManager& inventory,
                               const TransactionManager& txManager,
                               std::string& error) {
    if (filePath.empty()) {
        error = "Storage file path cannot be empty.";
        return false;
    }

    std::string tempPath = filePath + ".tmp";
    std::ofstream out(tempPath, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        error = "Unable to open temporary storage file for writing: " + tempPath;
        return false;
    }

    auto products = inventory.getAllProducts(true);
    std::sort(products.begin(), products.end(), [](const Product& a, const Product& b) {
        return a.getId() < b.getId();
    });
    const auto& transactions = txManager.getAllTransactions();

    out << "SAIF_INVENTORY_DB|" << FORMAT_VERSION << "\n";
    out << "COUNTS|" << products.size() << "|" << transactions.size() << "\n";

    for (const auto& p : products) {
        out << "PROD|"
            << p.getId() << "|"
            << escapeField(p.getName()) << "|"
            << escapeField(p.getDescription()) << "|"
            << escapeField(p.getCategory()) << "|"
            << p.getUnitPriceMinor() << "|"
            << p.getLowStockThreshold() << "|"
            << p.getQuantity() << "|"
            << (p.isArchived() ? 1 : 0) << "\n";
    }

    for (const auto& tx : transactions) {
        out << "TX|"
            << tx.getId() << "|"
            << tx.getProductId() << "|"
            << tx.getTypeString() << "|"
            << tx.getPreviousQuantity() << "|"
            << tx.getQuantityDelta() << "|"
            << tx.getResultingQuantity() << "|"
            << escapeField(tx.getDescription()) << "|"
            << escapeField(tx.getReference()) << "|"
            << escapeField(tx.getBatchId()) << "|"
            << escapeField(tx.getTimestamp()) << "\n";
    }

    out << "END|" << products.size() << "|" << transactions.size() << "\n";
    out.flush();

    if (out.fail() || out.bad()) {
        out.close();
        std::remove(tempPath.c_str());
        error = "Failed while writing data to temporary storage file.";
        return false;
    }
    out.close();

    std::ifstream verifyIn(tempPath);
    if (!verifyIn.is_open()) {
        std::remove(tempPath.c_str());
        error = "Failed to verify written temporary storage file.";
        return false;
    }
    verifyIn.close();

    std::remove(filePath.c_str());
    if (std::rename(tempPath.c_str(), filePath.c_str()) != 0) {
        std::remove(tempPath.c_str());
        error = "Failed to replace authoritative storage file: " + filePath;
        return false;
    }

    return true;
}

bool StorageManager::loadState(const std::string& filePath,
                               InventoryManager& inventory,
                               TransactionManager& txManager,
                               IntegrityReport& report) {
    report = IntegrityReport{};
    std::ifstream in(filePath);
    if (!in.is_open()) {
        report.isValid = false;
        report.requiresManualIntervention = true;
        report.errors.push_back("Unable to open storage file: " + filePath);
        return false;
    }

    std::string headerLine;
    if (!std::getline(in, headerLine)) {
        report.isValid = false;
        report.requiresManualIntervention = true;
        report.errors.push_back("Storage file is empty or unreadable.");
        return false;
    }

    auto headerParts = splitEscapedLine(headerLine);
    if (headerParts.size() != 2 || headerParts[0] != "SAIF_INVENTORY_DB") {
        report.isValid = false;
        report.requiresManualIntervention = true;
        report.errors.push_back("Invalid storage file header signature.");
        return false;
    }

    int version = 0;
    if (!parseIntStrict(headerParts[1], version) || version != FORMAT_VERSION) {
        report.isValid = false;
        report.requiresManualIntervention = true;
        report.errors.push_back("Unsupported storage format version: " + headerParts[1]);
        return false;
    }

    std::string countsLine;
    if (!std::getline(in, countsLine)) {
        report.isValid = false;
        report.requiresManualIntervention = true;
        report.errors.push_back("Missing record count header.");
        return false;
    }

    auto countParts = splitEscapedLine(countsLine);
    int expectedProducts = 0;
    int expectedTxs = 0;
    if (countParts.size() != 3 || countParts[0] != "COUNTS" ||
        !parseIntStrict(countParts[1], expectedProducts) ||
        !parseIntStrict(countParts[2], expectedTxs) ||
        expectedProducts < 0 || expectedTxs < 0) {
        report.isValid = false;
        report.requiresManualIntervention = true;
        report.errors.push_back("Malformed COUNTS record.");
        return false;
    }

    InventoryManager tempInv;
    TransactionManager tempTx;
    int loadedProducts = 0;
    int loadedTxs = 0;
    bool foundEnd = false;
    int lineNum = 2;

    std::string line;
    while (std::getline(in, line)) {
        lineNum++;
        if (line.empty()) continue;

        auto parts = splitEscapedLine(line);
        if (parts[0] == "PROD") {
            if (parts.size() != 9) {
                report.isValid = false;
                report.requiresManualIntervention = true;
                report.errors.push_back("Malformed PROD record at line " + std::to_string(lineNum));
                return false;
            }
            int id = 0, archivedFlag = 0;
            int64_t priceMinor = 0, threshold = 0, qty = 0;
            std::string name, desc, cat;

            if (!parseIntStrict(parts[1], id) ||
                !unescapeField(parts[2], name) ||
                !unescapeField(parts[3], desc) ||
                !unescapeField(parts[4], cat) ||
                !parseInt64Strict(parts[5], priceMinor) ||
                !parseInt64Strict(parts[6], threshold) ||
                !parseInt64Strict(parts[7], qty) ||
                !parseIntStrict(parts[8], archivedFlag) ||
                (archivedFlag != 0 && archivedFlag != 1)) {
                report.isValid = false;
                report.requiresManualIntervention = true;
                report.errors.push_back("Invalid PROD field values at line " + std::to_string(lineNum));
                return false;
            }

            try {
                Product p(id, name, desc, cat, priceMinor, threshold);
                if (!p.setQuantityInternal(qty)) {
                    report.isValid = false;
                    report.requiresManualIntervention = true;
                    report.errors.push_back("Negative product quantity at line " + std::to_string(lineNum));
                    return false;
                }
                if (archivedFlag == 1 && !p.archive()) {
                    report.isValid = false;
                    report.requiresManualIntervention = true;
                    report.errors.push_back("Archived product has non-zero quantity at line " + std::to_string(lineNum));
                    return false;
                }
                std::string restoreErr;
                if (!tempInv.restoreProduct(p, restoreErr)) {
                    report.isValid = false;
                    report.requiresManualIntervention = true;
                    report.errors.push_back(restoreErr);
                    return false;
                }
                loadedProducts++;
            } catch (const std::exception& ex) {
                report.isValid = false;
                report.requiresManualIntervention = true;
                report.errors.push_back(std::string("PROD validation failed: ") + ex.what());
                return false;
            }
        } else if (parts[0] == "TX") {
            if (parts.size() != 11) {
                report.isValid = false;
                report.requiresManualIntervention = true;
              report.errors.push_back("Malformed TX record at line " + std::to_string(lineNum));
return false;
}
int txId = 0, prodId = 0;
TransactionType txType;
int64_t prevQty = 0, delta = 0, resQty = 0;
std::string desc, ref, batchId, ts;
if (!parseIntStrict(parts[1], txId) ||
!parseIntStrict(parts[2], prodId) ||
!Transaction::stringToType(parts[3], txType) ||
!parseInt64Strict(parts[4], prevQty) ||
!parseInt64Strict(parts[5], delta) ||
!parseInt64Strict(parts[6], resQty) ||
!unescapeField(parts[7], desc) ||
!unescapeField(parts[8], ref) ||
!unescapeField(parts[9], batchId) ||
!unescapeField(parts[10], ts)) {
report.isValid = false;
report.requiresManualIntervention = true;
report.errors.push_back("Invalid TX field values at line " + std::to_string(lineNum));
return false;
}
if (!tempInv.productExists(prodId)) {
report.isValid = false;
report.requiresManualIntervention = true;
report.errors.push_back("Transaction " + std::to_string(txId) + " references nonexistent product ID " + std::to_string(prodId));
return false;
}
try {
Transaction tx(txId, prodId, txType, prevQty, delta, resQty, desc, ref, batchId, ts);
std::string restoreErr;
if (!tempTx.restoreTransaction(tx, restoreErr)) {
report.isValid = false;
report.requiresManualIntervention = true;
report.errors.push_back(restoreErr);
return false;
}
loadedTxs++;
} catch (const std::exception& ex) {
report.isValid = false;
report.requiresManualIntervention = true;
report.errors.push_back(std::string("TX validation failed: ") + ex.what());
return false;
}
} else if (parts[0] == "END") {
int endProd = 0, endTx = 0;
if (parts.size() != 3 ||
!parseIntStrict(parts[1], endProd) ||
!parseIntStrict(parts[2], endTx) ||
endProd != loadedProducts || endTx != loadedTxs ||
loadedProducts != expectedProducts || loadedTxs != expectedTxs) {
report.isValid = false;
report.requiresManualIntervention = true;
report.errors.push_back("Truncated or incomplete storage file detected at END marker.");
return false;
}
foundEnd = true;
break;
} else {
report.isValid = false;
report.requiresManualIntervention = true;
report.errors.push_back("Unknown record tag '" + parts[0] + "' at line " + std::to_string(lineNum));
return false;
}
}
if (!foundEnd) {
report.isValid = false;
report.requiresManualIntervention = true;
report.errors.push_back("Missing END marker; file may have been interrupted during write.");
return false;
}
IntegrityReport reconReport = verifyAndReconstruct(tempInv, tempTx, true);
if (reconReport.requiresManualIntervention) {
report = reconReport;
return false;
}
inventory = std::move(tempInv);
txManager = std::move(tempTx);
report = reconReport;
return true;
}
IntegrityReport StorageManager::verifyAndReconstruct(InventoryManager& inventory,
const TransactionManager& txManager,
bool autoRepairQuantities) {
IntegrityReport report;
std::unordered_map<int, int64_t> computedQty;
std::unordered_set<int> seenTxIds;
for (const auto& p : inventory.getAllProducts(true)) {
computedQty[p.getId()] = 0;
}
for (const auto& tx : txManager.getAllTransactions()) {
if (!seenTxIds.insert(tx.getId()).second) {
report.isValid = false;
report.requiresManualIntervention = true;
report.errors.push_back("Duplicate transaction ID detected: " + std::to_string(tx.getId()));
return report;
}
if (!inventory.productExists(tx.getProductId())) {
report.isValid = false;
report.requiresManualIntervention = true;
report.errors.push_back("Transaction " + std::to_string(tx.getId()) + " references nonexistent product " + std::to_string(tx.getProductId()));
return report;
}
int64_t expectedPrev = computedQty[tx.getProductId()];
if (tx.getPreviousQuantity() != expectedPrev) {
report.isValid = false;
report.requiresManualIntervention = true;
report.errors.push_back("Broken transaction sequence on TX " + std::to_string(tx.getId()) +
": expected previous qty " + std::to_string(expectedPrev) +
", found " + std::to_string(tx.getPreviousQuantity()));
return report;
}
int64_t nextQty = 0;
if (!Money::safeAdd(expectedPrev, tx.getQuantityDelta(), nextQty) ||
nextQty < 0 ||
nextQty != tx.getResultingQuantity()) {
report.isValid = false;
report.requiresManualIntervention = true;
report.errors.push_back("Invalid resulting quantity or negative stock on TX " + std::to_string(tx.getId()));
return report;
}
computedQty[tx.getProductId()] = nextQty;
}
for (const auto& p : inventory.getAllProducts(true)) {
int64_t expected = computedQty[p.getId()];
if (p.getQuantity() != expected) {
if (p.isArchived() && expected != 0) {
report.isValid = false;
report.requiresManualIntervention = true;
report.errors.push_back("Archived product " + std::to_string(p.getId()) + " has reconstructed stock " + std::to_string(expected));
return report;
}
if (autoRepairQuantities) {
Product* mutP = inventory.findProductMutable(p.getId());
mutP->setQuantityInternal(expected);
report.warnings.push_back("Auto-repaired product ID " + std::to_string(p.getId()) +
" quantity from " + std::to_string(p.getQuantity()) +
" to " + std::to_string(expected) + " using transaction log.");
} else {
report.isValid = false;
report.warnings.push_back("Quantity mismatch on product ID " + std::to_string(p.getId()) +
": stored=" + std::to_string(p.getQuantity()) +
", reconstructed=" + std::to_string(expected));
}
}
}
return report;
}