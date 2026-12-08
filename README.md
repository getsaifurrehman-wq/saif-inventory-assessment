# Inventory Management System (TechStore)

Assessment Reference: SAIF-006
Position: Full Stack Development Intern (Trial Basis)

## Project Overview

This project is a basic Inventory Management System built for a fictional electronics store (TechStore). It consists of two separate parts that share the same initial set of 10 electronics products:
   A responsive web dashboard built using pure HTML and CSS.
   A console-based inventory management application built using C++.

## Project Objectives

  Build a clean and responsive inventory dashboard using semantic HTML5 and CSS3 without external frameworks.
  Develop a menu-driven C++ console program to view, search, and update product stock.
  Enforce business rules such as preventing negative stock, blocking zero or negative transactions, and updating stock statuses automatically.
  Validate user inputs properly so the C++ program does not crash or loop infinitely on invalid inputs.
  Manage the project using Git branches, meaningful commits, and pull requests on GitHub.

## Technologies Used

  HTML5
  CSS3 (Flexbox, CSS Grid, Media Queries)
  C++ (Standard Template Library: iostream, iomanip, string, sstream)
  Git and GitHub

## Project Directory Structure

saif-inventory-assessment/
├── index.html
├── css/
│   └── style.css
├── cpp/
│   └── main.cpp
├── docs/
│   └── testing.md
├── screenshots/
│   ├── frontend-desktop.png
│   ├── frontend-mobile.png
│   ├── cpp-menu-view.png
│   ├── cpp-stock-validation.png
│   └── cpp-summary-value.png
├── .gitignore
└── README.md

## Features Implemented

### Frontend Dashboard (HTML and CSS)
- Navigation sidebar with links for Dashboard, Inventory, Stock Management, and Reports.
- Overview section displaying Total Products (10), Available Stock (83), Low Stock (3), and Out of Stock (1).
- Inventory table displaying 10 products with ID, Name, Category, Unit Price, Quantity, and color-coded Stock Status badges.
- Stock Management form with fields for Product ID, Transaction Type (Stock In / Stock Out), Quantity, and a Submit button.
- Responsive layout that adapts to desktop, tablet, and mobile screens without horizontal page scrolling.

### C++ Console Application
- View all 10 products in a formatted table with live stock status.
- Search for a product by its unique ID.
- Add stock to an existing product with positive whole-number validation.
- Remove stock from an existing product while preventing removal beyond available quantity.
- View inventory summary (total products, total units, in-stock count, low-stock count, out-of-stock count).
- Calculate total financial value of all available inventory in real time after transactions.

## How to Open the Frontend

1. Clone or download this repository to your computer.
2. Open the project folder and double-click on index.html (or open it with Live Server in VS Code).
3. No internet connection, server, or external libraries are required.

## How to Compile and Run the C++ Application

1. Open a terminal in the root folder of the project.
2. Compile the C++ source file using g++:
   g++ cpp/main.cpp -o cpp/inventory
3. Run the compiled program:
   - On Linux / macOS: ./cpp/inventory
   - On Windows: cpp\inventory.exe

## Inventory Management Logic

- All 10 products are stored in an array of Product structs containing id, name, category, price, and quantity.
- When searching or updating stock, getProductIndex() loops through the array to find a matching ID and returns -1 if the ID does not exist.
- Stock In adds the entered positive integer to the product's quantity.
- Stock Out checks if the requested quantity is less than or equal to the available quantity before subtracting it.
- Total inventory value is calculated by multiplying each product's unit price by its current quantity and summing the results across all products.

## Stock Classification Rules

Product stock status is determined dynamically by the getStatus() function whenever products are displayed or updated:
- Quantity = 0: Out of Stock
- Quantity = 1 to 5: Low Stock
- Quantity > 5: In Stock

## Testing Results

All 12 mandatory test scenarios (T01 to T12) and 3 additional edge-case tests (T13 to T15) were executed and passed. Detailed test inputs, expected outputs, actual results, and corrective actions are documented in docs/testing.md.

## Problems Encountered and Solutions Implemented

1. Input Buffer Corruption on Invalid Input:
   - Problem: Using standard cin >> int failed and caused infinite loops when non-numeric text (like "abc") or partial numbers (like "12abc") were entered.
   - Solution: Created a readNumber() helper function using getline() and stringstream to read the entire line and verify that only a valid whole number was entered.

2. Table Overflow on Smaller Screens:
   - Problem: The 6-column inventory table caused horizontal scrolling on mobile viewports.
   - Solution: Wrapped the table inside a .table-container with overflow-x: auto and set min-width: 0 on .main-content so only the table scrolls smoothly on small screens.

3. Git Branch Synchronization:
   - Problem: Early commits overlapped across branches before pushing main to GitHub.
   - Solution: Reset main to the base commit and merged frontend and backend feature branches cleanly using separate Pull Requests.

## Known Limitations

- The frontend dashboard is static (HTML and CSS only) and does not dynamically update values when the form is submitted.
- The frontend and C++ console application do not communicate with each other.
- C++ inventory changes are stored in memory only and reset to the initial 10 products when the program restarts.

## Features Unable to Complete

All mandatory requirements from Sections A through E were completed within the allocated time. Optional bonus challenges (Section F) were not attempted in order to focus on code quality, validation, and testing accuracy.

## Potential Future Improvements

- Add JavaScript to the frontend so the Stock Management form updates the table and overview cards live in the browser.
- Save and load inventory data using a CSV or text file in C++ so stock updates persist after closing the program.
- Add options to register new products and sort inventory by price or quantity.
