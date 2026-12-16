// HashTable.h : barcode -> Product* map with separate chaining (Owner: Alina).
// Average cost of insert / find / remove is O(1); worst case O(n) when every key lands in one bucket.
// The table only stores pointers. Inventory owns the Product objects and deletes them.
#pragma once
#include "Product.h"

struct ProductNode {                    // one link in a bucket's chain
    string key;                         // barcode
    Product* data;
    ProductNode* next;
    ProductNode(const string& k, Product* p, ProductNode* n) : key(k), data(p), next(n) {}
};

class HashTable {
    ProductNode** buckets;
    int capacity;                       // number of buckets (a prime spreads keys better)
    int count;                          // number of stored products

    // Polynomial rolling hash (djb2): h = h * 33 + c, kept non-negative with unsigned math.
    int hash(const string& key) const {
        unsigned long h = 5381;
        for (char c : key) h = h * 33 + (unsigned char)c;
        return (int)(h % (unsigned long)capacity);
    }

    static bool isPrime(int n) {
        if (n < 2) return false;
        for (int i = 2; i * i <= n; i++) if (n % i == 0) return false;
        return true;
    }

    // Load factor above 0.75 makes chains long, so double the buckets and re-insert every node.
    void rehash() {
        int oldCap = capacity;
        ProductNode** old = buckets;
        capacity = oldCap * 2 + 1;
        while (!isPrime(capacity)) capacity++;
        buckets = new ProductNode*[capacity];
        for (int i = 0; i < capacity; i++) buckets[i] = nullptr;
        for (int i = 0; i < oldCap; i++) {
            ProductNode* cur = old[i];
            while (cur) {
                ProductNode* next = cur->next;
                int idx = hash(cur->key);
                cur->next = buckets[idx];       // move the node, no new allocation
                buckets[idx] = cur;
                cur = next;
            }
        }
        delete[] old;
    }

public:
    explicit HashTable(int initialCapacity = 31) : capacity(initialCapacity < 2 ? 31 : initialCapacity), count(0) {
        buckets = new ProductNode*[capacity];
        for (int i = 0; i < capacity; i++) buckets[i] = nullptr;
    }
    ~HashTable() { clear(); delete[] buckets; }
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Adds the product under its barcode. Returns false if the barcode is already present.
    bool insert(Product* p) {
        if (p == nullptr || find(p->barcode)) return false;
        if ((count + 1) * 4 > capacity * 3) rehash();
        int idx = hash(p->barcode);
        buckets[idx] = new ProductNode(p->barcode, p, buckets[idx]);   // insert at the head of the chain
        count++;
        return true;
    }

    Product* find(const string& barcode) const {
        ProductNode* cur = buckets[hash(barcode)];
        while (cur) {
            if (cur->key == barcode) return cur->data;
            cur = cur->next;
        }
        return nullptr;
    }

    // Unlinks the node only. The Product itself is not deleted here.
    bool remove(const string& barcode) {
        int idx = hash(barcode);
        ProductNode* cur = buckets[idx];
        ProductNode* prev = nullptr;
        while (cur) {
            if (cur->key == barcode) {
                if (prev) prev->next = cur->next;
                else buckets[idx] = cur->next;
                delete cur;
                count--;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    void clear() {                      // frees the chain nodes, not the products
        for (int i = 0; i < capacity; i++) {
            ProductNode* cur = buckets[i];
            while (cur) { ProductNode* next = cur->next; delete cur; cur = next; }
            buckets[i] = nullptr;
        }
        count = 0;
    }

    int size() const { return count; }
    int bucketCount() const { return capacity; }
    double loadFactor() const { return (double)count / capacity; }

    // Length of the longest chain: shows how many collisions happened (for the report and the viva).
    int longestChain() const {
        int best = 0;
        for (int i = 0; i < capacity; i++) {
            int len = 0;
            for (ProductNode* cur = buckets[i]; cur; cur = cur->next) len++;
            if (len > best) best = len;
        }
        return best;
    }
};
