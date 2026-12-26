#pragma once
#include "CommonTypes.h"
#include "DataStructures.h"
#include "BranchManager.h"
#include "StorageGraph.h"
#include "StorageQueue.h"
#include "Sorting.h"
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

inline void doLsFiles(bool sortBySize) {
    if (!fs::exists(".minigit")) { std::cout << "error: not a minigit repository\n"; return; }
    MetaArray arr;
    BranchManager bm;
    std::string branch = trimCR(bm.getCurrentBranch());
    if (branch.empty()) branch = "master";
    int tip = bm.getBranchTip(branch);
    bool fromTracked = false;
    if (tip != -1) {
        CommitMeta m;
        if (StorageGraph::readCommitMeta(tip, m)) { arr.copyFrom(m.files); fromTracked = arr.size > 0; }
    }
    if (!fromTracked) {
        arr.size = 0;
        MyQueue staging;
        if (!loadStagingQueue(staging)) return;
        QueueIterator it(staging.getFront());
        while (it.hasNext()) if (!arr.push(it.next())) { std::cout << "error: out of memory\n"; return; }
    }
    if (arr.size == 0) { std::cout << "No files tracked.\n"; return; }
    if (sortBySize) LinearSort::radixSortBySize(arr.data, arr.size);
    for (int i = 0; i < arr.size; i++)
        std::cout << arr.data[i].filename << " size=" << arr.data[i].size << " checksum=" << arr.data[i].checksum << "\n";
}