#pragma once
#include "CommonTypes.h"
#include "DataStructures.h"
#include "BranchManager.h"
#include "StorageGraph.h"
#include "Sorting.h"
#include <filesystem>
#include <iostream>
#include <new>

namespace fs = std::filesystem;

inline void doLogDateOrder() {
    if (!fs::exists(".minigit")) { std::cout << "error: not a minigit repository\n"; return; }
    BranchManager bm;
    std::string branch = trimCR(bm.getCurrentBranch());
    if (branch.empty()) branch = "master";
    int tip = bm.getBranchTip(branch);
    if (tip == -1) { std::cout << "no commits\n"; return; }

    IntArray stack, visited;
    stack.push(tip);
    while (stack.size > 0) {
        int cur = stack.data[--stack.size];
        if (visited.contains(cur)) continue;
        visited.push(cur);
        CommitMeta m; if (!StorageGraph::readCommitMeta(cur, m)) continue;
        if (m.parent != -1) stack.push(m.parent);
        if (m.parent2 != -1) stack.push(m.parent2);
    }
    if (visited.size == 0) { std::cout << "no commits\n"; return; }

    CommitList list;
    for (int i = 0; i < visited.size; i++) {
        CommitMeta m;
        if (!StorageGraph::readCommitMeta(visited.data[i], m)) continue;
        CommitNode* node = new CommitNode();
        node->id = m.id; node->message = m.message; node->timestamp = m.timestamp; node->parentId = m.parent; node->next = nullptr;
        list.addToTail(node);
    }

    CommitNode** arr = new (std::nothrow) CommitNode*[visited.size];
    if (!arr) { list.clear(); std::cout << "error: out of memory\n"; return; }
    int n = 0;
    list.collectToArray(arr, n, visited.size);
    if (n > 0) FastSort::mergeSort(arr, 0, n - 1);
    for (int i = n - 1; i >= 0; i--)
        std::cout << "commit " << arr[i]->id << " - " << arr[i]->timestamp << " : " << arr[i]->message << std::endl;
    delete[] arr;
    list.clear();
}