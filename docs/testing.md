# Testing Documentation

This file covers the test cases I ran on the C++ Inventory Management System to check all menu options, stock rules, and invalid inputs.

## Mandatory Test Cases (T01 - T12)

| Test ID | Test Scenario | Input Provided | Expected Result | Actual Result | Status | Corrective Action 
| T01 | Search for an existing product | Menu: 2, Product ID: 101 | Show details of Laptop (ID 101, Price 120000, Qty 12, In Stock) | Showed all details of Laptop with In Stock status | Pass | None |
| T02 | Search for a nonexistent product | Menu: 2, Product ID: 999 | Show "Product not found." and return to menu | Showed "Product not found." and returned to menu | Pass | None |
| T03 | Successfully add stock | Menu: 3, Product ID: 102, Qty: 3 | Keyboard quantity increases from 4 to 7 | Quantity changed to 7 and showed "Stock added successfully." | Pass | None |
| T04 | Successfully remove stock | Menu: 4, Product ID: 103, Qty: 5 | Mouse quantity decreases from 20 to 15 | Quantity changed to 15 and showed "Stock removed successfully." | Pass | None |
| T05 | Attempt to remove more stock than available | Menu: 4, Product ID: 101, Qty: 50 | Show "Not enough stock available." and keep quantity 12 | Showed "Not enough stock available." and quantity stayed 12 | Pass | None |
| T06 | Attempt a negative stock transaction | Menu: 3, Product ID: 101, Qty: -5 | Show error and do not change stock | Showed "Quantity must be greater than zero." and stock stayed same | Pass | None |
| T07 | Attempt a zero-quantity transaction | Menu: 3, Product ID: 101, Qty: 0 | Show error and do not change stock | Showed "Quantity must be greater than zero." and stock stayed same | Pass | None |
| T08 | Reduce a product's quantity to zero | Menu: 4, Product ID: 106, Qty: 3 | Printer quantity becomes 0 and status changes to Out of Stock | Quantity updated to 0 and status changed to Out of Stock | Pass | None |
| T09 | Increase a low-stock product's quantity above five | Menu: 3, Product ID: 102, Qty: 3 | Keyboard quantity becomes 7 and status changes to In Stock | Quantity updated to 7 and status changed to In Stock | Pass | None |
| T10 | Enter an invalid menu option | Menu: 101 | Show "Invalid menu choice. Please try again." | Showed "Invalid menu choice. Please try again." and showed menu again | Pass | None |
| T11 | Verify that inventory value changes after a successful transaction | Menu 6, then Menu 3 (101, +1), then Menu 6 | Total value increases from 1923500.00 to 2043500.00 | Total inventory value updated from 1923500.00 to 2043500.00 | Pass | None |
| T12 | Enter non-numeric input where a number is expected | Menu: abc | Reject input without crashing or looping | Showed "Invalid input. Please enter a valid whole number." | Pass | Used getline and stringstream in readNumber() instead of direct cin |

## Extra Test Cases

| Test ID | Test Scenario | Input Provided | Expected Result | Actual Result | Status | Corrective Action |

| T13 | Remove stock from an Out of Stock item | Menu: 4, Product ID: 105, Qty: 1 | Reject removal because quantity is 0 | Showed "Not enough stock available." and quantity stayed 0 | Pass | None |
| T14 | Enter decimal value for quantity | Menu: 3, Product ID: 101, Qty: 2.5 | Reject decimal input | Rejected input and asked for a valid whole number | Pass | None |
| T15 | Exit application | Menu: 7 | Show exit message and close program | Showed "Exiting Inventory Management System." and closed cleanly | Pass | None |
