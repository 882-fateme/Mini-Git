#pragma once
#include "CommonTypes.h"
#include "DataStructures.h"
#include "BranchManager.h"
#include "StorageGraph.h"
#include "StorageQueue.h"
#include "CheckoutManager.h"
#include "StashManager.h"
#include "UndoHistory.h"
#include <filesystem>
#include <iostream>
#include <system_error>

namespace fs = std::filesystem;

inline void doUndo() {
    if (!fs::exists(".minigit")) { std::cout << "error: not a minigit repository\n"; return; }
    StringArray history;
    if (!readUndoHistory(history) || history.size == 0) { std::cout << "nothing to undo\n"; return; }
    std::string last = history.data[history.size - 1];
    StringArray remain;
    for (int i = 0; i < history.size - 1; i++) remain.push(history.data[i]);
    writeUndoHistory(remain);

    BranchManager bm;

    if (last.rfind("COMMIT:", 0) == 0) {
        int id = std::stoi(last.substr(7));
        CommitMeta meta; int parent = -1; StringArray filenames;
        MetaArray undoneFiles;
        if (StorageGraph::readCommitMeta(id, meta)) {
            parent = meta.parent;
            for (int i = 0; i < meta.files.size; i++) filenames.push(meta.files.data[i].filename);
            undoneFiles.copyFrom(meta.files);
        }
        if (parent != -1) restoreCommitById(parent, id);
        else { std::error_code ec; for (int i = 0; i < filenames.size; i++) fs::remove("./" + filenames.data[i], ec); }
        MetaArray parentFiles;
        if (parent != -1) { CommitMeta pm; if (StorageGraph::readCommitMeta(parent, pm)) parentFiles.copyFrom(pm.files); }
        MyQueue staging;
        if (loadStagingQueue(staging)) {
            for (int i = 0; i < undoneFiles.size; i++) {
                int pidx = parentFiles.find(undoneFiles.data[i].filename);
                bool differs = (parent == -1 || pidx < 0 || parentFiles.data[pidx].size != undoneFiles.data[i].size || parentFiles.data[pidx].checksum != undoneFiles.data[i].checksum);
                if (differs && !staging.contains(undoneFiles.data[i].filename)) staging.enqueue(undoneFiles.data[i]);
            }
            saveStagingQueue(staging);
        }
        StorageGraph::deleteCommit(id);
        StringArray branches; bm.getBranchNames(branches);
        for (int i = 0; i < branches.size; i++) if (bm.getBranchTip(branches.data[i]) == id) bm.setBranchTip(branches.data[i], parent);
        bm.setHeadCommit(parent);
        writeNextCommitId(id);
        std::cout << "Undid commit " << id << "\n"; return;
    }
    if (last.rfind("MERGE_FF:", 0) == 0) {
        int prev = std::stoi(last.substr(9));
        std::string branch = trimCR(bm.getCurrentBranch()); if (branch.empty()) branch = "master";
        int cur = bm.getBranchTip(branch);
        if (prev != -1) restoreCommitById(prev, cur);
        bm.setBranchTip(branch, prev);
        bm.setHeadCommit(prev);
        std::cout << "Undid fast-forward merge\n"; return;
    }
    if (last.rfind("ADD:", 0) == 0) {
        std::string fn = last.substr(4);
        MyQueue staging;
        if (loadStagingQueue(staging)) {
            MyQueue nq; QueueIterator it(staging.getFront());
            while (it.hasNext()) { FileMeta item = it.next(); if (item.filename != fn) nq.enqueue(item); }
            saveStagingQueue(nq);
        }
        std::cout << "Undid add " << fn << "\n"; return;
    }
    if (last.rfind("STASH_POP:", 0) == 0) { setUndoSuppressed(true); doStash(); setUndoSuppressed(false); std::cout << "Undid stash pop\n"; return; }
    if (last.rfind("STASH:", 0) == 0) { setUndoSuppressed(true); doStashPop(); setUndoSuppressed(false); std::cout << "Undid stash\n"; return; }
    if (last.rfind("CHECKOUT:", 0) == 0) {
        int prev = std::stoi(last.substr(9));
        std::string branch = trimCR(bm.getCurrentBranch()); if (branch.empty()) branch = "master";
        int cur = bm.getBranchTip(branch);
        if (prev != -1) restoreCommitById(prev, cur); else restoreCommitById(cur, cur);
        bm.setHeadCommit(prev != -1 ? prev : cur);
        std::cout << "Undid checkout\n"; return;
    }
    if (last.rfind("SWITCH_BRANCH:", 0) == 0) {
        std::string oldBranch = last.substr(17);
        std::string curBranch = trimCR(bm.getCurrentBranch()); if (curBranch.empty()) curBranch = "master";
        int curTip = bm.getBranchTip(curBranch);
        int oldTip = bm.getBranchTip(oldBranch);
        if (oldTip != -1) restoreCommitById(oldTip, curTip);
        bm.setCurrentBranch(oldBranch);
        bm.setHeadCommit(oldTip);
        std::cout << "Undid branch switch\n"; return;
    }
    std::cout << "Undid: " << last << "\n";
}