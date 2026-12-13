#include "CommitList.h"

void CommitList::addToTail(CommitNode* node) {
    node->next = nullptr;
    if (!head) {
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

void CommitList::collectToArray(CommitNode** arr, int& n) {
    n = 0;
    CommitNode* cur = head;
    while (cur) {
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