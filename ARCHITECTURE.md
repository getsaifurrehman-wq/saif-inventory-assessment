System Architecture

Overview
This project is built in C++17 using a modular object-oriented design. Each responsibility is separated into its own header file in include and implementation file in src.

Components
Money converts decimal price strings into 64-bit integer minor units and checks for arithmetic overflow before adding or multiplying.
Product stores product details, validates inputs, calculates stock status, and blocks archiving when stock is above zero.
Transaction stores a single stock movement with previous quantity, delta, resulting quantity, reference, batch ID, and timestamp.
InventoryManager stores products in an unordered map and handles creation, updates, archiving, search, category filtering, sorting, and valuation.
TransactionManager handles stock receipts, issuances, adjustments, transaction history, and atomic batch operations.
StorageManager saves and loads application state to data/inventory.db using a versioned format and verifies balances against transaction history.
ReportGenerator builds a self-contained HTML5 and CSS3 report from live data and escapes special HTML characters.
main.cpp runs the console menu, reads user input safely, calls manager methods, and rolls back memory state if file saving fails.

Atomic Batch Processing
processBatch works in two steps. First is the validation phase, where current quantities of affected products are copied into a temporary map and every movement is simulated in order. If any movement fails validation, the whole batch is rejected immediately. Second is the commit phase, where updated quantities are applied and all transactions are saved with a shared batch ID after all movements pass validation.

Error Handling
Recoverable input and business rule errors print a message and return to the menu without closing the program. If saving to disk fails after an operation, persistOrRollback restores the previous in-memory state. If the database file is corrupted or has an unsupported version on startup, the program stops with an error instead of overwriting the file.
