#pragma once
#include <string>
#include "../CommonTypes.h"

struct CommitNode {
    int id = 0;
    std::string message;
    long timestamp = 0;
    int parentId = -1; 
    CommitNode* next = nullptr; 
};