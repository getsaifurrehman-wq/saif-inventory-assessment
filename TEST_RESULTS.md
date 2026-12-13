Automated Testing Results

Summary
Test Runner is tests/test_runner.cpp
Result is 20 passed, 0 failed with exit code 0

Test Cases
T01 Create product: Starts with 0 stock and Out of Stock status - Pass
T02 Duplicate product ID: Rejected without changing catalog - Pass
T03 Invalid product data: Empty name, negative price, and invalid decimals rejected - Pass
T04 Stock receipt: Increases stock and records transaction - Pass
T05 Stock issuance: Reduces stock and updates status to Low Stock - Pass
T06 Insufficient stock: Issuance above available quantity rejected - Pass
T07 Stock adjustments: Zero and negative-balance adjustments rejected; valid negative succeeds - Pass
T08 Overflow protection: Arithmetic and valuation detect int64_t overflow - Pass
T09 Valid batch: Commits all items together with shared batch ID - Pass
T10 Invalid batch: Rejects entire batch if any single item fails - Pass
T11 Cumulative batch check: Validates multiple movements on same product cumulatively - Pass
T12 Save and restart: Reloads products, escaped text, and transactions accurately - Pass
T13 Malformed storage file: Rejects broken record and requests manual intervention - Pass
T14 Duplicate transaction ID: Rejects duplicate transaction IDs on load - Pass
T15 Invalid product reference: Rejects transaction pointing to missing product ID - Pass
T16 Write failure: Returns error cleanly when target path is invalid - Pass
T17 Archival and history: Blocks archive when stock is above zero; preserves history after archive - Pass
T18 Inventory reconstruction: Repairs mismatched product quantity from transaction log - Pass
T19 Report calculations: Valuation and category totals match exact minor units - Pass
T20 HTML escaping: Escapes special HTML characters in generated HTML - Pass

Unresolved Issues
None.
