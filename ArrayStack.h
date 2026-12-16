#pragma once

template <class T>
class ArrayStack {
private:
    T* items;
    int capacity;
    int top; 

public:
    explicit ArrayStack(int cap = 100) : capacity(cap > 0 ? cap : 100), top(-1) { items = new T[capacity]; }

    ~ArrayStack() { delete[] items; }

    ArrayStack(const ArrayStack&) = delete;
    ArrayStack& operator=(const ArrayStack&) = delete;

    bool isEmpty() const { return top == -1; }
    bool isFull() const { return capacity > 0 && top == capacity - 1; }
    int size() const { return top + 1; }

    void push(const T& value) {
        if (capacity <= 0) return;

        if (isFull()) {
            for (int i = 1; i < capacity; i++) items[i - 1] = items[i];
            top--;
        }

        items[++top] = value;
    }

    bool pop(T& out) {
        if (isEmpty()) return false;
        out = items[top];
        top--;
        return true;
    }
    bool peek(T& out) const {
        if (isEmpty()) return false;
        out = items[top];
        --top;
        return true;
    }
    void clear() { top = -1; }
};
