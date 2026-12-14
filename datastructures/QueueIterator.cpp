#include "QueueIterator.h"

QueueIterator::QueueIterator(QueueNode* start) {
    current = start;
}

bool QueueIterator::hasNext() const {
    return current != nullptr;
}

FileMeta QueueIterator::next() {
    FileMeta item = current->data;
    current = current->next;
    return item;
}