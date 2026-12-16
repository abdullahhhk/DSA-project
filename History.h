#pragma once
#include "Bill.h"
#include "LinkedStack.h"

struct ReturnRecord {
    int billId;
    string barcode;
    string name;
    int quantity;
    double refund;
    string date;
};

struct SaleNode {                       
    Bill* bill;                         
    SaleNode* prev;
    SaleNode* next;
    explicit SaleNode(Bill* b) : bill(b), prev(nullptr), next(nullptr) {}
};

class SalesHistory {
    SaleNode* head;
    SaleNode* tail;
    SaleNode* cursor;                   
    int count;
    int nextBillId;
    LinkedStack<ReturnRecord> returns;
    string lastError;

    bool fail(const string& msg) { lastError = msg; return false; }
    static string clean(string s) { for (char& c : s) if (c == ',' || c == '\n' || c == '\r') c = ' '; return s; }

public:
    SalesHistory() : head(nullptr), tail(nullptr), cursor(nullptr), count(0), nextBillId(1) {}
    ~SalesHistory() { clear(); }
    SalesHistory(const SalesHistory&) = delete;
    SalesHistory& operator=(const SalesHistory&) = delete;

    const string& error() const { return lastError; }
    int size() const { return count; }
    int returnCount() const { return returns.size(); }
    int peekNextBillId() const { return nextBillId; }   
    const SaleNode* first() const { return head; }          

    void addBill(Bill* bill) {
        SaleNode* node = new SaleNode(bill);
        if (!tail) head = tail = node;
        else { tail->next = node; node->prev = tail; tail = node; }
        cursor = tail;
        count++;
        if (bill->getId() >= nextBillId) nextBillId = bill->getId() + 1;
    }

    Bill* findBill(int billId) const {
        for (SaleNode* n = head; n; n = n->next) if (n->bill->getId() == billId) return n->bill;
        return nullptr;
    }
    const Bill* current() const { return cursor ? cursor->bill : nullptr; }
    bool moveNext() { if (cursor && cursor->next) { cursor = cursor->next; return true; } return false; }
    bool movePrev() { if (cursor && cursor->prev) { cursor = cursor->prev; return true; } return false; }
    void moveToLatest() { cursor = tail; }

    void printSummaryList() const {
        if (!head) { cout << "No sales yet.\n"; return; }
        cout << left << setw(8) << "Bill" << setw(12) << "Date" << setw(14) << "Cashier" << right << setw(7) << "Items" << setw(12) << "Total" << "\n";
        cout << string(53, '-') << "\n";
        for (SaleNode* n = head; n; n = n->next) {
            const Bill* b = n->bill;
            cout << left << setw(8) << b->getId() << setw(12) << b->getDate() << setw(14) << b->getCashier()
                 << right << setw(7) << b->totalUnits() << setw(12) << fixed << setprecision(2) << b->total() << "\n";
        }
    }
    bool processReturn(Inventory& inv, int billId, const string& barcode, int qty, double& refund) {
        Bill* bill = findBill(billId);
        if (!bill) return fail("No bill with this number.");
        BillItem* item = bill->findItem(barcode);
        if (!item) return fail("That product is not on this bill.");
        if (qty <= 0) return fail("Quantity must be positive.");
        if (qty > item->quantity - item->returned) return fail("Only " + to_string(item->quantity - item->returned) + " can still be returned.");
        item->returned += qty;
        double rate = (1 - bill->getDiscountPercent() / 100.0) * (1 + bill->getTaxPercent() / 100.0);
        refund = item->price * qty * rate;
        if (inv.findByBarcode(barcode)) inv.increaseStock(barcode, qty);
        returns.push({billId, barcode, item->name, qty, refund, todayDate()});
        return true;
    }
    bool lastReturn(ReturnRecord& out) const { return returns.peek(out); }
    void printReturns() const {
        if (returns.isEmpty()) { cout << "No returns yet.\n"; return; }
        cout << "Returns, newest first:\n";
        cout << left << setw(8) << "Bill" << setw(16) << "Barcode" << setw(22) << "Item" << right << setw(5) << "Qty"
             << setw(11) << "Refund" << "  Date\n";
        returns.forEach([](const ReturnRecord& r) {
            cout << left << setw(8) << r.billId << setw(16) << r.barcode << setw(22) << r.name << right << setw(5) << r.quantity
                 << setw(11) << fixed << setprecision(2) << r.refund << "  " << r.date << "\n";
        });
    }
    double totalRefunds() const { double s = 0; returns.forEach([&s](const ReturnRecord& r) { s += r.refund; }); return s; }
    template <class F> void forEachReturn(F visit) const { returns.forEach(visit); }

    bool saveToFile(const string& path) const {
        ofstream out(path);
        if (!out) return false;
        out << fixed << setprecision(2);
        for (SaleNode* n = head; n; n = n->next) {
            const Bill* b = n->bill;
            out << "B," << b->getId() << ',' << b->getDate() << ',' << clean(b->getCashier()) << ','
                << b->getDiscountPercent() << ',' << b->getTaxPercent() << ',' << b->total() << '\n';
            for (const BillItem* it = b->firstItem(); it; it = it->next)
                out << "I," << b->getId() << ',' << it->barcode << ',' << clean(it->name) << ',' << it->price << ','
                    << it->quantity << ',' << it->returned << '\n';
        }
        returns.forEachOldestFirst([&out](const ReturnRecord& r) {
            out << "R," << r.billId << ',' << r.barcode << ',' << clean(r.name) << ',' << r.quantity << ','
                << r.refund << ',' << r.date << '\n';
        });
        return true;
    }
    int loadFromFile(const string& path) {                 
        ifstream in(path);
        if (!in) return -1;
        string line;
        int loaded = 0;
        while (getline(in, line)) {
            if (line.size() < 2) continue;
            stringstream ss(line);
            string f[8];
            int n = 0;
            while (n < 8 && getline(ss, f[n], ',')) n++;
            try {
                if (f[0] == "B" && n >= 7) {
                    Bill* b = new Bill(stoi(f[1]), f[3], f[2]);
                    b->setRates(stod(f[4]), stod(f[5]));
                    addBill(b);
                    loaded++;
                } else if (f[0] == "I" && n >= 7) {
                    Bill* b = findBill(stoi(f[1]));
                    if (b) b->addLoadedItem(f[2], f[3], stod(f[4]), stoi(f[5]), stoi(f[6]));
                } else if (f[0] == "R" && n >= 7) {
                    returns.push({stoi(f[1]), f[2], f[3], stoi(f[4]), stod(f[5]), f[6]});
                }
            } catch (...) { continue; }                      
        }
        cursor = tail;
        return loaded;
    }

    void clear() {
        while (head) { SaleNode* n = head->next; delete head->bill; delete head; head = n; }
        tail = cursor = nullptr;
        count = 0;
        returns.clear();
    }
};
