// Build: g++ -std=c++17 -Wall -o test_inventory test_inventory.cpp
// Run from the folder that contains data/products.txt.
#include "Inventory.h"
#include <cassert>

static int passed = 0;
#define CHECK(cond) do { assert(cond); passed++; } while (0)

int main() {
    Inventory inv;

    // ---- load ----
    int loaded = inv.loadFromFile("data/products.txt");
    cout << "Loaded " << loaded << " products from data/products.txt\n";
    CHECK(loaded == 20);
    CHECK(inv.count() == 20);

    // ---- F2: search ----
    Product* milk = inv.findByBarcode("8901000000011");
    CHECK(milk && milk->name == "Milk 1L");
    CHECK(inv.findByName("milk 1l") == milk);           // name search ignores case
    CHECK(inv.findByBarcode("0000") == nullptr);
    cout << "\nDetails for barcode 8901000000011:\n";
    milk->printDetails();
    cout << "\nPrefix search \"c\":\n";
    CHECK(inv.searchByPrefix("c") == 5);                // Cheddar, Chicken, Chocolate, Coffee, Cooking Oil
    cout << "\n";

    // ---- F1: add / update / delete ----
    CHECK(inv.addProduct("8901000000219", "Green Tea", 480.0, 2, "Beverages"));
    CHECK(!inv.addProduct("8901000000219", "Other", 1.0, 1, "X"));   // duplicate barcode
    CHECK(!inv.addProduct("123", "green tea", 1.0, 1, "X"));          // duplicate name
    CHECK(!inv.addProduct("124", "Bad", -1.0, 1, "X"));               // negative price
    CHECK(inv.count() == 21);
    CHECK(inv.findByBarcode("8901000000219")->id == 21);              // ids continue after the file

    CHECK(inv.updateProduct("8901000000219", "Green Tea Bags", 500.0, 2, "Beverages"));
    CHECK(inv.findByName("green tea") == nullptr);                   // old name removed from the BST
    CHECK(inv.findByName("Green Tea Bags")->price == 500.0);
    CHECK(!inv.updateProduct("8901000000219", "Bread", 1.0, 1, "X")); // name taken

    CHECK(inv.deleteProduct("8901000000028"));                        // Bread
    CHECK(!inv.deleteProduct("8901000000028"));
    CHECK(inv.findByName("Bread") == nullptr);
    CHECK(inv.count() == 20);

    // ---- stock changes used by billing ----
    CHECK(inv.reduceStock("8901000000011", 5));
    CHECK(milk->quantity == 35);
    CHECK(!inv.reduceStock("8901000000011", 1000));
    CHECK(inv.increaseStock("8901000000011", 5));
    CHECK(milk->quantity == 40);

    // ---- F3: low-stock detection ----
    Product* low[50];
    int n = inv.collectLowStock(10, low, 50);
    CHECK(n == 8);   // Butter, Cheddar, Coffee, Dish Soap, Green Tea Bags, Shampoo, Sugar, Tea
    for (int i = 1; i < n; i++) CHECK(toLower(low[i - 1]->name) < toLower(low[i]->name));   // sorted by name
    inv.displayLowStock(10);

    // ---- in-order listing ----
    cout << "\nAll products (in-order traversal of the BST):\n";
    inv.displayAll();
    cout << "BST height: " << inv.treeHeight() << ", longest hash chain: " << inv.longestChain() << "\n";

    // ---- save and reload ----
    CHECK(inv.saveToFile("data/products_test_out.txt"));
    Inventory again;
    CHECK(again.loadFromFile("data/products_test_out.txt") == 20);
    CHECK(again.findByName("Green Tea Bags")->barcode == "8901000000219");
    CHECK(again.treeHeight() == inv.treeHeight());       // pre-order save keeps the same tree shape
    remove("data/products_test_out.txt");

    cout << "\nAll " << passed << " checks passed.\n";
    return 0;
}
