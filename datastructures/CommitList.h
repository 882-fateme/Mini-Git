// CommitNode.h + CommitList.h
#pragma once
#include "../CommonTypes.h"

struct CommitNode {
    int id = 0;
    std::string message;
    long timestamp = 0;
    FileMeta* files = nullptr; // با new ساخته می‌شود
    int fileCount = 0;
    int parentId = -1;
    CommitNode* parent = nullptr; // فقط در RAM، روی دیسک ذخیره نمی‌شود
};

class CommitList {
private:
    CommitNode* head = nullptr;
    CommitNode* tail = nullptr;
public:
    void addToTail(CommitNode* node);
    CommitNode* findById(int id); // با پیمایش parent به عقب
    void clear();
};