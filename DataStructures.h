#pragma once
#include "CommonTypes.h"
#include <string>
#include <new>

struct QueueNode {
    FileMeta data;
    QueueNode* next = nullptr;
};

class MyQueue {
private:
    QueueNode* front = nullptr;
    QueueNode* rear = nullptr;
    int count = 0;
public:
    MyQueue() = default;
    MyQueue(const MyQueue&) = delete;
    MyQueue& operator=(const MyQueue&) = delete;
    ~MyQueue() { clear(); }
    void enqueue(const FileMeta& f) {
        QueueNode* node = new QueueNode(); node->data = f; node->next = nullptr;
        if (rear == nullptr) front = rear = node; else { rear->next = node; rear = node; }
        count++;
    }
    bool dequeue(FileMeta& out) {
        if (isEmpty()) return false;
        QueueNode* t = front; out = t->data; front = front->next;
        if (front == nullptr) rear = nullptr;
        delete t; count--; return true;
    }
    bool isEmpty() const { return front == nullptr; }
    int getSize() const { return count; }
    void clear() { FileMeta t; while (dequeue(t)) {} }
    bool contains(const std::string& filename) const {
        QueueNode* c = front;
        while (c) { if (c->data.filename == filename) return true; c = c->next; }
        return false;
    }
    QueueNode* getFront() const { return front; }
};

class QueueIterator {
private:
    QueueNode* current;
public:
    explicit QueueIterator(QueueNode* start) : current(start) {}
    bool hasNext() const { return current != nullptr; }
    FileMeta next() { FileMeta v = current->data; current = current->next; return v; }
};

struct StackNode {
    std::string data;
    StackNode* next = nullptr;
};

class MyStack {
private:
    StackNode* topNode = nullptr;
public:
    MyStack() = default;
    MyStack(const MyStack&) = delete;
    MyStack& operator=(const MyStack&) = delete;
    ~MyStack() { clear(); }
    void push(const std::string& v) { StackNode* n = new StackNode(); n->data = v; n->next = topNode; topNode = n; }
    bool pop(std::string& out) {
        if (isEmpty()) return false;
        StackNode* t = topNode; out = t->data; topNode = topNode->next; delete t; return true;
    }
    bool isEmpty() const { return topNode == nullptr; }
    void clear() { std::string v; while (pop(v)) {} }
};

struct CommitNode {
    int id = -1;
    std::string message;
    long timestamp = 0;
    int parentId = -1;
    CommitNode* next = nullptr;
};

class CommitList {
private:
    CommitNode* head = nullptr;
    CommitNode* tail = nullptr;
public:
    CommitList() = default;
    CommitList(const CommitList&) = delete;
    CommitList& operator=(const CommitList&) = delete;
    ~CommitList() { clear(); }
    void addToTail(CommitNode* node) {
        if (!node) return;
        node->next = nullptr;
        if (!head) head = tail = node; else { tail->next = node; tail = node; }
    }
    CommitNode* findById(int id) {
        CommitNode* c = head;
        while (c) { if (c->id == id) return c; c = c->next; }
        return nullptr;
    }
    void collectToArray(CommitNode** arr, int& n, int capacity) {
        n = 0; CommitNode* c = head;
        while (c && n < capacity) { arr[n++] = c; c = c->next; }
    }
    void clear() {
        CommitNode* c = head;
        while (c) { CommitNode* n = c->next; delete c; c = n; }
        head = tail = nullptr;
    }
};

struct IntArray {
    int* data = nullptr;
    int size = 0;
    int capacity = 0;
    IntArray() = default;
    IntArray(const IntArray&) = delete;
    IntArray& operator=(const IntArray&) = delete;
    ~IntArray() { delete[] data; }
    bool push(int v) {
        if (size == capacity) {
            int nc = capacity == 0 ? 16 : capacity * 2;
            int* nd = new (std::nothrow) int[nc];
            if (!nd) return false;
            for (int i = 0; i < size; i++) nd[i] = data[i];
            delete[] data; data = nd; capacity = nc;
        }
        data[size++] = v; return true;
    }
    bool contains(int v) const { for (int i = 0; i < size; i++) if (data[i] == v) return true; return false; }
};