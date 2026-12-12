#include "InventoryManager.h"
#include "ReportGenerator.h"
#include "StorageManager.h"
#include "TransactionManager.h"
#include <chrono>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <vector>

void runBenchmark(int productCount) {
    InventoryManager inv;
    TransactionManager tx;
    std::string err;

    std::vector<std::string> categories = {"Computers", "Accessories", "Displays", "Audio", "Networking", "Storage"};

    for (int i = 1; i <= productCount; ++i) {
        std::string cat = categories[i % categories.size()];
        Product p(i, "Product_" + std::to_string(i), "Synthetic benchmark item", cat, (i % 500 + 1) * 1000, 5);
        inv.addProduct(p, err);
        tx.recordReceipt(inv, i, (i % 25) + 1, "Bulk seed", "BENCH", err);
    }

    auto t1 = std::chrono::high_resolution_clock::now();
    int foundCount = 0;
    for (int i = 1; i <= productCount; ++i) {
        if (inv.findProduct(i) != nullptr) foundCount++;
    }
    auto t2 = std::chrono::high_resolution_clock::now();
    double lookupMs = std::chrono::duration<double, std::milli>(t2 - t1).count();

    auto t3 = std::chrono::high_resolution_clock::now();
    auto sorted = inv.sortProducts(inv.getAllProducts(false), ProductSortField::Price, false);
    auto t4 = std::chrono::high_resolution_clock::now();
    double sortMs = std::chrono::duration<double, std::milli>(t4 - t3).count();

    const std::string repPath = "reports/bench_temp.html";
    IntegrityReport integrity;
    auto t5 = std::chrono::high_resolution_clock::now();
    ReportGenerator::generateHtmlReport(repPath, inv, tx, integrity, err);
    auto t6 = std::chrono::high_resolution_clock::now();
    double reportMs = std::chrono::duration<double, std::milli>(t6 - t5).count();
    std::remove(repPath.c_str());

    std::cout << std::left << std::setw(12) << productCount
              << std::setw(22) << std::fixed << std::setprecision(4) << lookupMs
              << std::setw(22) << sortMs
              << std::setw(22) << reportMs
              << "(verified=" << foundCount << ", sorted=" << sorted.size() << ")\n";
}

int main() {
    std::cout << std::left << std::setw(12) << "Products"
              << std::setw(22) << "All Lookups (ms)"
              << std::setw(22) << "Price Sort (ms)"
              << std::setw(22) << "HTML Report (ms)" << "\n";
    std::cout << std::string(80, '-') << "\n";

    runBenchmark(100);
    runBenchmark(1000);
    runBenchmark(10000);
    return 0;
}
