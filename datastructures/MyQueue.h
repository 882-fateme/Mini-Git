#pragma once
#include "../CommonTypes.h"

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
    MyQueue();
    ~MyQueue();

    MyQueue(const MyQueue&) = delete;
    MyQueue& operator=(const MyQueue&) = delete;

    void enqueue(const FileMeta& f);
    bool dequeue(FileMeta& out);
    bool isEmpty() const;
    int getSize() const;
    void clear();
    bool contains(const std::string& filename) const;
    QueueNode* getFront() const;
};