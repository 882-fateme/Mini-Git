#pragma once
#include "CommonTypes.h"
#include "DataStructures.h"
#include "FileUtils.h"
#include "BranchManager.h"
#include "StorageQueue.h"
#include "StorageGraph.h"
#include "UndoHistory.h"
#include <ctime>
#include <filesystem>
#include <iostream>
#include <system_error>

namespace fs = std::filesystem;

inline bool commitLoadSnapshot(int commitId, MetaArray& arr) {
    arr.size = 0;
    if (commitId == -1) return true;
    CommitMeta m;
    if (!StorageGraph::readCommitMeta(commitId, m)) return false;
    arr.copyFrom(m.files); return true;
}

inline void doCommit(const std::string& message) {
    if (!fs::exists(".minigit")) { std::cout << "error: not a minigit repository\n"; return; }
    MyQueue staging;
    if (!loadStagingQueue(staging)) return;
    if (staging.isEmpty()) { std::cout << "nothing to commit\n"; return; }

    MetaArray staged; FileMeta item;
    while (staging.dequeue(item)) if (!staged.push(item)) { std::cout << "error: out of memory\n"; return; }

    for (int i = 0; i < staged.size; i++) {
        FileMeta fresh;
        if (!fillFileMeta(staged.data[i].filename, fresh)) { std::cout << "error: cannot read file: " << staged.data[i].filename << "\n"; return; }
        staged.data[i] = fresh;
    }

    BranchManager bm;
    std::string branch = trimCR(bm.getCurrentBranch());
    if (branch.empty()) branch = "master";
    int branchTip = bm.getBranchTip(branch);
    int headCommit = bm.getHeadCommit();
    bool detached = (headCommit != -1 && headCommit != branchTip);
    int parent = detached ? headCommit : branchTip;

    MetaArray snapshot;
    if (!commitLoadSnapshot(parent, snapshot)) { std::cout << "error: cannot load parent commit\n"; return; }
    for (int i = 0; i < staged.size; i++) {
        int idx = snapshot.find(staged.data[i].filename);
        if (idx >= 0) snapshot.data[idx] = staged.data[i];
        else if (!snapshot.push(staged.data[i])) { std::cout << "error: out of memory\n"; return; }
    }

    int id = readNextCommitId();
    std::string backupDir = ".minigit/commits_files/" + std::to_string(id);
    std::error_code ec; fs::create_directories(backupDir, ec);
    if (ec) { std::cout << "error: cannot create delta directory\n"; return; }

    for (int i = 0; i < snapshot.size; i++) {
        std::string name = snapshot.data[i].filename;
        StringArray lines;
        bool ok = (staged.find(name) >= 0) ? readFileLines(name, lines) : StorageGraph::loadFileLines(parent, name, lines);
        if (!ok || !StorageGraph::saveFileDelta(id, name, lines, parent)) {
            fs::remove_all(backupDir, ec);
            std::cout << "error: cannot save delta for file: " << name << "\ncommit aborted\n"; return;
        }
    }

    CommitMeta meta;
    meta.id = id; meta.message = message; meta.timestamp = static_cast<long>(time(nullptr));
    meta.parent = parent; meta.parent2 = -1; meta.files.copyFrom(snapshot);
    if (!StorageGraph::saveCommitMeta(meta)) { fs::remove_all(backupDir, ec); std::cout << "error: cannot write commit file\n"; return; }

    MyQueue emptyQueue;
    if (!saveStagingQueue(emptyQueue)) { StorageGraph::deleteCommit(id); std::cout << "error: cannot clear staging area\n"; return; }

    bm.setHeadCommit(id);
    if (!detached) bm.setBranchTip(branch, id);
    writeNextCommitId(id + 1);
    recordUndo("COMMIT:" + std::to_string(id));
    std::cout << "Committed " << id << "\n";
}