// BST.h : products ordered by name (case-insensitive). Recursion is used everywhere.
// Average cost of insert / search / delete is O(log n); worst case O(n) for a skewed tree.
#pragma once
#include "Product.h"
#include <fstream>
#include <algorithm>

struct BSTNode {
    string key;                         // lower-case product name (unique)
    Product* data;
    BSTNode* left;
    BSTNode* right;
    BSTNode(const string& k, Product* p) : key(k), data(p), left(nullptr), right(nullptr) {}
};

class BST {
    BSTNode* root;

    // ---- recursive helpers ----
    BSTNode* insert(BSTNode* node, const string& key, Product* p, bool& ok) {
        if (node == nullptr) return new BSTNode(key, p);            // base case: empty spot
        if (key < node->key) node->left = insert(node->left, key, p, ok);
        else if (key > node->key) node->right = insert(node->right, key, p, ok);
        else ok = false;                                            // duplicate name
        return node;
    }
    Product* search(BSTNode* node, const string& key) const {
        if (node == nullptr) return nullptr;
        if (key == node->key) return node->data;
        return key < node->key ? search(node->left, key) : search(node->right, key);
    }
    BSTNode* minNode(BSTNode* n) const { while (n->left) n = n->left; return n; }

    BSTNode* remove(BSTNode* node, const string& key, bool& removed) {
        if (node == nullptr) return nullptr;
        if (key < node->key) node->left = remove(node->left, key, removed);
        else if (key > node->key) node->right = remove(node->right, key, removed);
        else {                                                      // found the node
            removed = true;
            if (node->left == nullptr) { BSTNode* c = node->right; delete node; return c; }   // case 1 and 2
            if (node->right == nullptr) { BSTNode* c = node->left; delete node; return c; }  // case 2
            BSTNode* next = minNode(node->right);                   // case 3: in-order successor
            string nextKey = next->key;
            node->key = nextKey;
            node->data = next->data;
            bool dummy = false;
            node->right = remove(node->right, nextKey, dummy);      // delete the original successor
        }
        return node;
    }
    void printInOrder(BSTNode* n) const {                           // left, node, right = sorted by name
        if (!n) return;
        printInOrder(n->left);
        n->data->print();
        printInOrder(n->right);
    }
    int prefixSearch(BSTNode* n, const string& pre) const {         // prints names starting with pre
        if (!n) return 0;
        string kp = n->key.substr(0, pre.size());
        int found = 0;
        if (kp >= pre) found += prefixSearch(n->left, pre);         // left side may still match
        if (kp == pre) { n->data->print(); found++; }
        if (kp <= pre) found += prefixSearch(n->right, pre);        // right side may still match
        return found;
    }
    void collectLow(BSTNode* n, int threshold, Product** out, int& count, int maxCount) const {
        if (!n || count >= maxCount) return;
        collectLow(n->left, threshold, out, count, maxCount);
        if (n->data->quantity < threshold && count < maxCount) out[count++] = n->data;
        collectLow(n->right, threshold, out, count, maxCount);
    }
    void savePreOrder(BSTNode* n, ofstream& out) const {            // node first, so reloading rebuilds the same shape
        if (!n) return;
        const Product* p = n->data;
        out << p->id << ',' << p->barcode << ',' << p->name << ',' << p->price << ','
            << p->quantity << ',' << p->category << '\n';
        savePreOrder(n->left, out);
        savePreOrder(n->right, out);
    }
    int height(BSTNode* n) const { return n ? 1 + max(height(n->left), height(n->right)) : 0; }
    int countNodes(BSTNode* n) const { return n ? 1 + countNodes(n->left) + countNodes(n->right) : 0; }
    void destroy(BSTNode* n, bool deleteProducts) {                 // post-order: children first
        if (!n) return;
        destroy(n->left, deleteProducts);
        destroy(n->right, deleteProducts);
        if (deleteProducts) delete n->data;
        delete n;
    }

public:
    BST() : root(nullptr) {}
    ~BST() { clear(false); }
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    bool insert(const string& name, Product* p) { bool ok = true; root = insert(root, toLower(name), p, ok); return ok; }
    Product* search(const string& name) const { return search(root, toLower(name)); }
    bool remove(const string& name) { bool removed = false; root = remove(root, toLower(name), removed); return removed; }
    void printInOrder() const { printInOrder(root); }
    int prefixSearch(const string& prefix) const { return prefixSearch(root, toLower(prefix)); }
    int collectLowStock(int threshold, Product** out, int maxCount) const {
        int count = 0; collectLow(root, threshold, out, count, maxCount); return count;
    }
    void savePreOrder(ofstream& out) const { savePreOrder(root, out); }
    int height() const { return height(root); }
    int size() const { return countNodes(root); }
    void clear(bool deleteProducts) { destroy(root, deleteProducts); root = nullptr; }
};
