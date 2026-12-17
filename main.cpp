
#include "Inventory.h"      
#include "History.h"        
#include "ArrayQueue.h"     
#include "Restock.h"        
#include "Report.h"         
#include "User.h"           
#include "CounterRing.h"    
#include "Graph.h"          

const string PRODUCTS_FILE = "data/products.txt";
const string USERS_FILE    = "data/users.txt";
const string SALES_FILE    = "data/sales.txt";
const string RESTOCK_FILE  = "data/restock.txt";
const int LOW_STOCK_THRESHOLD = 10;
const int RESTOCK_TARGET = 50;          
const int NUMBER_OF_COUNTERS = 3;


bool inputEnded = false;                

bool readLine(const string& prompt, string& out) {
    cout << prompt;
    if (!getline(cin, out)) { inputEnded = true; out.clear(); return false; }
    if (!out.empty() && out.back() == '\r') out.pop_back();
    size_t a = out.find_first_not_of(" \t"), b = out.find_last_not_of(" \t");
    out = (a == string::npos) ? "" : out.substr(a, b - a + 1);
    return true;
}
bool readInt(const string& prompt, int& out) {
    string s;
    while (readLine(prompt, s)) {
        try { size_t used; out = stoi(s, &used); if (used == s.size()) return true; } catch (...) {}
        cout << "Please enter a whole number.\n";
    }
    return false;
}
bool readDouble(const string& prompt, double& out) {
    string s;
    while (readLine(prompt, s)) {
        try { size_t used; out = stod(s, &used); if (used == s.size()) return true; } catch (...) {}
        cout << "Please enter a number.\n";
    }
    return false;
}
int menuChoice() { int c; return readInt("Choice: ", c) ? c : 0; }

void pause() { string s; readLine("\nPress Enter to continue...", s); }


struct Supermarket {
    Inventory inventory;
    SalesHistory history;
    RestockManager restock;
    UserManager users;
    ArrayQueue<Customer> checkoutQueue;
    CounterRing counters;
    Graph storeMap;
    int nextTicket;

    Supermarket() : checkoutQueue(50), nextTicket(1) {
        for (int i = 0; i < NUMBER_OF_COUNTERS; i++) counters.addCounter();
        storeMap.buildDefaultStore();
    }

    void loadAll() {
        int p = inventory.loadFromFile(PRODUCTS_FILE);
        int u = users.loadFromFile(USERS_FILE);
        if (u <= 0) { users.createDefaultUsers(); u = users.size(); cout << "(No users file: created admin/admin123, manager/manager123, cashier/cashier123)\n"; }
        int s = history.loadFromFile(SALES_FILE);
        int r = restock.loadFromFile(RESTOCK_FILE);
        cout << "Loaded " << (p < 0 ? 0 : p) << " products, " << u << " users, " << (s < 0 ? 0 : s)
             << " bills, " << (r < 0 ? 0 : r) << " restock requests.\n";
    }
    void saveAll() const {
        bool ok = inventory.saveToFile(PRODUCTS_FILE) & users.saveToFile(USERS_FILE)
                & history.saveToFile(SALES_FILE) & restock.saveToFile(RESTOCK_FILE);
        cout << (ok ? "All data saved.\n" : "Warning: could not save some files. Does the data folder exist?\n");
    }
};


int lowStockCount(const Supermarket& s) {
    int n = s.inventory.count();
    if (n == 0) return 0;
    Product** list = new Product*[n];
    int found = s.inventory.collectLowStock(LOW_STOCK_THRESHOLD, list, n);
    delete[] list;
    return found;
}
void showStockAlert(const Supermarket& s) {
    int low = lowStockCount(s);
    if (low > 0) cout << "\n*** STOCK ALERT: " << low << " product(s) below " << LOW_STOCK_THRESHOLD
                      << " units. See 'Stock alerts and restocking'. *\n";
}


Product* askForProduct(Supermarket& s) {
    string key;
    if (!readLine("Barcode or product name: ", key)) return nullptr;
    Product* p = s.inventory.findByBarcode(key);
    if (!p) p = s.inventory.findByName(key);
    if (!p) cout << "Product not found.\n";
    return p;
}

void productsMenu(Supermarket& s, const User& user) {
    while (!inputEnded) {
        cout << "\n--- Products ---\n"
             << "1. View all products (sorted by name)\n2. Find by barcode\n3. Find by name\n"
             << "4. Find by product ID\n5. Search names starting with...\n";
        if (user.canEditProducts()) cout << "6. Add product\n7. Update product\n8. Delete product\n";
        cout << "0. Back\n";
        int c = menuChoice();
        if (c == 0) return;
        string text;
        if (c == 1) s.inventory.displayAll();
        else if (c == 2) {
            if (!readLine("Barcode: ", text)) return;
            Product* p = s.inventory.findByBarcode(text);
            if (p) p->printDetails(); else cout << "No product with this barcode.\n";
        } else if (c == 3) {
            if (!readLine("Name: ", text)) return;
            Product* p = s.inventory.findByName(text);
            if (p) p->printDetails();
            else {                                       
                cout << "No product named exactly \"" << text << "\". Products starting with it:\n";
                s.inventory.searchByPrefix(text);
            }
        } else if (c == 4) {
            int id;
            if (!readInt("Product ID: ", id)) return;
            Product* p = Report::findById(s.inventory, id);
            if (p) p->printDetails(); else cout << "No product with this ID.\n";
        } else if (c == 5) {
            if (!readLine("Starts with: ", text)) return;
            s.inventory.searchByPrefix(text);
        } else if (c == 6 && user.canEditProducts()) {
            string barcode, name, category; double price; int qty;
            if (!readLine("Barcode: ", barcode) || !readLine("Name: ", name) || !readDouble("Price: ", price)
                || !readInt("Quantity: ", qty) || !readLine("Category: ", category)) return;
            if (s.inventory.addProduct(barcode, name, price, qty, category)) { cout << "Product added.\n"; s.inventory.saveToFile(PRODUCTS_FILE); }
            else cout << "Error: " << s.inventory.error() << "\n";
        } else if (c == 7 && user.canEditProducts()) {
            string barcode, name, category; double price; int qty;
            if (!readLine("Barcode of the product to update: ", barcode)) return;
            Product* p = s.inventory.findByBarcode(barcode);
            if (!p) { cout << "Product not found.\n"; continue; }
            p->printDetails();
            cout << "(Press Enter to keep the current value.)\n";
            if (!readLine("New name: ", name)) return;
            if (name.empty()) name = p->name;
            if (!readLine("New category: ", category)) return;
            if (category.empty()) category = p->category;
            string t;
            price = p->price; qty = p->quantity;
            if (!readLine("New price: ", t)) return;
            if (!t.empty()) { try { price = stod(t); } catch (...) { cout << "Invalid price, kept the old one.\n"; } }
            if (!readLine("New quantity: ", t)) return;
            if (!t.empty()) { try { qty = stoi(t); } catch (...) { cout << "Invalid quantity, kept the old one.\n"; } }
            if (s.inventory.updateProduct(barcode, name, price, qty, category)) { cout << "Product updated.\n"; s.inventory.saveToFile(PRODUCTS_FILE); }
            else cout << "Error: " << s.inventory.error() << "\n";
        } else if (c == 8 && user.canEditProducts()) {
            if (!readLine("Barcode of the product to delete: ", text)) return;
            if (s.inventory.deleteProduct(text)) { cout << "Product deleted.\n"; s.inventory.saveToFile(PRODUCTS_FILE); }
            else cout << "Error: " << s.inventory.error() << "\n";
        } else cout << "Invalid choice.\n";
        pause();
    }
}


void restockMenu(Supermarket& s) {
    while (!inputEnded) {
        cout << "\n--- Stock alerts and restocking ---\n"
             << "1. View low-stock products (below " << LOW_STOCK_THRESHOLD << ")\n"
             << "2. Create restock requests for all low-stock products\n3. Request restock for one product\n"
             << "4. View pending restock requests (" << s.restock.pendingCount() << ")\n"
             << "5. Receive the next delivery\n0. Back\n";
        int c = menuChoice();
        if (c == 0) return;
        if (c == 1) s.inventory.displayLowStock(LOW_STOCK_THRESHOLD);
        else if (c == 2) cout << s.restock.createRequestsForLowStock(s.inventory, LOW_STOCK_THRESHOLD, RESTOCK_TARGET) << " request(s) created.\n";
        else if (c == 3) {
            string barcode; int qty;
            if (!readLine("Barcode: ", barcode) || !readInt("Quantity to order: ", qty)) return;
            if (s.restock.requestRestock(s.inventory, barcode, qty)) cout << "Request added to the queue.\n";
            else cout << "Error: " << s.restock.error() << "\n";
        } else if (c == 4) s.restock.display();
        else if (c == 5) {
            RestockRequest r;
            if (s.restock.receiveNext(s.inventory, r))
                cout << "Received " << r.quantity << " x " << r.name << ". New stock: " << s.inventory.findByBarcode(r.barcode)->quantity << "\n";
            else cout << s.restock.error() << "\n";
        } else cout << "Invalid choice.\n";
    }
}


void billingSession(Supermarket& s, const User& user) {
    Bill* bill = new Bill(s.history.peekNextBillId(), user.username);
    cout << "\nNew bill #" << bill->getId() << " started.\n";
    while (true) {
        cout << "\n--- Bill #" << bill->getId() << " | items " << bill->totalUnits() << " | total "
             << fixed << setprecision(2) << bill->total() << " ---\n"
             << "1. Scan item\n2. Remove item\n3. Undo last scan\n4. Set discount %\n5. Set tax %\n"
             << "6. Show bill\n7. Confirm and print receipt\n0. Cancel bill\n";
        int c = menuChoice();
        if (inputEnded || c == 0) {
            bill->cancel(s.inventory);
            delete bill;
            cout << "Bill cancelled, stock restored.\n";
            return;
        }
        if (c == 1) {
            string barcode; int qty;
            if (!readLine("Barcode: ", barcode)) continue;
            if (!readInt("Quantity: ", qty)) continue;
            if (bill->addItem(s.inventory, barcode, qty))
                cout << "Added " << qty << " x " << s.inventory.findByBarcode(barcode)->name << "\n";
            else cout << "Error: " << bill->error() << "\n";
        } else if (c == 2) {
            string barcode;
            if (!readLine("Barcode to remove: ", barcode)) continue;
            if (bill->removeItem(s.inventory, barcode)) cout << "Item removed.\n";
            else cout << "Error: " << bill->error() << "\n";
        } else if (c == 3) {
            string name; int qty;
            if (bill->undoLastScan(s.inventory, name, qty)) cout << "Undid " << qty << " x " << name << "\n";
            else cout << bill->error() << "\n";
        } else if (c == 4 || c == 5) {
            double pct;
            if (!readDouble(c == 4 ? "Discount %: " : "Tax %: ", pct)) continue;
            bool ok = c == 4 ? bill->setDiscount(pct) : bill->setTax(pct);
            if (!ok) cout << "Error: " << bill->error() << "\n";
        } else if (c == 6) bill->printReceipt();
        else if (c == 7) {
            if (bill->isEmpty()) { cout << "The bill is empty.\n"; continue; }
            bill->printReceipt();
            s.history.addBill(bill);                        // history now owns the bill
            s.history.saveToFile(SALES_FILE);               // Req 9: save the sale right away
            s.inventory.saveToFile(PRODUCTS_FILE);
            cout << "Sale saved.\n";
            for (const BillItem* it = bill->firstItem(); it; it = it->next) {     // alert the cashier about items now running low
                Product* p = s.inventory.findByBarcode(it->barcode);
                if (p && p->quantity < LOW_STOCK_THRESHOLD)
                    cout << "Stock alert: only " << p->quantity << " x " << p->name << " left.\n";
            }
            return;
        } else cout << "Invalid choice.\n";
    }
}

void salesMenu(Supermarket& s) {
    while (!inputEnded) {
        cout << "\n--- Returns and sales history ---\n"
             << "1. Process a return\n2. View return history\n3. List all bills\n"
             << "4. Browse bills (previous / next)\n5. Show a bill by number\n0. Back\n";
        int c = menuChoice();
        if (c == 0) return;
        if (c == 1) {
            int billId, qty; string barcode; double refund;
            if (!readInt("Bill number: ", billId) || !readLine("Barcode of returned item: ", barcode) || !readInt("Quantity: ", qty)) return;
            if (s.history.processReturn(s.inventory, billId, barcode, qty, refund)) {
                cout << "Return recorded. Refund: " << fixed << setprecision(2) << refund << "\n";
                s.history.saveToFile(SALES_FILE);
            } else cout << "Error: " << s.history.error() << "\n";
        } else if (c == 2) s.history.printReturns();
        else if (c == 3) s.history.printSummaryList();
        else if (c == 4) {
            if (!s.history.current()) { cout << "No sales yet.\n"; continue; }
            s.history.moveToLatest();
            while (!inputEnded) {
                s.history.current()->printReceipt();
                string k;
                if (!readLine("[p] previous  [n] next  [q] quit: ", k) || k == "q" || k == "Q") break;
                if ((k == "p" || k == "P") && !s.history.movePrev()) cout << "This is the first bill.\n";
                if ((k == "n" || k == "N") && !s.history.moveNext()) cout << "This is the latest bill.\n";
            }
        } else if (c == 5) {
            int id;
            if (!readInt("Bill number: ", id)) return;
            Bill* b = s.history.findBill(id);
            if (b) b->printReceipt(); else cout << "No bill with this number.\n";
        } else cout << "Invalid choice.\n";
    }
}

// ------------------------------------------------------------------ checkout queue (Abdullah + Moghees)
void queueMenu(Supermarket& s) {
    while (!inputEnded) {
        cout << "\n--- Checkout queue (" << s.checkoutQueue.size() << " waiting) ---\n"
             << "1. Add customer to queue\n2. Serve next customer\n3. Show queue\n4. Show counters\n"
             << "5. Open a counter\n6. Close a counter\n0. Back\n";
        int c = menuChoice();
        if (c == 0) return;
        if (c == 1) {
            string name;
            if (!readLine("Customer name: ", name)) return;
            if (name.empty()) name = "Customer";
            Customer cu{s.nextTicket, name};
            if (s.checkoutQueue.enqueue(cu)) { cout << name << " joined the queue with ticket " << s.nextTicket << ".\n"; s.nextTicket++; }
            else cout << "The queue is full.\n";
        } else if (c == 2) {
            Customer cu;
            if (!s.checkoutQueue.peek(cu)) { cout << "Nobody is waiting.\n"; continue; }
            int counter = s.counters.nextCounter();
            if (counter == 0) { cout << "All counters are closed. Open one first.\n"; continue; }
            s.checkoutQueue.dequeue(cu);
            cout << "Ticket " << cu.number << " (" << cu.name << ") please go to counter " << counter << ".\n";
        } else if (c == 3) {
            if (s.checkoutQueue.isEmpty()) cout << "Nobody is waiting.\n";
            else {
                int pos = 1;
                s.checkoutQueue.forEach([&pos](const Customer& cu) { cout << pos++ << ". Ticket " << cu.number << " - " << cu.name << "\n"; });
            }
        } else if (c == 4) s.counters.display();
        else if (c == 5 || c == 6) {
            int n;
            if (!readInt("Counter number: ", n)) return;
            if (s.counters.setOpen(n, c == 5)) cout << "Counter " << n << (c == 5 ? " opened.\n" : " closed.\n");
            else cout << "No such counter.\n";
        } else cout << "Invalid choice.\n";
    }
}

// ------------------------------------------------------------------ reports (Abdullah's module)
void reportsMenu(Supermarket& s) {
    while (!inputEnded) {
        cout << "\n--- Reports ---\n"
             << "1. Sort products (name / price / quantity)\n2. Top-selling products\n3. Daily sales\n"
             << "4. Low-stock list\n5. Inventory summary\n6. Sales summary\n7. Compare sorting algorithms\n0. Back\n";
        int c = menuChoice();
        if (c == 0) return;
        if (c == 1) {
            int k, a, o;
            if (!readInt("Sort by: 1 name, 2 price, 3 quantity: ", k)) return;
            if (!readInt("Algorithm: 1 bubble, 2 insertion, 3 merge: ", a)) return;
            if (!readInt("Order: 1 ascending, 2 descending: ", o)) return;
            if (k < 1 || k > 3 || a < 1 || a > 3 || o < 1 || o > 2) { cout << "Invalid option.\n"; continue; }
            SortKey key = k == 1 ? BY_NAME : k == 2 ? BY_PRICE : BY_QUANTITY;
            Report::showSorted(s.inventory, key, (Report::Algorithm)a, o == 1);
        } else if (c == 2) {
            int n;
            if (!readInt("How many products to show: ", n)) return;
            Report::topSelling(s.history, n > 0 ? n : 5);
        } else if (c == 3) Report::dailySales(s.history);
        else if (c == 4) s.inventory.displayLowStock(LOW_STOCK_THRESHOLD);
        else if (c == 5) Report::inventorySummary(s.inventory, LOW_STOCK_THRESHOLD);
        else if (c == 6) Report::salesSummary(s.history);
        else if (c == 7) Report::compareSorts(s.inventory);
        else cout << "Invalid choice.\n";
    }
}


void mapMenu(Supermarket& s) {
    while (!inputEnded) {
        cout << "\n--- Store map ---\n1. Show store map\n2. Route from entrance to a product\n0. Back\n";
        int c = menuChoice();
        if (c == 0) return;
        if (c == 1) s.storeMap.display();
        else if (c == 2) {
            Product* p = askForProduct(s);
            if (!p) continue;
            int aisle = s.storeMap.findByCategory(p->category);
            if (aisle == -1) { cout << "No aisle is assigned to the category \"" << p->category << "\".\n"; continue; }
            cout << p->name << " is in " << s.storeMap.nameOf(aisle) << ".\n";
            s.storeMap.printRoute(0, aisle);
        } else cout << "Invalid choice.\n";
    }
}


void usersMenu(Supermarket& s, const string& currentUser) {
    while (!inputEnded) {
        cout << "\n--- Users ---\n1. View users\n2. Add user\n3. Delete user\n4. Change a password\n0. Back\n";
        int c = menuChoice();
        if (c == 0) return;
        if (c == 1) s.users.display();
        else if (c == 2) {
            string name, pass; int r;
            if (!readLine("Username: ", name) || !readLine("Password: ", pass) || !readInt("Role: 1 Admin, 2 Inventory Manager, 3 Cashier: ", r)) return;
            if (r < 1 || r > 3) { cout << "Invalid role.\n"; continue; }
            if (s.users.addUser(name, pass, (Role)(r - 1))) { cout << "User added.\n"; s.users.saveToFile(USERS_FILE); }
            else cout << "Error: " << s.users.error() << "\n";
        } else if (c == 3) {
            string name;
            if (!readLine("Username to delete: ", name)) return;
            if (s.users.deleteUser(name, currentUser)) { cout << "User deleted.\n"; s.users.saveToFile(USERS_FILE); }
            else cout << "Error: " << s.users.error() << "\n";
        } else if (c == 4) {
            string name, pass;
            if (!readLine("Username: ", name) || !readLine("New password: ", pass)) return;
            if (s.users.changePassword(name, pass)) { cout << "Password changed.\n"; s.users.saveToFile(USERS_FILE); }
            else cout << "Error: " << s.users.error() << "\n";
        } else cout << "Invalid choice.\n";
    }
}


void mainMenu(Supermarket& s, const User& user) {
   
    User me = user;
    if (me.canRestock()) showStockAlert(s);          
    while (!inputEnded) {
        cout << "\n===== MAIN MENU (" << me.username << ", " << roleName(me.role) << ") =====\n";
        int option = 1;
        int actions[10];               
        auto add = [&](int action, const char* text) { actions[option] = action; cout << option++ << ". " << text << "\n"; };
        add(1, me.canEditProducts() ? "Products (view, search, add, update, delete)" : "Products (view and search)");
        if (me.canBill()) add(2, "New bill");
        if (me.canBill()) add(3, "Returns and sales history");
        if (me.canRestock()) add(4, "Stock alerts and restocking");
        if (me.canManageQueue()) add(5, "Checkout queue and counters");
        if (me.canViewReports()) add(6, "Reports");
        add(7, "Store map");
        if (me.canManageUsers()) add(8, "Manage users");
        cout << "0. Log out\n";
        int c = menuChoice();
        if (c == 0) return;
        if (c < 1 || c >= option) { cout << "Invalid choice.\n"; continue; }
        switch (actions[c]) {
            case 1: productsMenu(s, me); break;
            case 2: billingSession(s, me); break;
            case 3: salesMenu(s); break;
            case 4: restockMenu(s); break;
            case 5: queueMenu(s); break;
            case 6: reportsMenu(s); break;
            case 7: mapMenu(s); break;
            case 8: usersMenu(s, me.username); break;
        }
    }
}

int main() {
    cout << "=============================================\n"
         << "   SUPERMARKET BILLING AND INVENTORY SYSTEM\n"
         << "=============================================\n";
    Supermarket* s = new Supermarket();     
    s->loadAll();
    while (!inputEnded) {
        cout << "\n--- Login (type exit as username to quit) ---\n";
        string name, pass;
        if (!readLine("Username: ", name) || name == "exit") break;
        if (!readLine("Password: ", pass)) break;
        const User* u = s->users.login(name, pass);
        if (!u) { cout << "Wrong username or password.\n"; continue; }
        cout << "Welcome, " << u->username << " (" << roleName(u->role) << ").\n";
        mainMenu(*s, *u);
    }
    s->saveAll();
    delete s;
    cout << "Goodbye.\n";
    return 0;
}
