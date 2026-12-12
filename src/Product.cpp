#include "Product.h"
#include <stdexcept>

Product::Product(int id,
                 const std::string& name,
                 const std::string& description,
                 const std::string& category,
                 int64_t unitPriceMinor,
                 int64_t lowStockThreshold)
    : id_(id),
      name_(name),
      description_(description),
      category_(category),
      unitPriceMinor_(unitPriceMinor),
      lowStockThreshold_(lowStockThreshold),
      quantity_(0),
      archived_(false) {
    if (id_ <= 0) {
        throw std::invalid_argument("Product ID must be positive.");
    }
    if (name_.empty() || category_.empty()) {
        throw std::invalid_argument("Product name and category cannot be empty.");
    }
    if (unitPriceMinor_ < 0) {
        throw std::invalid_argument("Unit price cannot be negative.");
    }
    if (lowStockThreshold_ < 0) {
        throw std::invalid_argument("Low-stock threshold cannot be negative.");
    }
}

int Product::getId() const { return id_; }
const std::string& Product::getName() const { return name_; }
const std::string& Product::getDescription() const { return description_; }
const std::string& Product::getCategory() const { return category_; }
int64_t Product::getUnitPriceMinor() const { return unitPriceMinor_; }
int64_t Product::getLowStockThreshold() const { return lowStockThreshold_; }
int64_t Product::getQuantity() const { return quantity_; }
bool Product::isArchived() const { return archived_; }

StockStatus Product::getStockStatus() const {
    if (quantity_ == 0) return StockStatus::OutOfStock;
    if (quantity_ <= lowStockThreshold_) return StockStatus::LowStock;
    return StockStatus::InStock;
}

std::string Product::getStockStatusString() const {
    switch (getStockStatus()) {
        case StockStatus::OutOfStock: return "Out of Stock";
        case StockStatus::LowStock:   return "Low Stock";
        case StockStatus::InStock:    return "In Stock";
    }
    return "Unknown";
}

bool Product::updateDetails(const std::string& name,
                            const std::string& description,
                            const std::string& category,
                            int64_t unitPriceMinor,
                            int64_t lowStockThreshold) {
    if (name.empty() || category.empty() || unitPriceMinor < 0 || lowStockThreshold < 0) {
        return false;
    }
    name_ = name;
    description_ = description;
    category_ = category;
    unitPriceMinor_ = unitPriceMinor;
    lowStockThreshold_ = lowStockThreshold;
    return true;
}

bool Product::archive() {
    if (quantity_ != 0 || archived_) {
        return false;
    }
    archived_ = true;
    return true;
}

bool Product::unarchive() {
    if (!archived_) return false;
    archived_ = false;
    return true;
}

bool Product::setQuantityInternal(int64_t newQuantity) {
    if (newQuantity < 0) return false;
    quantity_ = newQuantity;
    return true;
}
