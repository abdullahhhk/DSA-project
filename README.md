# DSA-project
# Supermarket Billing and Inventory System

CS-222 Data Structures and Algorithms semester project.
A console application in C++ for a supermarket: product management, billing,
stock alerts, sales history and reports, with three user roles.

**Team:** Alina Mohyuddin, Manaal Zeb, Abdullah Karim, Moghees Altaf

## Build and run

    g++ -std=c++17 -o supermarket main.cpp
    ./supermarket          (on Windows: supermarket.exe)

All modules are header files, so `main.cpp` is the only file to compile.
Run the program from the repo folder so it can find the `data/` folder.

On the first run, three accounts are created:

| Username | Password | Role |
|---|---|---|
| admin | admin123 | Admin |
| manager | manager123 | Inventory Manager |
| cashier | cashier123 | Cashier |

## What each role can do

- **Cashier:** search products, create bills (with discount, tax and undo), process returns, manage the checkout queue.
- **Inventory Manager:** add, update and delete products, see low-stock alerts, create and receive restock requests.
- **Admin:** everything above, plus manage user accounts and view sales history and reports.

## Data structures and algorithms used

| Concept | Where | Used for |
|---|---|---|
| Hash map (chaining) | HashTable.h | Find a product by barcode in O(1) average |
| Binary search tree | BST.h | Products sorted by name, name and prefix search |
| Singly linked list | Bill.h | Items on a bill |
| Doubly linked list | History.h | Sales history, browse forward and back |
| Circular linked list | CounterRing.h | Checkout counters in rotation |
| Array stack / linked stack | ArrayStack.h, LinkedStack.h | Undo last scan / returns history |
| Circular array queue / linked queue | ArrayQueue.h, LinkedQueue.h | Checkout line / restock requests |
| Graph + BFS | Graph.h | Store map, shortest route to an aisle |
| Bubble, insertion, merge sort | Sorter.h | Sorting products in reports |
| Binary search | Sorter.h | Find product by ID |
| Recursion | BST.h, Sorter.h, Bill.h | Tree operations, merge sort, bill total |
| File handling | `data/*.txt` | Saving and loading all data |

## Modules and owners

| Owner | Files |
|---|---|
| Alina | Product.h, HashTable.h, BST.h, Inventory.h |
| Manaal | Bill.h, ArrayStack.h, LinkedStack.h, History.h |
| Abdullah | ArrayQueue.h, LinkedQueue.h, Restock.h, Sorter.h, Report.h |
| Moghees | User.h, CounterRing.h, Graph.h, main.cpp |

## Data files (`data/`)

One record per line, fields separated by commas.

- `products.txt`: `id,barcode,name,price,quantity,category`
- `users.txt`: `username,passwordHash,role`
- `sales.txt`: `B,...` bill header, `I,...` bill item, `R,...` returned item
- `restock.txt`: `requestId,barcode,name,quantity,date`

## Tests

Each module has its own test program, for example:

    g++ -std=c++17 -o test_inventory test_inventory.cpp && ./test_inventory
