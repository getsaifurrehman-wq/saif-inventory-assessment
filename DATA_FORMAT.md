Data Storage Format and Recovery

File Format Version 1
Data is saved in data/inventory.db as pipe-separated lines. Special characters in text fields are escaped.
Header line is SAIF_INVENTORY_DB|1
Counts line is COUNTS|product_count|transaction_count
Product line is PROD|id|name|description|category|unitPriceMinor|lowStockThreshold|quantity|archived
Transaction line is TX|id|productId|type|previousQty|quantityDelta|resultingQty|description|reference|batchId|timestamp
Footer line is END|product_count|transaction_count

Safe File Saving
First, all data is written to data/inventory.db.tmp. Second, the stream is flushed and checked for write errors. Third, the temporary file is verified to be readable. Fourth, data/inventory.db is replaced with the temporary file.

Loading Validation
The loader checks that the header signature and version 1 match. It checks that COUNTS and END match the actual number of loaded products and transactions. It rejects duplicate product IDs, duplicate transaction IDs, malformed lines, and transactions pointing to missing products.

Recovery Rules
For automatic recovery, if a product's stored quantity does not match the sum of its valid transaction history, verifyAndReconstruct recalculates and fixes the quantity automatically. For manual intervention, corrupted lines, wrong file versions, truncated files, duplicate IDs, broken transaction sequences, or negative reconstructed stock halt loading without overwriting the file.
