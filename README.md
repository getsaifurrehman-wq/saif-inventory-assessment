Advanced Inventory and Transaction Management System (SAIF-007)

A modular C++17 inventory and transaction management application with integer minor-unit pricing, append-only transaction history, atomic batch operations, file persistence with recovery, automated tests, and HTML5 and CSS3 reporting.

Folder Structure
include contains header files
src contains source files and CLI entry point main.cpp
tests contains automated test suite test_runner.cpp and benchmark runner benchmark.cpp
data contains persistent database file inventory.db
reports contains generated HTML report inventory_report.html
archive-saif006 contains previous SAIF-006 submission files

Compile and Run Main Application
g++ -std=c++17 -Wall -Wextra -Iinclude src/Money.cpp src/Product.cpp src/Transaction.cpp src/InventoryManager.cpp src/TransactionManager.cpp src/StorageManager.cpp src/ReportGenerator.cpp src/main.cpp -o inventory_app
./inventory_app

Compile and Run Automated Tests
g++ -std=c++17 -Wall -Wextra -Iinclude src/Money.cpp src/Product.cpp src/Transaction.cpp src/InventoryManager.cpp src/TransactionManager.cpp src/StorageManager.cpp src/ReportGenerator.cpp tests/test_runner.cpp -o test_runner
./test_runner

Compile and Run Performance Benchmarks
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/Money.cpp src/Product.cpp src/Transaction.cpp src/InventoryManager.cpp src/TransactionManager.cpp src/StorageManager.cpp src/ReportGenerator.cpp tests/benchmark.cpp -o benchmark_runner
./benchmark_runner

Documentation Files
ARCHITECTURE.md covers system design and component responsibilities
DATA_FORMAT.md covers storage format specification and recovery rules
ALGORITHMS.md covers data structures, Big O complexity, and benchmark timings
TEST_RESULTS.md covers automated test results T01 to T20
DEVELOPMENT_LOG.md covers milestones, challenges, and references
CHANGELOG.md covers version history since SAIF-006

Known Limitations
Designed for single-process console usage without concurrent multi-user file locking.
Full transaction history is loaded into memory on startup alongside product records.
