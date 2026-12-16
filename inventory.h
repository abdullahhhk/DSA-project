// Inventory.h : ties the hash table and BST together and handles products.txt.
// Inventory OWNS every Product (it creates and deletes them). The hash table and the
// BST only hold pointers, so each product exists once and the two indexes never disagree.
#pragma once
#include "HashTable.h"
#include "BST.h"
#include <fstream>
#include <sstream>

class Inventory {
    HashTable table;                    // find by barcode  (fast: O(1) average)
    BST tree;                           // find / list by name (sorted)
    int nextId;
    string lastError;

    static string clean(string s) {     // commas would break the comma-separated file
        for (char& c : s) if (c == ',' || c == '\n' || c == '\r') c = ' ';
        return s;
    }
    bool fail(const string& msg) { lastError = msg; return false; }

public:
    Inventory() : nextId(1) {}
    ~Inventory() { tree.clear(true); }  // frees every Product
    Inventory(const Inventory&) = delete;
    Inventory& operator=(const Inventory&) = delete;

    const string& error() const { return lastError; }
    int count() const { return tree.size(); }

    // ---------- F1: product management ----------
    bool addProduct(const string& barcode, string name, double price, int qty, string category) {
        name = clean(name); category = clean(category);
        if (barcode.empty() || barcode.find(',') != string::npos) return fail("Invalid barcode.");
        if (name.empty()) return fail("Name cannot be empty.");
        if (price < 0 || qty < 0) return fail("Price and quantity cannot be negative.");
        if (table.find(barcode)) return fail("This barcode already exists.");
        if (tree.search(name)) return fail("A product with this name already exists.");
        Product* p = new Product(nextId, barcode, name, price, qty, category);
        table.insert(p);
        tree.insert(name, p);
        nextId++;
        return true;
    }
    bool updateProduct(const string& barcode, string name, double price, int qty, string category) {
        Product* p = table.find(barcode);
        if (!p) return fail("Product not found.");
        name = clean(name); category = clean(category);
        if (name.empty()) return fail("Name cannot be empty.");
        if (price < 0 || qty < 0) return fail("Price and quantity cannot be negative.");
        if (toLower(name) != toLower(p->name)) {         // the BST key changes, so re-insert
            if (tree.search(name)) return fail("Another product already uses this name.");
            tree.remove(p->name);
            p->name = name;
            tree.insert(name, p);
        } else p->name = name;
        p->price = price; p->quantity = qty; p->category = category;
        return true;
    }
    bool deleteProduct(const string& barcode) {
        Product* p = table.find(barcode);
        if (!p) return fail("Product not found.");
        tree.remove(p->name);
        table.remove(barcode);
        delete p;
        return true;
    }

    // ---------- F2: search ----------
    Product* findByBarcode(const string& barcode) const { return table.find(barcode); }
    Product* findByName(const string& name) const { return tree.search(name); }
    int searchByPrefix(const string& prefix) const {
        Product::printHeader();
        int n = tree.prefixSearch(prefix);
        if (n == 0) cout << "(no products start with \"" << prefix << "\")\n";
        return n;
    }
    void displayAll() const {                           // sorted by name via in-order traversal
        Product::printHeader();
        tree.printInOrder();
        cout << "Total products: " << count() << "\n";
    }

    // ---------- stock changes (used by Manaal's billing) ----------
    bool reduceStock(const string& barcode, int qty) {
        Product* p = table.find(barcode);
        if (!p) return fail("Product not found.");
        if (qty <= 0 || qty > p->quantity) return fail("Not enough stock.");
        p->quantity -= qty;
        return true;
    }
    bool increaseStock(const string& barcode, int qty) {
        Product* p = table.find(barcode);
        if (!p) return fail("Product not found.");
        if (qty <= 0) return fail("Quantity must be positive.");
        p->quantity += qty;
        return true;
    }

    // ---------- F3: low-stock detection (Abdullah builds restock requests from this) ----------
    int collectLowStock(int threshold, Product** out, int maxCount) const {
        return tree.collectLowStock(threshold, out, maxCount);
    }
    void displayLowStock(int threshold = 10) const {
        int n = count();
        if (n == 0) { cout << "No products.\n"; return; }
        Product** list = new Product*[n];
        int found = tree.collectLowStock(threshold, list, n);
        if (found == 0) cout << "No product is below " << threshold << " units.\n";
        else {
            cout << "Products below " << threshold << " units:\n";
            Product::printHeader();
            for (int i = 0; i < found; i++) list[i]->print();
        }
        delete[] list;
    }

    // ---------- persistence: data/products.txt ----------
    // Line format: id,barcode,name,price,quantity,category
    bool saveToFile(const string& path) const {
        ofstream out(path);
        if (!out) return false;
        out << fixed << setprecision(2);
        tree.savePreOrder(out);        // pre-order keeps the tree shape when reloaded
        return true;
    }
    int loadFromFile(const string& path) {              // call once at start-up; returns count or -1
        ifstream in(path);
        if (!in) return -1;
        string line;
        int loaded = 0;
        while (getline(in, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string f[6];
            bool ok = true;
            for (int i = 0; i < 6 && ok; i++) ok = (bool)getline(ss, f[i], ',');
            if (!ok) continue;                          // skip a damaged line
            try {
                int id = stoi(f[0]); double price = stod(f[3]); int qty = stoi(f[4]);
                if (price < 0 || qty < 0 || f[1].empty() || f[2].empty()) continue;
                if (table.find(f[1]) || tree.search(f[2])) continue;
                Product* p = new Product(id, f[1], f[2], price, qty, f[5]);
                table.insert(p);
                tree.insert(f[2], p);
                if (id >= nextId) nextId = id + 1;
                loaded++;
            } catch (...) { continue; }
        }
        return loaded;
    }

    // ---------- numbers for the report ----------
    int treeHeight() const { return tree.height(); }
    int longestChain() const { return table.longestChain(); }
};
