#include "ReportGenerator.h"
#include "Money.h"
#include <fstream>
#include <sstream>

std::string ReportGenerator::escapeHtml(const std::string& raw) {
    std::string escaped;
    escaped.reserve(raw.size());
    for (char c : raw) {
        switch (c) {
            case '&':  escaped += "&amp;";  break;
            case '<':  escaped += "&lt;";   break;
            case '>':  escaped += "&gt;";   break;
            case '"':  escaped += "&quot;"; break;
            case '\'': escaped += "&#39;";  break;
            default:   escaped += c;        break;
        }
    }
    return escaped;
}

bool ReportGenerator::generateHtmlReport(const std::string& outputPath,
                                         const InventoryManager& inventory,
                                         const TransactionManager& txManager,
                                         const IntegrityReport& integrity,
                                         std::string& error) {
    if (outputPath.empty()) {
        error = "Report output path cannot be empty.";
        return false;
    }

    int64_t totalValuationMinor = 0;
    std::string valError;
    bool valOverflow = !inventory.getTotalInventoryValuation(totalValuationMinor, valError);

    bool catOverflow = false;
    auto categories = inventory.getCategorySummaries(catOverflow);
    auto activeProducts = inventory.sortProducts(inventory.getAllProducts(false), ProductSortField::Id, true);
    auto lowStockList = inventory.getLowStockProducts();
    auto outOfStockList = inventory.getOutOfStockProducts();
    auto recentTxs = txManager.getRecentTransactions(15);
    auto batches = txManager.getBatchSummaries();
    std::string generatedAt = Transaction::currentTimestamp();

    std::ofstream out(outputPath, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        error = "Unable to open report output location: " + outputPath;
        return false;
    }

    out << R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>TechStore Inventory &amp; Audit Report</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,Arial,sans-serif;background:#f1f5f9;color:#0f172a;padding:24px;line-height:1.5}
.container{max-width:1280px;margin:0 auto;display:flex;flex-direction:column;gap:20px}
.header{background:linear-gradient(135deg,#0f172a,#1e293b);color:#fff;padding:24px;border-radius:12px;display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:12px}
.header h1{font-size:22px}.header p{color:#94a3b8;font-size:13px;margin-top:4px}
.timestamp{background:rgba(255,255,255,0.1);padding:8px 14px;border-radius:8px;font-size:12px;color:#e2e8f0}
.grid-cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(190px,1fr));gap:14px}
.card{background:#fff;padding:16px;border-radius:10px;border:1px solid #e2e8f0}
.card span{font-size:12px;color:#64748b;font-weight:600}.card h2{font-size:22px;margin-top:6px;color:#0f172a}
.alert-box{background:#fef2f2;border:1px solid #fecaca;color:#991b1b;padding:16px;border-radius:10px}
.warn-box{background:#fffbeb;border:1px solid #fde68a;color:#92400e;padding:16px;border-radius:10px}
.ok-box{background:#f0fdf4;border:1px solid #bbf7d0;color:#166534;padding:14px;border-radius:10px;font-size:13px;font-weight:600}
.panel{background:#fff;border:1px solid #e2e8f0;border-radius:10px;padding:18px}
.panel h3{font-size:16px;margin-bottom:12px;color:#0f172a}
.table-wrap{width:100%;overflow-x:auto}
table{width:100%;border-collapse:collapse;font-size:13px;text-align:left}
th{background:#f8fafc;color:#475569;padding:10px 12px;border-bottom:1px solid #e2e8f0;font-size:11px;text-transform:uppercase}
td{padding:10px 12px;border-bottom:1px solid #f1f5f9;color:#334155}
.badge{display:inline-block;padding:3px 9px;border-radius:20px;font-size:11px;font-weight:600}
.in{background:#dcfce7;color:#15803d}.low{background:#fef3c7;color:#b45309}.out{background:#fee2e2;color:#b91c1c}
.two-col{display:grid;grid-template-columns:1fr 1fr;gap:20px}
@media(max-width:850px){.two-col{grid-template-columns:1fr}}
</style>
</head>
<body>
<div class="container">
<div class="header"><div><h1>Inventory &amp; Transaction Audit Report</h1><p>Generated directly from C++17 Inventory Engine (SAIF-007)</p></div><div class="timestamp">Generated: )HTML"
        << escapeHtml(generatedAt) << R"HTML(</div></div>
)HTML";

    if (!integrity.errors.empty() || valOverflow || catOverflow) {
        out << R"HTML(<div class="alert-box"><strong>Data Integrity Errors:</strong><ul>)HTML";
        for (const auto& e : integrity.errors) out << "<li>" << escapeHtml(e) << "</li>";
        if (valOverflow) out << "<li>" << escapeHtml(valError) << "</li>";
        if (catOverflow) out << "<li>Numeric overflow detected in category valuation summary.</li>";
        out << "</ul></div>\n";
    } else if (!integrity.warnings.empty()) {
        out << R"HTML(<div class="warn-box"><strong>Data Integrity Warnings:</strong><ul>)HTML";
        for (const auto& w : integrity.warnings) out << "<li>" << escapeHtml(w) << "</li>";
        out << "</ul></div>\n";
    } else {
        out << R"HTML(<div class="ok-box">Data Integrity Verified: Product balances match transaction history with zero discrepancies.</div>
)HTML";
    }

    out << R"HTML(<div class="grid-cards">
<div class="card"><span>Total Registered Products</span><h2>)HTML" << inventory.getTotalRegisteredCount() << R"HTML(</h2></div>
<div class="card"><span>Active / Archived</span><h2>)HTML" << inventory.getActiveProductCount() << " / " << inventory.getArchivedProductCount() << R"HTML(</h2></div>
<div class="card"><span>Total Available Stock</span><h2>)HTML" << inventory.getTotalAvailableStock() << R"HTML(</h2></div>
<div class="card"><span>Total Inventory Valuation</span><h2>Rs. )HTML" << (valOverflow ? "OVERFLOW" : Money::formatMinorUnits(totalValuationMinor)) << R"HTML(</h2></div>
<div class="card"><span>Low Stock / Out of Stock</span><h2>)HTML" << lowStockList.size() << " / " << outOfStockList.size() << R"HTML(</h2></div>
</div>
<div class="panel"><h3>Category Summaries</h3><div class="table-wrap"><table><thead><tr><th>Category</th><th>Active Products</th><th>Total Stock</th><th>Low Stock</th><th>Out of Stock</th><th>Category Valuation</th></tr></thead><tbody>
)HTML";

    for (const auto& cs : categories) {
        out << "<tr><td>" << escapeHtml(cs.category) << "</td>"
            << "<td>" << cs.activeProducts << "</td>"
            << "<td>" << cs.totalQuantity << "</td>"
            << "<td>" << cs.lowStockCount << "</td>"
            << "<td>" << cs.outOfStockCount << "</td>"
            << "<td>Rs. " << Money::formatMinorUnits(cs.totalValuationMinor) << "</td></tr>\n";
    }
    if (categories.empty()) out << R"HTML(<tr><td colspan="6">No active categories found.</td></tr>
)HTML";

    out << R"HTML(</tbody></table></div></div>
<div class="panel"><h3>Active Product Inventory Records</h3><div class="table-wrap"><table><thead><tr><th>ID</th><th>Name</th><th>Description</th><th>Category</th><th>Unit Price</th><th>Threshold</th><th>Quantity</th><th>Status</th></tr></thead><tbody>
)HTML";

    for (const auto& p : activeProducts) {
        std::string cls = "in";
        if (p.getStockStatus() == StockStatus::LowStock) cls = "low";
        else if (p.getStockStatus() == StockStatus::OutOfStock) cls = "out";

        out << "<tr><td>#" << p.getId() << "</td>"
            << "<td>" << escapeHtml(p.getName()) << "</td>"
            << "<td>" << escapeHtml(p.getDescription()) << "</td>"
            << "<td>" << escapeHtml(p.getCategory()) << "</td>"
            << "<td>Rs. " << Money::formatMinorUnits(p.getUnitPriceMinor()) << "</td>"
            << "<td>" << p.getLowStockThreshold() << "</td>"
            << "<td>" << p.getQuantity() << "</td>"
            << R"HTML(<td><span class="badge )HTML" << cls << R"HTML(">)HTML" << escapeHtml(p.getStockStatusString()) << "</span></td></tr>\n";
    }
    if (activeProducts.empty()) out << R"HTML(<tr><td colspan="8">No active products available.</td></tr>
)HTML";

    out << R"HTML(</tbody></table></div></div>
<div class="two-col">
<div class="panel"><h3>Low-Stock &amp; Out-of-Stock Alerts</h3><div class="table-wrap"><table><thead><tr><th>ID</th><th>Product</th><th>Qty</th><th>Threshold</th><th>Status</th></tr></thead><tbody>
)HTML";

    for (const auto& p : outOfStockList) {
        out << "<tr><td>#" << p.getId() << "</td><td>" << escapeHtml(p.getName()) << "</td><td>0</td><td>"
            << p.getLowStockThreshold() << R"HTML(</td><td><span class="badge out">Out of Stock</span></td></tr>
)HTML";
    }
    for (const auto& p : lowStockList) {
        out << "<tr><td>#" << p.getId() << "</td><td>" << escapeHtml(p.getName()) << "</td><td>" << p.getQuantity() << "</td><td>"
            << p.getLowStockThreshold() << R"HTML(</td><td><span class="badge low">Low Stock</span></td></tr>
)HTML";
    }
    if (outOfStockList.empty() && lowStockList.empty()) {
        out << R"HTML(<tr><td colspan="5">All active products are sufficiently stocked.</td></tr>
)HTML";
    }

    out << R"HTML(</tbody></table></div></div>
<div class="panel"><h3>Batch Transaction Summaries</h3><div class="table-wrap"><table><thead><tr><th>Batch ID</th><th>Movements</th><th>Timestamp</th></tr></thead><tbody>
)HTML";

    for (const auto& b : batches) {
        out << "<tr><td>" << escapeHtml(b.batchId) << "</td><td>" << b.itemCount << "</td><td>" << escapeHtml(b.timestamp) << "</td></tr>\n";
    }
    if (batches.empty()) out << R"HTML(<tr><td colspan="3">No batch transactions recorded yet.</td></tr>
)HTML";

    out << R"HTML(</tbody></table></div></div>
</div>
Recent TransactionsTX IDProduct IDTypePrev QtyDeltaResulting QtyBatchReferenceDescriptionTimestamp
)HTML";
for (const auto& tx : recentTxs) {
out << "#" << tx.getId() << ""
<< "#" << tx.getProductId() << ""
<< "" << escapeHtml(tx.getTypeString()) << ""
<< "" << tx.getPreviousQuantity() << ""
<< "" << (tx.getQuantityDelta() > 0 ? "+" : "") << tx.getQuantityDelta() << ""
<< "" << tx.getResultingQuantity() << ""
<< "" << (tx.getBatchId().empty() ? "-" : escapeHtml(tx.getBatchId())) << ""
<< "" << escapeHtml(tx.getReference()) << ""
<< "" << escapeHtml(tx.getDescription()) << ""
<< "" << escapeHtml(tx.getTimestamp()) << "\n";
}
if (recentTxs.empty()) out << R"HTML(No transactions recorded yet.
)HTML";
out << R"HTML(



)HTML";
out.flush();
if (out.fail() || out.bad()) {
out.close();
error = "Failed while writing HTML report to: " + outputPath;
return false;
}
out.close();
return true;
}