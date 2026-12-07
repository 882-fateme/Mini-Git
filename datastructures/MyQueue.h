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
    void enqueue(const FileMeta& f);      // FIFO
    bool dequeue(FileMeta& out);
    bool isEmpty() const;
    int getSize() const;
    void clear();
    QueueNode* getFront() const; 
};