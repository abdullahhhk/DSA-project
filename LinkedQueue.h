// LinkedQueue.h : queue built from linked nodes (Owner: Abdullah).
// Used for restock requests: first request in is the first one received (FIFO).
// It never becomes full, which suits a list whose length is not known. enqueue / dequeue are O(1).
#pragma once

template <class T>
class LinkedQueue {
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& d) : data(d), next(nullptr) {}
    };
    Node* front;
    Node* rear;
    int count;

public:
    LinkedQueue() : front(nullptr), rear(nullptr), count(0) {}
    ~LinkedQueue() { clear(); }
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    bool isEmpty() const { return front == nullptr; }
    int size() const { return count; }

    void enqueue(const T& value) {      // add at the rear
        Node* n = new Node(value);
        if (rear) rear->next = n; else front = n;
        rear = n;
        count++;
    }
    bool dequeue(T& out) {              // remove from the front
        if (isEmpty()) return false;
        Node* old = front;
        out = old->data;
        front = old->next;
        if (!front) rear = nullptr;
        delete old;
        count--;
        return true;
    }
    bool peek(T& out) const {
        if (isEmpty()) return false;
        out = front->data;
        return true;
    }
    void clear() { while (front) { Node* n = front->next; delete front; front = n; } rear = nullptr; count = 0; }

    template <class F> void forEach(F visit) const { for (Node* n = front; n; n = n->next) visit(n->data); }
    template <class P> bool any(P test) const { for (Node* n = front; n; n = n->next) if (test(n->data)) return true; return false; }
};
