#pragma once
#include "Inventory.h"
#include "ArrayStack.h"
#include <ctime>

inline string todayDate() {             
    time_t now = time(nullptr);
    tm* t = localtime(&now);
    char buf[11];
    strftime(buf, sizeof(buf), "%Y-%m-%d", t);
    return string(buf);
}

struct BillItem {                       
    string barcode;
    string name;
    double price;                       
    int quantity;
    int returned;                       
    BillItem* next;
    BillItem(const string& b, const string& n, double p, int q)
        : barcode(b), name(n), price(p), quantity(q), returned(0), next(nullptr) {}
    double lineTotal() const { return price * quantity; }
};

struct ScanRecord {                     
    string barcode;
    int quantity;
};

class Bill {
    int id;
    string date;
    string cashier;
    BillItem* head;
    BillItem* tail;
    int itemCount;                      
    double discountPercent;
    double taxPercent;
    ArrayStack<ScanRecord> undoStack;
    string lastError;

    bool fail(const string& msg) { lastError = msg; return false; }

    static double sumFrom(const BillItem* node) {
        if (node == nullptr) return 0.0;                 
        return node->lineTotal() + sumFrom(node->next);
    }
    BillItem* findNode(const string& barcode) const {
        for (BillItem* cur = head; cur; cur = cur->next)
            if (cur->barcode == barcode) return cur;
        return nullptr;
    }
    void unlink(BillItem* target) {
        BillItem* prev = nullptr;
        BillItem* cur = head;
        while (cur && cur != target) { prev = cur; cur = cur->next; }
        if (!cur) return;
        if (prev) prev->next = cur->next; else head = cur->next;
        if (tail == cur) tail = prev;
        delete cur;
        itemCount--;
    }
    void append(BillItem* node) {
        if (!head) head = tail = node;
        else { tail->next = node; tail = node; }
        itemCount++;
    }

public:
    Bill(int id, const string& cashier, const string& date = todayDate())
        : id(id), date(date), cashier(cashier), head(nullptr), tail(nullptr), itemCount(0),
          discountPercent(0), taxPercent(0), undoStack(100) {}
    ~Bill() { clearItems(); }
    Bill(const Bill&) = delete;
    Bill& operator=(const Bill&) = delete;

    int getId() const { return id; }
    const string& getDate() const { return date; }
    const string& getCashier() const { return cashier; }
    const BillItem* firstItem() const { return head; }
    BillItem* findItem(const string& barcode) { return findNode(barcode); }
    int getItemCount() const { return itemCount; }
    bool isEmpty() const { return head == nullptr; }
    double getDiscountPercent() const { return discountPercent; }
    double getTaxPercent() const { return taxPercent; }
    const string& error() const { return lastError; }

    bool addItem(Inventory& inv, const string& barcode, int qty) {
        if (qty <= 0) return fail("Quantity must be positive.");
        Product* p = inv.findByBarcode(barcode);
        if (!p) return fail("No product with this barcode.");
        if (!inv.reduceStock(barcode, qty)) return fail("Not enough stock (only " + to_string(p->quantity) + " left).");
        BillItem* node = findNode(barcode);
        if (node) node->quantity += qty;              
        else append(new BillItem(barcode, p->name, p->price, qty));
        undoStack.push({barcode, qty});
        return true;
    }

    bool removeItem(Inventory& inv, const string& barcode) {
        BillItem* node = findNode(barcode);
        if (!node) return fail("This item is not on the bill.");
        inv.increaseStock(barcode, node->quantity);    
        unlink(node);
        return true;
    }

    bool undoLastScan(Inventory& inv, string& undoneName, int& undoneQty) {
        ScanRecord last;
        while (undoStack.pop(last)) {
            BillItem* node = findNode(last.barcode);
            if (!node) continue;                       
            int qty = last.quantity < node->quantity ? last.quantity : node->quantity;
            undoneName = node->name;
            undoneQty = qty;
            inv.increaseStock(last.barcode, qty);
            node->quantity -= qty;
            if (node->quantity == 0) unlink(node);
            return true;
        }
        return fail("Nothing to undo.");
    }

    bool setDiscount(double percent) {
        if (percent < 0 || percent > 100) return fail("Discount must be between 0 and 100 percent.");
        discountPercent = percent; return true;
    }
    bool setTax(double percent) {
        if (percent < 0 || percent > 100) return fail("Tax must be between 0 and 100 percent.");
        taxPercent = percent; return true;
    }

    double subtotal() const { return sumFrom(head); }
    double discountAmount() const { return subtotal() * discountPercent / 100.0; }
    double taxAmount() const { return (subtotal() - discountAmount()) * taxPercent / 100.0; }
    double total() const { return subtotal() - discountAmount() + taxAmount(); }
    int totalUnits() const { int n = 0; for (BillItem* c = head; c; c = c->next) n += c->quantity; return n; }

    void printReceipt() const {
        cout << "\n========== SUPERMARKET RECEIPT ==========\n";
        cout << "Bill #" << id << "   Date: " << date << "\nCashier: " << cashier << "\n";
        cout << "-----------------------------------------\n";
        cout << left << setw(20) << "Item" << right << setw(5) << "Qty" << setw(8) << "Price" << setw(9) << "Amount" << "\n";
        for (BillItem* c = head; c; c = c->next) {
            string shortName = c->name.size() > 19 ? c->name.substr(0, 19) : c->name;
            cout << left << setw(20) << shortName << right << setw(5) << c->quantity
                 << setw(8) << fixed << setprecision(2) << c->price << setw(9) << c->lineTotal() << "\n";
            if (c->returned > 0) cout << "   (returned: " << c->returned << ")\n";
        }
        cout << "-----------------------------------------\n";
        cout << left << setw(25) << "Subtotal" << right << setw(17) << subtotal() << "\n";
        cout << left << setw(25) << ("Discount (" + fmt(discountPercent) + "%)") << right << setw(17) << -discountAmount() << "\n";
        cout << left << setw(25) << ("Tax (" + fmt(taxPercent) + "%)") << right << setw(17) << taxAmount() << "\n";
        cout << left << setw(25) << "TOTAL" << right << setw(17) << total() << "\n";
        cout << "=========================================\n\n";
    }

    void cancel(Inventory& inv) {
        for (BillItem* c = head; c; c = c->next) inv.increaseStock(c->barcode, c->quantity);
        clearItems();
    }
    void setRates(double discount, double tax) { discountPercent = discount; taxPercent = tax; }
    void addLoadedItem(const string& barcode, const string& name, double price, int qty, int returned) {
        BillItem* node = new BillItem(barcode, name, price, qty);
        node->returned = returned;
        append(node);
    }
    void clearItems() {
        while (head) { BillItem* n = head->next; delete head; head = n; }
        tail = nullptr; itemCount = 0;
        undoStack.clear();
    }

private:
    static string fmt(double v) {        
        string s = to_string(v);
        s.erase(s.find_last_not_of('0') + 1);
        if (!s.empty() && s.back() == '.') s.pop_back();
        return s;
    }
};
