// BranchManager.h - هر شاخه فقط یک اشاره‌گر است
#pragma once
#include "CommitList.h"

struct BranchNode {
    std::string name;       // مثل master
    CommitNode* tip = nullptr;
    BranchNode* next = nullptr;
};

class BranchManager {
private:
    BranchNode* head = nullptr;
    std::string currentBranch = "master";
public:
    void createBranch(const std::string& name, CommitNode* tip);
    CommitNode* getTip(const std::string& name);
    void setTip(const std::string& name, CommitNode* node);
    void getBranchNames(std::string* out, int& n); // خروجی برای سورت نفر ۱
};