#include "CommitList.h"

CommitList::~CommitList() {
    clear();
}

void CommitList::addToTail(CommitNode* node) {
    if (node == nullptr) return;
    node->next = nullptr;
    if (head == nullptr) {
        head = tail = node;
    } else {
        tail->next = node;
        tail = node;
    }
}

CommitNode* CommitList::findById(int id) {
    CommitNode* cur = head;
    while (cur) {
        if (cur->id == id) return cur;
        cur = cur->next;
    }
    return nullptr;
}

void CommitList::collectToArray(CommitNode** arr, int& n, int capacity) {
    n = 0;
    CommitNode* cur = head;
    while (cur && n < capacity) {
        arr[n++] = cur;
        cur = cur->next;
    }
}

void CommitList::clear() {
    CommitNode* cur = head;
    while (cur) {
        CommitNode* nxt = cur->next;
        delete cur;
        cur = nxt;
    }
    head = tail = nullptr;
}