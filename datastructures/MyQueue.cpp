#include "MyQueue.h"

MyQueue::MyQueue() {
    front = nullptr;
    rear = nullptr;
    count = 0;
}

MyQueue::~MyQueue() {
    clear();
}

void MyQueue::enqueue(const FileMeta& f) {
    QueueNode* node = new QueueNode();
    node->data = f;
    node->next = nullptr;

    if (rear == nullptr) {
        front = rear = node;
    } else {
        rear->next = node;
        rear = node;
    }
    count++;
}

bool MyQueue::dequeue(FileMeta& out) {
    if (isEmpty()) return false;

    QueueNode* temp = front;
    out = temp->data;
    front = front->next;

    if (front == nullptr) {
        rear = nullptr;
    }

    delete temp;
    count--;
    return true;
}

bool MyQueue::isEmpty() const {
    return front == nullptr;
}

int MyQueue::getSize() const {
    return count;
}

void MyQueue::clear() {
    FileMeta temp;
    while (dequeue(temp)) {}
}

bool MyQueue::contains(const std::string& filename) const {
    QueueNode* curr = front;
    while (curr != nullptr) {
        if (curr->data.filename == filename) {
            return true;
        }
        curr = curr->next;
    }
    return false;
}

QueueNode* MyQueue::getFront() const {
    return front;
}