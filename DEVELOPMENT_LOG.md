Development Log

Milestones
Created modular folder structure with include, src, tests, data, and reports, and moved SAIF-006 files into archive-saif006.
Built Money class for int64_t minor units and overflow protection.
Built Product, Transaction, InventoryManager, and TransactionManager with atomic batch simulation.
Built StorageManager for versioned persistence, temporary file replacement, and log-based recovery.
Built ReportGenerator to create HTML5 and CSS3 reports with special-character escaping.
Added 20 automated tests and performance benchmarks.

Challenges and Fixes
Floating-point rounding errors were avoided by storing prices in int64_t minor units.
Partial batch updates were prevented by simulating cumulative product quantities in a temporary map before committing.
Pipe characters and newlines in user text were handled using backslash escaping in the storage file.

References and Disclosure
Consulted C++17 Standard Library documentation on cppreference.com and g++ compiler documentation.
Generative AI was used with supervisor permission for structural guidance and verification; all code, tests, and builds were compiled, executed, and verified independently.
