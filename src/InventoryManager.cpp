#include "InventoryManager.h"
#include "Money.h"
#include <algorithm>
#include <cctype>
#include <map>

namespace {
std::string toLower(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}
}

bool InventoryManager::addProduct(const Product& product, std::string& error) {
    if (products_.find(product.getId()) != products_.end()) {
        error = "Duplicate product ID: " + std::to_string(product.getId());
        return false;
    }
    if (product.getQuantity() != 0) {
        error = "New products must begin with zero stock.";
        return false;
    }
    products_.emplace(product.getId(), product);
    return true;
}

bool InventoryManager::updateProduct(int id,
                                     const std::string& name,
                                     const std::string& description,
                                     const std::string& category,
                                     int64_t unitPriceMinor,
                                     int64_t lowStockThreshold,
                                     std::string& error) {
    Product* p = findProductMutable(id);
    if (!p) {
        error = "Product not found.";
        return false;
    }
    if (!p->updateDetails(name, description, category, unitPriceMinor, lowStockThreshold)) {
        error = "Invalid product attributes provided.";
        return false;
    }
    return true;
}

bool InventoryManager::archiveProduct(int id, std::string& error) {
    Product* p = findProductMutable(id);
    if (!p) {
        error = "Product not found.";
        return false;
    }
    if (p->isArchived()) {
        error = "Product is already archived.";
        return false;
    }
    if (p->getQuantity() != 0) {
        error = "Products with remaining stock cannot be archived.";
        return false;
    }
    p->archive();
    return true;
}

bool InventoryManager::unarchiveProduct(int id, std::string& error) {
    Product* p = findProductMutable(id);
    if (!p) {
        error = "Product not found.";
        return false;
    }
    if (!p->unarchive()) {
        error = "Product is not archived.";
        return false;
    }
    return true;
}

Product* InventoryManager::findProductMutable(int id) {
    auto it = products_.find(id);
    return (it == products_.end()) ? nullptr : &it->second;
}

const Product* InventoryManager::findProduct(int id) const {
    auto it = products_.find(id);
    return (it == products_.end()) ? nullptr : &it->second;
}

bool InventoryManager::productExists(int id) const {
    return products_.find(id) != products_.end();
}

std::vector<Product> InventoryManager::getAllProducts(bool includeArchived) const {
    std::vector<Product> result;
    result.reserve(products_.size());
    for (const auto& pair : products_) {
        if (includeArchived || !pair.second.isArchived()) {
            result.push_back(pair.second);
        }
    }
    return result;
}

std::vector<Product> InventoryManager::searchProducts(const std::string& query, bool includeArchived) const {
    std::vector<Product> result;
    std::string q = toLower(query);
    for (const auto& pair : products_) {
        const Product& p = pair.second;
        if (!includeArchived && p.isArchived()) continue;
        if (std::to_string(p.getId()).find(q) != std::string::npos ||
            toLower(p.getName()).find(q) != std::string::npos ||
            toLower(p.getDescription()).find(q) != std::string::npos ||
            toLower(p.getCategory()).find(q) != std::string::npos) {
            result.push_back(p);
        }
    }
    return result;
}

std::vector<Product> InventoryManager::filterByCategory(const std::string& category, bool includeArchived) const {
    std::vector<Product> result;
    std::string target = toLower(category);
    for (const auto& pair : products_) {
        const Product& p = pair.second;
        if (!includeArchived && p.isArchived()) continue;
        if (toLower(p.getCategory()) == target) {
            result.push_back(p);
        }
    }
    return result;
}

std::vector<Product> InventoryManager::getLowStockProducts() const {
    std::vector<Product> result;
    for (const auto& pair : products_) {
        const Product& p = pair.second;
        if (!p.isArchived() && p.getStockStatus() == StockStatus::LowStock) {
            result.push_back(p);
        }
    }
    return result;
}

std::vector<Product> InventoryManager::getOutOfStockProducts() const {
    std::vector<Product> result;
    for (const auto& pair : products_) {
        const Product& p = pair.second;
        if (!p.isArchived() && p.getStockStatus() == StockStatus::OutOfStock) {
            result.push_back(p);
        }
    }
    return result;
}

std::vector<Product> InventoryManager::sortProducts(std::vector<Product> list,
                                                    ProductSortField field,
                                                    bool ascending) const {
    std::sort(list.begin(), list.end(), [field, ascending](const Product& a, const Product& b) {
        int cmp = 0;
        switch (field) {
            case ProductSortField::Id:
                cmp = (a.getId() < b.getId()) ? -1 : (a.getId() > b.getId() ? 1 : 0);
                break;
            case ProductSortField::Name:
                cmp = a.getName().compare(b.getName());
                break;
            case ProductSortField::Category:
                cmp = a.getCategory().compare(b.getCategory());
                break;
            case ProductSortField::Price:
                cmp = (a.getUnitPriceMinor() < b.getUnitPriceMinor()) ? -1 : (a.getUnitPriceMinor() > b.getUnitPriceMinor() ? 1 : 0);
                break;
            case ProductSortField::Quantity:
                cmp = (a.getQuantity() < b.getQuantity()) ? -1 : (a.getQuantity() > b.getQuantity() ? 1 : 0);
                break;
        }
        if (cmp == 0) cmp = (a.getId() < b.getId()) ? -1 : 1;
        return ascending ? (cmp < 0) : (cmp > 0);
    });
    return list;
}

int InventoryManager::getTotalRegisteredCount() const {
    return static_cast<int>(products_.size());
}

int InventoryManager::getActiveProductCount() const {
    int count = 0;
    for (const auto& pair : products_) {
        if (!pair.second.isArchived()) count++;
    }
    return count;
}

int InventoryManager::getArchivedProductCount() const {
    int count = 0;
    for (const auto& pair : products_) {
        if (pair.second.isArchived()) count++;
    }
    return count;
}

int64_t InventoryManager::getTotalAvailableStock() const {
    int64_t total = 0;
    for (const auto& pair : products_) {
        if (!pair.second.isArchived()) {
            total += pair.second.getQuantity();
        }
    }
    return total;
}

bool InventoryManager::getTotalInventoryValuation(int64_t& totalMinor, std::string& error) const {
    totalMinor = 0;
    for (const auto& pair : products_) {
        const Product& p = pair.second;
        if (p.isArchived()) continue;
        int64_t itemValue = 0;
        if (!Money::safeMultiply(p.getUnitPriceMinor(), p.getQuantity(), itemValue)) {
            error = "Numeric overflow calculating product valuation for ID " + std::to_string(p.getId());
            return false;
        }
        if (!Money::safeAdd(totalMinor, itemValue, totalMinor)) {
            error = "Numeric overflow calculating total inventory valuation.";
            return false;
        }
    }
    return true;
}

std::vector<CategorySummary> InventoryManager::getCategorySummaries(bool& overflowError) const {
    overflowError = false;
    std::map<std::string, CategorySummary> grouped;

    for (const auto& pair : products_) {
        const Product& p = pair.second;
        if (p.isArchived()) continue;

        CategorySummary& cs = grouped[p.getCategory()];
        cs.category = p.getCategory();
        cs.activeProducts++;
        cs.totalQuantity += p.getQuantity();

        if (p.getStockStatus() == StockStatus::LowStock) cs.lowStockCount++;
        if (p.getStockStatus() == StockStatus::OutOfStock) cs.outOfStockCount++;

        int64_t val = 0;
        if (!Money::safeMultiply(p.getUnitPriceMinor(), p.getQuantity(), val) ||
            !Money::safeAdd(cs.totalValuationMinor, val, cs.totalValuationMinor)) {
            overflowError = true;
        }
    }

    std::vector<CategorySummary> result;
    result.reserve(grouped.size());
    for (const auto& kv : grouped) {
        result.push_back(kv.second);
    }
    return result;
}

void InventoryManager::clear() {
    products_.clear();
}

bool InventoryManager::restoreProduct(const Product& product, std::string& error) {
    if (products_.find(product.getId()) != products_.end()) {
        error = "Duplicate product ID during restore: " + std::to_string(product.getId());
        return false;
    }
    if (product.isArchived() && product.getQuantity() != 0) {
        error = "Archived product cannot have non-zero quantity.";
        return false;
    }
    products_.emplace(product.getId(), product);
    return true;
}
