// Report.h : reports and sorted views (Owner: Abdullah).
// Uses Alina's Inventory for products, Manaal's SalesHistory for sales, and Sorter for ordering.
#pragma once
#include "History.h"
#include "Sorter.h"
#include <climits>

class Report {
    struct SoldTotal { string barcode; string name; int units; double revenue; };
    struct DayTotal  { string date; int bills; int units; double revenue; double refunds; };

    // Copies every product pointer into a new array (caller deletes it). The BST gives them in name order.
    static Product** allProducts(const Inventory& inv, int& n) {
        n = inv.count();
        if (n == 0) return nullptr;
        Product** arr = new Product*[n];
        n = inv.collectLowStock(INT_MAX, arr, n);      // every quantity is below INT_MAX, so this returns all
        return arr;
    }

public:
    enum Algorithm { BUBBLE = 1, INSERTION = 2, MERGE = 3 };

    // F7: sort products by name, price or quantity with the chosen algorithm.
    static void showSorted(const Inventory& inv, SortKey key, Algorithm algo, bool ascending) {
        int n;
        Product** arr = allProducts(inv, n);
        if (!arr) { cout << "No products.\n"; return; }
        long comps;
        const char* algoName;
        if (algo == BUBBLE)         { comps = Sorter::bubbleSort(arr, n, key, ascending);    algoName = "bubble sort"; }
        else if (algo == INSERTION) { comps = Sorter::insertionSort(arr, n, key, ascending); algoName = "insertion sort"; }
        else                        { comps = Sorter::mergeSort(arr, n, key, ascending);     algoName = "merge sort"; }
        cout << "Products by " << Sorter::keyName(key) << (ascending ? " (low to high)" : " (high to low)")
             << ", using " << algoName << " (" << comps << " comparisons):\n";
        Product::printHeader();
        for (int i = 0; i < n; i++) arr[i]->print();
        delete[] arr;
    }

    // Runs all three sorts on the same data and prints the comparison counts (for the complexity section).
    static void compareSorts(const Inventory& inv) {
        int n;
        Product** base = allProducts(inv, n);
        if (!base) { cout << "No products.\n"; return; }
        Product** work = new Product*[n];
        SortKey keys[3] = {BY_NAME, BY_PRICE, BY_QUANTITY};
        cout << "Comparisons needed to sort " << n << " products:\n";
        cout << left << setw(12) << "Key" << right << setw(10) << "Bubble" << setw(12) << "Insertion" << setw(10) << "Merge" << "\n";
        for (SortKey key : keys) {
            long c[3];
            for (int a = 0; a < 3; a++) {
                for (int i = 0; i < n; i++) work[i] = base[i];
                c[a] = a == 0 ? Sorter::bubbleSort(work, n, key) : a == 1 ? Sorter::insertionSort(work, n, key) : Sorter::mergeSort(work, n, key);
            }
            cout << left << setw(12) << Sorter::keyName(key) << right << setw(10) << c[0] << setw(12) << c[1] << setw(10) << c[2] << "\n";
        }
        cout << "(Name order is already sorted, which is the best case for bubble and insertion sort.)\n";
        delete[] work;
        delete[] base;
    }

    // Search by product ID: sort a copy by ID with merge sort, then binary search.
    static Product* findById(const Inventory& inv, int id) {
        int n;
        Product** arr = allProducts(inv, n);
        if (!arr) return nullptr;
        Sorter::mergeSort(arr, n, BY_ID);
        Product* p = Sorter::binarySearchById(arr, n, id);
        delete[] arr;
        return p;
    }

    // Top-selling products: units sold minus units returned, highest first.
    static void topSelling(const SalesHistory& history, int topN) {
        int cap = 16, used = 0;
        SoldTotal* totals = new SoldTotal[cap];
        for (const SaleNode* s = history.first(); s; s = s->next) {
            const Bill* b = s->bill;
            double rate = (1 - b->getDiscountPercent() / 100.0) * (1 + b->getTaxPercent() / 100.0);
            for (const BillItem* it = b->firstItem(); it; it = it->next) {
                int units = it->quantity - it->returned;
                int idx = -1;
                for (int i = 0; i < used; i++) if (totals[i].barcode == it->barcode) { idx = i; break; }
                if (idx == -1) {
                    if (used == cap) {                 // grow the array
                        SoldTotal* bigger = new SoldTotal[cap * 2];
                        for (int i = 0; i < used; i++) bigger[i] = totals[i];
                        delete[] totals; totals = bigger; cap *= 2;
                    }
                    totals[used] = {it->barcode, it->name, 0, 0.0};
                    idx = used++;
                }
                totals[idx].units += units;
                totals[idx].revenue += units * it->price * rate;
            }
        }
        // insertion sort, highest units first
        for (int i = 1; i < used; i++) {
            SoldTotal cur = totals[i];
            int j = i - 1;
            while (j >= 0 && totals[j].units < cur.units) { totals[j + 1] = totals[j]; j--; }
            totals[j + 1] = cur;
        }
        if (used == 0) cout << "No sales yet.\n";
        else {
            cout << "Top " << (topN < used ? topN : used) << " selling products:\n";
            cout << left << setw(5) << "Rank" << setw(16) << "Barcode" << setw(24) << "Product" << right << setw(7) << "Units" << setw(12) << "Revenue" << "\n";
            for (int i = 0; i < used && i < topN; i++)
                cout << left << setw(5) << i + 1 << setw(16) << totals[i].barcode << setw(24) << totals[i].name
                     << right << setw(7) << totals[i].units << setw(12) << fixed << setprecision(2) << totals[i].revenue << "\n";
        }
        delete[] totals;
    }

    // Daily sales: bills, units and revenue per date, with refunds on the day they happened.
    static void dailySales(const SalesHistory& history) {
        int cap = 16, used = 0;
        DayTotal* days = new DayTotal[cap];
        auto dayIndex = [&](const string& date) {
            for (int i = 0; i < used; i++) if (days[i].date == date) return i;
            if (used == cap) {
                DayTotal* bigger = new DayTotal[cap * 2];
                for (int i = 0; i < used; i++) bigger[i] = days[i];
                delete[] days; days = bigger; cap *= 2;
            }
            days[used] = {date, 0, 0, 0.0, 0.0};
            return used++;
        };
        for (const SaleNode* s = history.first(); s; s = s->next) {
            int d = dayIndex(s->bill->getDate());
            days[d].bills++;
            days[d].units += s->bill->totalUnits();
            days[d].revenue += s->bill->total();
        }
        history.forEachReturn([&](const ReturnRecord& r) { days[dayIndex(r.date)].refunds += r.refund; });
        // insertion sort by date (YYYY-MM-DD sorts correctly as text)
        for (int i = 1; i < used; i++) {
            DayTotal cur = days[i];
            int j = i - 1;
            while (j >= 0 && days[j].date > cur.date) { days[j + 1] = days[j]; j--; }
            days[j + 1] = cur;
        }
        if (used == 0) cout << "No sales yet.\n";
        else {
            cout << left << setw(12) << "Date" << right << setw(7) << "Bills" << setw(7) << "Units" << setw(12) << "Revenue"
                 << setw(10) << "Refunds" << setw(12) << "Net" << "\n";
            cout << string(60, '-') << "\n";
            double grand = 0;
            for (int i = 0; i < used; i++) {
                double net = days[i].revenue - days[i].refunds;
                grand += net;
                cout << left << setw(12) << days[i].date << right << setw(7) << days[i].bills << setw(7) << days[i].units
                     << setw(12) << fixed << setprecision(2) << days[i].revenue << setw(10) << days[i].refunds << setw(12) << net << "\n";
            }
            cout << "Net sales overall: " << fixed << setprecision(2) << grand << "\n";
        }
        delete[] days;
    }

    // Inventory summary: product count, units on shelves, stock value, low-stock count.
    static void inventorySummary(const Inventory& inv, int threshold) {
        int n;
        Product** arr = allProducts(inv, n);
        if (!arr) { cout << "No products.\n"; return; }
        long units = 0; double value = 0; int low = 0, out = 0;
        Product* mostValuable = arr[0];
        for (int i = 0; i < n; i++) {
            units += arr[i]->quantity;
            value += arr[i]->price * arr[i]->quantity;
            if (arr[i]->quantity < threshold) low++;
            if (arr[i]->quantity == 0) out++;
            if (arr[i]->price * arr[i]->quantity > mostValuable->price * mostValuable->quantity) mostValuable = arr[i];
        }
        cout << "Inventory summary\n"
             << "  Products:            " << n << "\n"
             << "  Units in stock:      " << units << "\n"
             << "  Stock value:         " << fixed << setprecision(2) << value << "\n"
             << "  Below " << threshold << " units:      " << low << "\n"
             << "  Out of stock:        " << out << "\n"
             << "  Highest stock value: " << mostValuable->name << "\n";
        delete[] arr;
    }

    static void salesSummary(const SalesHistory& history) {
        double revenue = 0; int units = 0;
        for (const SaleNode* s = history.first(); s; s = s->next) { revenue += s->bill->total(); units += s->bill->totalUnits(); }
        double refunds = history.totalRefunds();
        cout << "Sales summary\n"
             << "  Bills:        " << history.size() << "\n"
             << "  Units sold:   " << units << "\n"
             << "  Revenue:      " << fixed << setprecision(2) << revenue << "\n"
             << "  Returns:      " << history.returnCount() << " (refunded " << refunds << ")\n"
             << "  Net sales:    " << revenue - refunds << "\n";
    }
};
