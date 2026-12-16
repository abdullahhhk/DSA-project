// Product.h : the shared Product record used by every module (Owner: Alina).
// Fields agreed by the team: id, barcode, name, price, quantity, category.
// File line format (data/products.txt): id,barcode,name,price,quantity,category
#pragma once
#include <iostream>
#include <iomanip>
#include <string>
using namespace std;

// Lower-case copy of a string. The BST compares names with this, so "Milk" and "milk" are the same product.
inline string toLower(string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    return s;
}

class Product {
public:
    int id;
    string barcode;
    string name;
    double price;
    int quantity;
    string category;

    Product() : id(0), price(0.0), quantity(0) {}
    Product(int id, const string& barcode, const string& name, double price, int quantity, const string& category)
        : id(id), barcode(barcode), name(name), price(price), quantity(quantity), category(category) {}

    bool isLowStock(int threshold) const { return quantity < threshold; }

    // One table row. Call printHeader() once before printing a list of rows.
    static void printHeader() {
        cout << left << setw(5) << "ID" << setw(14) << "Barcode" << setw(24) << "Name"
             << right << setw(10) << "Price" << setw(8) << "Qty" << "  " << left << "Category" << "\n";
        cout << string(75, '-') << "\n";
    }
    void print() const {
        cout << left << setw(5) << id << setw(14) << barcode << setw(24) << name
             << right << setw(10) << fixed << setprecision(2) << price << setw(8) << quantity
             << "  " << left << category << "\n";
    }

    // F2 "show product details": full card for a single product.
    void printDetails() const {
        cout << "----------------------------\n"
             << "ID       : " << id << "\n"
             << "Barcode  : " << barcode << "\n"
             << "Name     : " << name << "\n"
             << "Price    : " << fixed << setprecision(2) << price << "\n"
             << "Quantity : " << quantity << "\n"
             << "Category : " << category << "\n"
             << "----------------------------\n";
    }
};
