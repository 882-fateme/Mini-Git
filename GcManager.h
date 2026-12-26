#pragma once
#include "CommonTypes.h"
#include "DataStructures.h"
#include "BranchManager.h"
#include "StorageGraph.h"
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

inline void doGc() {
    if (!fs::exists(".minigit")) { std::cout << "error: not a minigit repository\n"; return; }
    BranchManager bm;
    StringArray names; bm.getBranchNames(names);
    IntArray stack, reachable;
    for (int i = 0; i < names.size; i++) { int tip = bm.getBranchTip(names.data[i]); if (tip != -1) stack.push(tip); }
    int headCommit = bm.getHeadCommit();
    if (headCommit != -1) stack.push(headCommit);
    while (stack.size > 0) {
        int cur = stack.data[--stack.size];
        if (reachable.contains(cur)) continue;
        reachable.push(cur);
        CommitMeta m; if (!StorageGraph::readCommitMeta(cur, m)) continue;
        if (m.parent != -1) stack.push(m.parent);
        if (m.parent2 != -1) stack.push(m.parent2);
    }
    int removed = 0;
    if (fs::exists(".minigit/commits")) {
        for (auto& e : fs::directory_iterator(".minigit/commits")) {
            if (!e.is_regular_file()) continue;
            int id = -1;
            try { id = std::stoi(e.path().stem().string()); } catch (...) { continue; }
            if (!reachable.contains(id) && StorageGraph::deleteCommit(id)) removed++;
        }
    }
    std::cout << "GC complete. Removed " << removed << " unreachable commit(s).\n";
}