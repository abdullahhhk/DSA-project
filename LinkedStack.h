#pragma once

template <class T>
class LinkedStack {
    struct Node {
        T data;
        Node* next;
        Node(const T& d, Node* n) : data(d), next(n) {}
    };
    Node* topNode;
    int count;

public:
    LinkedStack() : topNode(nullptr), count(0) {}
    ~LinkedStack() { clear(); }
    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;

    bool isEmpty() const { return topNode == nullptr; }
    int size() const { return count; }

    void push(const T& value) { topNode = new Node(value, topNode); count++; }
    bool pop(T& out) {
        if (isEmpty()) return false;
        Node* old = topNode;
        out = old->data;
        topNode = old->next;
        delete old;
        count--;
        return true;
    }
    bool peek(T& out) const {
        if (isEmpty()) return false;
        out = topNode->data;
        return true;
    }
    void clear() { while (topNode) { Node* n = topNode->next; delete topNode; topNode = n; } count = 0; }
    template <class F> void forEach(F visit) const {
        for (Node* n = topNode; n; n = n->next) visit(n->data);
    }
    template <class F> void forEachOldestFirst(F visit) const { visitReverse(topNode, visit); }

private:
    template <class F> static void visitReverse(Node* n, F& visit) {   
        if (!n) return;
        visitReverse(n->next, visit);
        visit(n->data);
    }
};
