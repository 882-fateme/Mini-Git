#pragma once
#include "CommitNode.h"

class CommitList {
private:
    CommitNode* head = nullptr;
    CommitNode* tail = nullptr;
public:
    ~CommitList();
    void addToTail(CommitNode* node);
    CommitNode* findById(int id);
    void collectToArray(CommitNode** arr, int& n, int capacity);
    void clear();
};