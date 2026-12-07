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
public:
    MyStack();
    ~MyStack();
    void push(const T& v);   // LIFO
    bool pop(T& out);
    bool isEmpty() const;
    void clear();
};