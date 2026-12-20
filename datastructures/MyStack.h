#pragma once

template<typename T>
struct StackNode {
    T data;
    StackNode* next = nullptr;
};

template<typename T>
class MyStack {
private:
    StackNode<T>* top = nullptr;
    int count = 0;
public:
    MyStack() {}
    ~MyStack() { clear(); }

    MyStack(const MyStack&) = delete;
    MyStack& operator=(const MyStack&) = delete;

    void push(const T& v) {
        StackNode<T>* n = new StackNode<T>();
        n->data = v;
        n->next = top;
        top = n;
        count++;
    }

    bool pop(T& out) {
        if (top == nullptr) return false;
        StackNode<T>* n = top;
        out = n->data;
        top = top->next;
        delete n;
        count--;
        return true;
    }

    bool isEmpty() const {
        return top == nullptr;
    }

    int getSize() const {
        return count;
    }

    void clear() {
        T tmp;
        while (pop(tmp)) {}
    }
};