#pragma once
#include "CommonTypes.h"
#include "DataStructures.h"
#include "BranchManager.h"
#include "StorageQueue.h"
#include "StorageGraph.h"
#include "FileUtils.h"
#include "UndoHistory.h"
#include <filesystem>
#include <iostream>
#include <system_error>

namespace fs = std::filesystem;

inline bool findCommitByDFS(int target, BranchManager& bm) {
    StringArray names; bm.getBranchNames(names);
    IntArray stack, visited;
    for (int i = 0; i < names.size; i++) { int tip = bm.getBranchTip(names.data[i]); if (tip != -1) stack.push(tip); }
    while (stack.size > 0) {
        int cur = stack.data[--stack.size];
        if (visited.contains(cur)) continue;
        visited.push(cur);
        if (cur == target) return true;
        CommitMeta m; if (!StorageGraph::readCommitMeta(cur, m)) continue;
        if (m.parent != -1) stack.push(m.parent);
        if (m.parent2 != -1) stack.push(m.parent2);
    }
    return false;
}

inline bool restoreCommitById(int id, int cleanupCommitId) {
    CommitMeta target;
    if (!StorageGraph::readCommitMeta(id, target)) { std::cout << "error: cannot read commit " << id << "\n"; return false; }
    for (int i = 0; i < target.files.size; i++) {
        StringArray lines;
        if (!StorageGraph::loadFileLines(id, target.files.data[i].filename, lines)) {
            std::cout << "error: cannot restore file: " << target.files.data[i].filename << "\ncheckout aborted\n"; return false;
        }
    }
    MetaArray cleanupFiles;
    if (cleanupCommitId != -1) {
        CommitMeta cm;
        if (!StorageGraph::readCommitMeta(cleanupCommitId, cm)) { std::cout << "error: cannot read cleanup commit\n"; return false; }
        cleanupFiles.copyFrom(cm.files);
    }
    std::error_code ec;
    for (int i = 0; i < cleanupFiles.size; i++) {
        std::string name = cleanupFiles.data[i].filename;
        if (target.files.find(name) < 0) {
            fs::remove("./" + name, ec);
            if (ec) { std::cout << "error: cannot remove file: " << name << "\n"; return false; }
            ec.clear();
        }
    }
    for (int i = 0; i < target.files.size; i++) {
        StringArray lines;
        if (!StorageGraph::loadFileLines(id, target.files.data[i].filename, lines) || !writeFileLines("./" + target.files.data[i].filename, lines)) {
            std::cout << "error: cannot restore file: " << target.files.data[i].filename << "\n"; return false;
        }
    }
    MyQueue emptyQueue; saveStagingQueue(emptyQueue);
    return true;
}

inline void doCheckout(int id) {
    if (!fs::exists(".minigit")) { std::cout << "error: not a minigit repository\n"; return; }
    BranchManager bm;
    if (!findCommitByDFS(id, bm)) { std::cout << "error: commit " << id << " not found\n"; return; }
    std::string branch = trimCR(bm.getCurrentBranch());
    if (branch.empty()) branch = "master";
    int cleanup = bm.getBranchTip(branch);
    int prevHead = bm.getHeadCommit();
    if (!restoreCommitById(id, cleanup)) return;
    bm.setHeadCommit(id);
    int recordPrev = (prevHead != -1 ? prevHead : cleanup);
    recordUndo("CHECKOUT:" + std::to_string(recordPrev));
    std::cout << "Checked out " << id << "\n";
}

inline bool doSwitchBranch(const std::string& name) {
    BranchManager bm;
    if (!bm.branchExists(name)) { std::cout << "error: branch not found: " << name << "\n"; return false; }
    std::string oldBranch = trimCR(bm.getCurrentBranch());
    if (oldBranch.empty()) oldBranch = "master";
    int oldTip = bm.getBranchTip(oldBranch);
    int newTip = bm.getBranchTip(name);
    int prevHead = bm.getHeadCommit();
    bool sameBranch = (name == oldBranch);
    if (sameBranch && prevHead == newTip) { std::cout << "Already on branch '" << name << "'\n"; return true; }
    bm.setCurrentBranch(name);
    if (newTip != -1 && !restoreCommitById(newTip, oldTip)) { bm.setCurrentBranch(oldBranch); bm.setHeadCommit(prevHead); return false; }
    bm.setHeadCommit(newTip);
    if (sameBranch) {
        int recordPrev = (prevHead != -1 ? prevHead : oldTip);
        recordUndo("CHECKOUT:" + std::to_string(recordPrev));
    } else {
        recordUndo("SWITCH_BRANCH:" + oldBranch);
    }
    std::cout << "Switched to branch '" << name << "'\n";
    return true;
}