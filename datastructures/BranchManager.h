#pragma once
#include <string>

class BranchManager {
public:
    std::string getCurrentBranch();
    void setCurrentBranch(const std::string& name);
    int getBranchTip(const std::string& branch); // 1- یعنی NONE
    void setBranchTip(const std::string& branch, int id);
    bool branchExists(const std::string& branch);
    void createBranch(const std::string& name);
    void getBranchNames(std::string* out, int& n, int capacity); 

    int getHeadCommit();
    void setHeadCommit(int id);
};