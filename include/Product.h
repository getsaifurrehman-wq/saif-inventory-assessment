#ifndef PRODUCT_H
#define PRODUCT_H

#include <cstdint>
#include <string>

enum class StockStatus {
    OutOfStock,
    LowStock,
    InStock
};

class Product {
private:
    int id_;
    std::string name_;
    std::string description_;
    std::string category_;
    int64_t unitPriceMinor_;
    int64_t lowStockThreshold_;
    int64_t quantity_;
    bool archived_;

public:
    Product(int id,
            const std::string& name,
            const std::string& description,
            const std::string& category,
            int64_t unitPriceMinor,
            int64_t lowStockThreshold = 5);

    int getId() const;
    const std::string& getName() const;
    const std::string& getDescription() const;
    const std::string& getCategory() const;
    int64_t getUnitPriceMinor() const;
    int64_t getLowStockThreshold() const;
    int64_t getQuantity() const;
    bool isArchived() const;

    StockStatus getStockStatus() const;
    std::string getStockStatusString() const;

    bool updateDetails(const std::string& name,
                       const std::string& description,
                       const std::string& category,
                       int64_t unitPriceMinor,
                       int64_t lowStockThreshold);

    bool archive();
    bool unarchive();
    bool setQuantityInternal(int64_t newQuantity);
};

#endif
