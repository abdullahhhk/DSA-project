// ArrayQueue.h : circular queue stored in an array (Owner: Abdullah).
// Used for customers waiting at checkout. enqueue / dequeue are O(1).
// front and rear wrap around with % capacity, so freed slots at the start are reused.
// Empty: count == 0.  Full: count == capacity.
#pragma once
#include <string>
using namespace std;

struct Customer {
    int number;                         // ticket number given when joining the queue
    string name;
};

template <class T>
class ArrayQueue {
    T* items;
    int capacity;
    int front;                          // index of the first element
    int rear;                           // index of the last element
    int count;

public:
    explicit ArrayQueue(int cap = 50) : capacity(cap > 0 ? cap : 50), front(0), rear(-1), count(0) { items = new T[capacity]; }
    ~ArrayQueue() { delete[] items; }
    ArrayQueue(const ArrayQueue&) = delete;
    ArrayQueue& operator=(const ArrayQueue&) = delete;

    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count == capacity; }
    int size() const { return count; }
    int getCapacity() const { return capacity; }

    bool enqueue(const T& value) {
        if (isFull()) return false;
        rear = (rear + 1) % capacity;
        items[rear] = value;
        count++;
        return true;
    }
    bool dequeue(T& out) {
        if (isEmpty()) return false;
        out = items[front];
        front = (front + 1) % capacity;
        count--;
        return true;
    }
    bool peek(T& out) const {
        if (isEmpty()) return false;
        out = items[front];
        return true;
    }
    // Visits items from front to rear.
    template <class F> void forEach(F visit) const {
        for (int i = 0; i < count; i++) visit(items[(front + i) % capacity]);
    }
};
