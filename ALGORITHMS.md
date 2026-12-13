Algorithms and Performance Evaluation

Data Structures
unordered_map is used in InventoryManager for fast average O(1) product lookup by ID.
vector is used in TransactionManager to keep transactions in chronological order.
map is used to group category totals in alphabetical order.

Time Complexity
Product lookup by ID is O(1) average and O(N) worst case.
Transaction lookup by ID is O(T) where T is total transactions.
Product keyword search is O(N * L) where N is products and L is text length.
Sorting products is O(N log N) using std::sort.
Category summary is O(N log C) where C is number of categories.
Total inventory valuation is O(N) single pass.
Batch validation is O(B) where B is number of items in the batch.
History reconstruction is O(N + T) single pass over products and transactions.

Benchmark Results
Compiled with g++ -std=c++17 -O2 using tests/benchmark.cpp:
100 products: All lookups 0.0006 ms, Price sorting 0.0256 ms, HTML report 0.2857 ms
1000 products: All lookups 0.0039 ms, Price sorting 0.3705 ms, HTML report 1.4965 ms
10000 products: All lookups 0.1819 ms, Price sorting 6.2011 ms, HTML report 28.1966 ms

Observations
Hash map lookups stay under 0.2 ms even for 10000 products. Sorting 10000 products takes 6.20 ms, matching O(N log N) growth. HTML report generation grows linearly with dataset size at 28.20 ms for 10000 products.
