#pragma once
#include "MyQueue.h"

class QueueIterator {
private:
    QueueNode* current;
public:
    QueueIterator(QueueNode* start);
    bool hasNext() const;  // برای status بدون dequeue
    FileMeta next();
};