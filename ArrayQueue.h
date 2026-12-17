#pragma once
#include <string>
using namespace std;

struct Customer {
    int number;                         
    string name;
};

template <class T>
class ArrayQueue {
    T* items;
    int capacity;
    int front;                          
    int rear;                           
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

    template <class F> void forEach(F visit) const {
        for (int i = 0; i < count; i++) visit(items[(front + i) % capacity]);
    }
};
