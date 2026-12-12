#ifndef INVENTORY_MANAGER_H
#define INVENTORY_MANAGER_H

#include "Product.h"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

enum class ProductSortField {
    Id,
    Name,
    Category,
    Price,
    Quantity
};

struct CategorySummary {
    std::string category;
    int activeProducts = 0;
    int64_t totalQuantity = 0;
    int64_t totalValuationMinor = 0;
    int lowStockCount = 0;
    int outOfStockCount = 0;
};

class InventoryManager {
private:
    std::unordered_map<int, Product> products_;

public:
    bool addProduct(const Product& product, std::string& error);
    bool updateProduct(int id,
                       const std::string& name,
                       const std::string& description,
                       const std::string& category,
                       int64_t unitPriceMinor,
                       int64_t lowStockThreshold,
                       std::string& error);

    bool archiveProduct(int id, std::string& error);
    bool unarchiveProduct(int id, std::string& error);

    Product* findProductMutable(int id);
    const Product* findProduct(int id) const;
    bool productExists(int id) const;

    std::vector<Product> getAllProducts(bool includeArchived = false) const;
    std::vector<Product> searchProducts(const std::string& query, bool includeArchived = false) const;
    std::vector<Product> filterByCategory(const std::string& category, bool includeArchived = false) const;
    std::vector<Product> getLowStockProducts() const;
    std::vector<Product> getOutOfStockProducts() const;

    std::vector<Product> sortProducts(std::vector<Product> list,
                                      ProductSortField field,
                                      bool ascending = true) const;

    int getTotalRegisteredCount() const;
    int getActiveProductCount() const;
    int getArchivedProductCount() const;
    int64_t getTotalAvailableStock() const;
    bool getTotalInventoryValuation(int64_t& totalMinor, std::string& error) const;
    std::vector<CategorySummary> getCategorySummaries(bool& overflowError) const;

    void clear();
    bool restoreProduct(const Product& product, std::string& error);
};

#endif
