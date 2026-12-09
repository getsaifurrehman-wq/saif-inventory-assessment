#include <iostream>
#include <iomanip>
#include <string>
#include <sstream>
using namespace std;

struct Product {
    int id;
    string name;
    string category;
    double price;
    int quantity;
};

Product products[] = {
    {101, "Laptop", "Computers", 120000, 12},
    {102, "Keyboard", "Accessories", 2500, 4},
    {103, "Mouse", "Accessories", 1500, 20},
    {104, "Monitor", "Displays", 35000, 8},
    {105, "Headphones", "Audio", 5000, 0},
    {106, "Printer", "Office", 28000, 3},
    {107, "USB Drive", "Storage", 1200, 15},
    {108, "Speakers", "Audio", 4500, 6},
    {109, "Webcam", "Accessories", 6500, 5},
    {110, "Charger", "Accessories", 2000, 10}
};

const int SIZE = sizeof(products) / sizeof(products[0]);

bool readNumber(string message, int &number) {
    string input;
    cout << message;
    getline(cin, input);

    stringstream ss(input);
    char extra;

    if (!(ss >> number) || (ss >> extra)) {
        cout << "Invalid input. Please enter a valid whole number.\n";
        return false;
    }

    return true;
}

int getProductIndex(int id) {
    for (int i = 0; i < SIZE; i++) {
        if (products[i].id == id) {
            return i;
        }
    }

    return -1;
}

string getStatus(int quantity) {
    if (quantity == 0) return "Out of Stock";
    if (quantity <= 5) return "Low Stock";
    return "In Stock";
}

void viewProducts() {
    cout << "\n" << left
         << setw(8) << "ID"
         << setw(15) << "Name"
         << setw(15) << "Category"
         << setw(15) << "Price"
         << setw(12) << "Quantity"
         << "Status\n";

    cout << string(80, '-') << "\n";

    for (int i = 0; i < SIZE; i++) {
        cout << left
             << setw(8) << products[i].id
             << setw(15) << products[i].name
             << setw(15) << products[i].category
             << setw(15) << fixed << setprecision(2) << products[i].price
             << setw(12) << products[i].quantity
             << getStatus(products[i].quantity) << "\n";
    }
}

void searchProduct() {
    int id;

    if (!readNumber("Enter Product ID (or 0 to cancel): ", id)) return;

    if (id == 0) {
        cout << "Search cancelled.\n";
        return;
    }

    int index = getProductIndex(id);

    if (index == -1) {
        cout << "Product not found.\n";
        return;
    }

    Product p = products[index];

    cout << "\nProduct Found\n";
    cout << "ID: " << p.id << "\n";
    cout << "Name: " << p.name << "\n";
    cout << "Category: " << p.category << "\n";
    cout << "Price: Rs. " << p.price << "\n";
    cout << "Quantity: " << p.quantity << "\n";
    cout << "Status: " << getStatus(p.quantity) << "\n";
}

void updateStock(bool add) {
    int id, quantity;

    if (!readNumber("Enter Product ID (or 0 to cancel): ", id)) return;

    if (id == 0) {
        cout << "Transaction cancelled.\n";
        return;
    }

    int index = getProductIndex(id);

    if (index == -1) {
        cout << "Product not found.\n";
        return;
    }

    if (!readNumber("Enter quantity: ", quantity)) return;

    if (quantity <= 0) {
        cout << "Quantity must be greater than zero.\n";
        return;
    }

    if (add) {
        products[index].quantity += quantity;
        cout << "Stock added successfully.\n";
    } else {
        if (quantity > products[index].quantity) {
            cout << "Not enough stock available.\n";
            return;
        }

        products[index].quantity -= quantity;
        cout << "Stock removed successfully.\n";
    }

    cout << "Updated quantity: " << products[index].quantity << "\n";
    cout << "Updated status: " << getStatus(products[index].quantity) << "\n";
}

void inventorySummary() {
    int totalQuantity = 0;
    int inStock = 0;
    int lowStock = 0;
    int outOfStock = 0;

    for (int i = 0; i < SIZE; i++) {
        totalQuantity += products[i].quantity;

        if (products[i].quantity == 0) {
            outOfStock++;
        } else if (products[i].quantity <= 5) {
            lowStock++;
        } else {
            inStock++;
        }
    }

    cout << "\nInventory Summary\n";
    cout << "Total Products: " << SIZE << "\n";
    cout << "Total Stock Quantity: " << totalQuantity << "\n";
    cout << "In Stock Products: " << inStock << "\n";
    cout << "Low Stock Products: " << lowStock << "\n";
    cout << "Out of Stock Products: " << outOfStock << "\n";
}

void totalInventoryValue() {
    double total = 0;

    for (int i = 0; i < SIZE; i++) {
        total += products[i].price * products[i].quantity;
    }

    cout << "\nTotal Inventory Value: Rs. "
         << fixed << setprecision(2) << total << "\n";
}

int main() {
    int choice = 0;

    do {
        cout << "\n========== INVENTORY MANAGEMENT SYSTEM ==========\n";
        cout << "1. View All Products\n";
        cout << "2. Search Product by ID\n";
        cout << "3. Add Stock\n";
        cout << "4. Remove Stock\n";
        cout << "5. Inventory Summary\n";
        cout << "6. Total Inventory Value\n";
        cout << "7. Exit\n";

        if (!readNumber("Enter your choice: ", choice)) {
            continue;
        }

        switch (choice) {
            case 1:
                viewProducts();
                break;
            case 2:
                searchProduct();
                break;
            case 3:
                updateStock(true);
                break;
            case 4:
                updateStock(false);
                break;
            case 5:
                inventorySummary();
                break;
            case 6:
                totalInventoryValue();
                break;
            case 7:
                cout << "Exiting Inventory Management System.\n";
                break;
            default:
                cout << "Invalid menu choice. Please try again.\n";
        }

    } while (choice != 7);

    return 0;
}
