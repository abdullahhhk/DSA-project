// test_queues_reports.cpp : tests for Abdullah's module (queues, restock, sorting, reports).
// Build: g++ -std=c++11 -Wall -o test_queues_reports test_queues_reports.cpp   (run from the repo folder)
#include "Report.h"
#include "Restock.h"
#include "ArrayQueue.h"
#include <cassert>

static int passed = 0;
#define CHECK(cond) do { assert(cond); passed++; } while (0)

int main() {
    // ---- circular queue: wrap-around, full and empty ----
    ArrayQueue<Customer> q(3);
    Customer c;
    CHECK(q.isEmpty() && !q.dequeue(c));
    CHECK(q.enqueue({1, "A"}) && q.enqueue({2, "B"}) && q.enqueue({3, "C"}) && q.isFull() && !q.enqueue({4, "D"}));
    CHECK(q.dequeue(c) && c.number == 1);
    CHECK(q.enqueue({4, "D"}));                          // uses the freed slot at index 0
    int order[4], k = 0;
    q.forEach([&](const Customer& x) { order[k++] = x.number; });
    CHECK(k == 3 && order[0] == 2 && order[1] == 3 && order[2] == 4);

    // ---- linked queue ----
    LinkedQueue<int> lq;
    for (int i = 1; i <= 4; i++) lq.enqueue(i);
    int v;
    CHECK(lq.dequeue(v) && v == 1 && lq.size() == 3 && lq.any([](int x) { return x == 4; }));

    // ---- data ----
    Inventory inv;
    CHECK(inv.loadFromFile("data/products.txt") == 20);

    // ---- sorting: all three give the same order ----
    int n = inv.count();
    Product** a = new Product*[n];
    Product** b = new Product*[n];
    Product** m = new Product*[n];
    inv.collectLowStock(1000000, a, n);
    for (int i = 0; i < n; i++) b[i] = m[i] = a[i];
    Sorter::bubbleSort(a, n, BY_PRICE);
    Sorter::insertionSort(b, n, BY_PRICE);
    long mergeComps = Sorter::mergeSort(m, n, BY_PRICE);
    for (int i = 1; i < n; i++) CHECK(a[i - 1]->price <= a[i]->price);
    for (int i = 0; i < n; i++) CHECK(a[i]->price == b[i]->price && a[i]->price == m[i]->price);
    CHECK(mergeComps > 0);
    Sorter::mergeSort(m, n, BY_QUANTITY, false);
    for (int i = 1; i < n; i++) CHECK(m[i - 1]->quantity >= m[i]->quantity);
    Sorter::mergeSort(m, n, BY_ID);
    CHECK(Sorter::binarySearchById(m, n, 7)->name == "Tea 450g");
    CHECK(Sorter::binarySearchById(m, n, 99) == nullptr);
    CHECK(Report::findById(inv, 1)->name == "Milk 1L");
    delete[] a; delete[] b; delete[] m;

    // ---- restock (F3, second half) ----
    RestockManager r;
    int created = r.createRequestsForLowStock(inv, 10, 50);
    CHECK(created == 7);                                 // the 7 products below 10 in the sample file
    CHECK(r.createRequestsForLowStock(inv, 10, 50) == 0);   // no duplicates
    CHECK(!r.requestRestock(inv, "8901000000080", 5));      // coffee already waiting
    RestockRequest done;
    CHECK(r.receiveNext(inv, done) && inv.findByBarcode(done.barcode)->quantity == 50);
    CHECK(r.pendingCount() == 6);
    CHECK(r.saveToFile("test_restock_tmp.txt"));
    RestockManager r2;
    CHECK(r2.loadFromFile("test_restock_tmp.txt") == 6);
    remove("test_restock_tmp.txt");

    // ---- reports run on real data ----
    SalesHistory h;
    Bill* bill = new Bill(1, "cashier", "2026-12-15");
    bill->addItem(inv, "8901000000011", 3);
    bill->addItem(inv, "8901000000158", 5);
    h.addBill(bill);
    Report::showSorted(inv, BY_NAME, Report::MERGE, true);
    Report::compareSorts(inv);
    Report::topSelling(h, 5);
    Report::dailySales(h);
    Report::inventorySummary(inv, 10);
    Report::salesSummary(h);

    cout << "\nAll " << passed << " queue, sorting and report checks passed.\n";
    return 0;
}
