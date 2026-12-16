// Restock.h : restock half of F3 (Owner: Abdullah).
// Alina's Inventory finds the low-stock products; this class turns them into restock requests,
// keeps them in a linked-list queue (FIFO), and adds the stock back when a delivery is received.
// File data/restock.txt keeps the pending requests, one per line:
//   requestId,barcode,productName,quantity,date
#pragma once
#include "Inventory.h"
#include "LinkedQueue.h"
#include <ctime>

struct RestockRequest {
    int id;
    string barcode;
    string name;
    int quantity;
    string date;
};

class RestockManager {
    LinkedQueue<RestockRequest> pending;
    int nextId;
    int received;                       // deliveries received in this session
    string lastError;

    bool fail(const string& msg) { lastError = msg; return false; }
    static string dateNow() {
        time_t now = time(nullptr);
        char buf[11];
        strftime(buf, sizeof(buf), "%Y-%m-%d", localtime(&now));
        return string(buf);
    }

public:
    RestockManager() : nextId(1), received(0) {}

    const string& error() const { return lastError; }
    int pendingCount() const { return pending.size(); }
    int receivedCount() const { return received; }

    bool hasPendingFor(const string& barcode) const {
        return pending.any([&barcode](const RestockRequest& r) { return r.barcode == barcode; });
    }

    // Manual request for one product.
    bool requestRestock(const Inventory& inv, const string& barcode, int qty) {
        Product* p = inv.findByBarcode(barcode);
        if (!p) return fail("Product not found.");
        if (qty <= 0) return fail("Quantity must be positive.");
        if (hasPendingFor(barcode)) return fail("A request for this product is already waiting.");
        pending.enqueue({nextId++, p->barcode, p->name, qty, dateNow()});
        return true;
    }

    // Automatic: one request for every product below the threshold, ordering enough to reach `target`.
    int createRequestsForLowStock(const Inventory& inv, int threshold, int target) {
        int n = inv.count();
        if (n == 0) return 0;
        Product** low = new Product*[n];
        int found = inv.collectLowStock(threshold, low, n);
        int created = 0;
        for (int i = 0; i < found; i++) {
            if (hasPendingFor(low[i]->barcode)) continue;
            int qty = target - low[i]->quantity;
            if (qty <= 0) qty = threshold;
            pending.enqueue({nextId++, low[i]->barcode, low[i]->name, qty, dateNow()});
            created++;
        }
        delete[] low;
        return created;
    }

    // The oldest request's delivery arrives: add its quantity to the stock.
    bool receiveNext(Inventory& inv, RestockRequest& done) {
        if (!pending.dequeue(done)) return fail("No pending restock requests.");
        if (!inv.increaseStock(done.barcode, done.quantity))
            return fail("Product " + done.name + " no longer exists, request dropped.");
        received++;
        return true;
    }

    void display() const {
        if (pending.isEmpty()) { cout << "No pending restock requests.\n"; return; }
        cout << left << setw(6) << "Req" << setw(16) << "Barcode" << setw(24) << "Product" << right << setw(6) << "Qty" << "  Date\n";
        cout << string(64, '-') << "\n";
        pending.forEach([](const RestockRequest& r) {
            cout << left << setw(6) << r.id << setw(16) << r.barcode << setw(24) << r.name << right << setw(6) << r.quantity << "  " << r.date << "\n";
        });
    }

    bool saveToFile(const string& path) const {
        ofstream out(path);
        if (!out) return false;
        pending.forEach([&out](const RestockRequest& r) {
            out << r.id << ',' << r.barcode << ',' << r.name << ',' << r.quantity << ',' << r.date << '\n';
        });
        return true;
    }
    int loadFromFile(const string& path) {
        ifstream in(path);
        if (!in) return -1;
        string line;
        int loaded = 0;
        while (getline(in, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string f[5];
            bool ok = true;
            for (int i = 0; i < 5 && ok; i++) ok = (bool)getline(ss, f[i], ',');
            if (!ok) continue;
            try {
                RestockRequest r{stoi(f[0]), f[1], f[2], stoi(f[3]), f[4]};
                if (r.quantity <= 0 || hasPendingFor(r.barcode)) continue;
                pending.enqueue(r);
                if (r.id >= nextId) nextId = r.id + 1;
                loaded++;
            } catch (...) { continue; }
        }
        return loaded;
    }
};
