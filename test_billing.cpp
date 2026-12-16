#include "History.h"
#include <cassert>
#include <cmath>

static int passed = 0;
#define CHECK(cond) do { assert(cond); passed++; } while (0)
static bool near(double a, double b) { return fabs(a - b) < 0.01; }

int main() {
    ArrayStack<int> as(3);
    int v;
    CHECK(as.isEmpty() && !as.pop(v));
    as.push(1); as.push(2); as.push(3); as.push(4);      // full: oldest (1) is dropped
    CHECK(as.size() == 3 && as.pop(v) && v == 4 && as.pop(v) && v == 3 && as.pop(v) && v == 2 && !as.pop(v));
    LinkedStack<int> ls;
    for (int i = 1; i <= 5; i++) ls.push(i);
    CHECK(ls.size() == 5 && ls.peek(v) && v == 5 && ls.pop(v) && v == 5 && ls.size() == 4);

    Inventory inv;
    inv.addProduct("111", "Milk", 100.0, 10, "Dairy");
    inv.addProduct("222", "Bread", 50.0, 5, "Bakery");
    Bill* b = new Bill(1, "cashier", "2026-12-15");
    CHECK(b->addItem(inv, "111", 2));
    CHECK(b->addItem(inv, "222", 3));
    CHECK(b->addItem(inv, "111", 1));                    
    CHECK(b->getItemCount() == 2 && inv.findByBarcode("111")->quantity == 7);
    CHECK(!b->addItem(inv, "222", 10));                  
    CHECK(!b->addItem(inv, "999", 1));                   
    CHECK(near(b->subtotal(), 450.0));                   

    string name; int qty;
    CHECK(b->undoLastScan(inv, name, qty) && name == "Milk" && qty == 1);
    CHECK(inv.findByBarcode("111")->quantity == 8 && near(b->subtotal(), 350.0));
    CHECK(b->removeItem(inv, "222") && inv.findByBarcode("222")->quantity == 5);
    CHECK(b->undoLastScan(inv, name, qty) && name == "Milk" && qty == 2);   
    CHECK(b->isEmpty() && !b->undoLastScan(inv, name, qty));

    CHECK(b->addItem(inv, "111", 4));                    
    CHECK(b->setDiscount(10) && b->setTax(5) && !b->setDiscount(150));
    CHECK(near(b->discountAmount(), 40.0) && near(b->taxAmount(), 18.0) && near(b->total(), 378.0));
    b->printReceipt();

    SalesHistory h;
    h.addBill(b);                                        
    Bill* b2 = new Bill(h.peekNextBillId(), "cashier", "2026-12-16");
    CHECK(b2->getId() == 2);
    CHECK(b2->addItem(inv, "222", 2));
    h.addBill(b2);
    CHECK(h.size() == 2 && h.current()->getId() == 2);
    CHECK(h.movePrev() && h.current()->getId() == 1 && !h.movePrev());
    CHECK(h.moveNext() && h.current()->getId() == 2 && !h.moveNext());

    double refund;
    CHECK(h.processReturn(inv, 1, "111", 1, refund) && near(refund, 94.5));    
    CHECK(inv.findByBarcode("111")->quantity == 7);
    CHECK(!h.processReturn(inv, 1, "111", 4, refund));                       
    CHECK(!h.processReturn(inv, 9, "111", 1, refund));                       
    CHECK(h.returnCount() == 1);

   
    CHECK(h.saveToFile("test_sales_tmp.txt"));
    SalesHistory h2;
    CHECK(h2.loadFromFile("test_sales_tmp.txt") == 2);
    CHECK(h2.returnCount() == 1 && near(h2.findBill(1)->total(), 378.0));
    CHECK(h2.findBill(1)->findItem("111")->returned == 1);
    CHECK(h2.peekNextBillId() == 3);
    remove("test_sales_tmp.txt");

    cout << "\nAll " << passed << " billing checks passed.\n";
    return 0;
}
