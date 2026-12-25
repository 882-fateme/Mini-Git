#pragma once
#include "CommonTypes.h"
#include "DataStructures.h"
#include "BranchManager.h"
#include "StorageGraph.h"
#include "FileUtils.h"
#include "StorageQueue.h"
#include "UndoHistory.h"
#include "CheckoutManager.h"
#include <ctime>
#include <filesystem>
#include <iostream>
#include <system_error>

namespace fs = std::filesystem;

inline bool mergeIsAncestor(int ancestor, int descendant) {
    IntArray stack, visited;
    if (descendant != -1) stack.push(descendant);
    while (stack.size > 0) {
        int cur = stack.data[--stack.size];
        if (visited.contains(cur)) continue;
        visited.push(cur);
        if (cur == ancestor) return true;
        CommitMeta m; if (!StorageGraph::readCommitMeta(cur, m)) continue;
        if (m.parent != -1) stack.push(m.parent);
        if (m.parent2 != -1) stack.push(m.parent2);
    }
    return false;
}

inline void mergeCollectAncestors(int start, IntArray& visited) {
    IntArray stack;
    if (start != -1) stack.push(start);
    while (stack.size > 0) {
        int cur = stack.data[--stack.size];
        if (visited.contains(cur)) continue;
        visited.push(cur);
        CommitMeta m; if (!StorageGraph::readCommitMeta(cur, m)) continue;
        if (m.parent != -1) stack.push(m.parent);
        if (m.parent2 != -1) stack.push(m.parent2);
    }
}

inline int mergeFindBase(int curTip, int otherTip) {
    IntArray otherSet; mergeCollectAncestors(otherTip, otherSet);
    IntArray stack, visited; stack.push(curTip);
    while (stack.size > 0) {
        int cur = stack.data[--stack.size];
        if (visited.contains(cur)) continue;
        visited.push(cur);
        if (otherSet.contains(cur)) return cur;
        CommitMeta m; if (!StorageGraph::readCommitMeta(cur, m)) continue;
        if (m.parent != -1) stack.push(m.parent);
        if (m.parent2 != -1) stack.push(m.parent2);
    }
    return -1;
}

inline bool mergeGetLines(int commitId, const std::string& name, StringArray& out) {
    out.size = 0;
    if (commitId == -1) return true;
    return StorageGraph::loadFileLines(commitId, name, out);
}

inline void doMerge(const std::string& otherBranchName) {
    if (!fs::exists(".minigit")) { std::cout << "error: not a minigit repository\n"; return; }
    BranchManager bm;
    std::string curBranch = trimCR(bm.getCurrentBranch());
    std::string otherBranch = trimCR(otherBranchName);
    if (curBranch.empty()) curBranch = "master";
    if (curBranch == otherBranch) { std::cout << "error: cannot merge a branch into itself\n"; return; }
    if (!bm.branchExists(otherBranch)) { std::cout << "error: branch not found: " << otherBranch << "\n"; return; }
    int curTip = bm.getBranchTip(curBranch);
    int otherTip = bm.getBranchTip(otherBranch);
    if (curTip == -1 || otherTip == -1) { std::cout << "error: no commits to merge\n"; return; }
    if (mergeIsAncestor(otherTip, curTip)) { std::cout << "Already up to date.\n"; return; }
    if (mergeIsAncestor(curTip, otherTip)) {
        if (!restoreCommitById(otherTip, curTip)) return;
        bm.setBranchTip(curBranch, otherTip);
        bm.setHeadCommit(otherTip);
        recordUndo("MERGE_FF:" + std::to_string(curTip));
        std::cout << "Fast-forward merge: " << curBranch << " -> " << otherTip << "\n";
        return;
    }

    int base = mergeFindBase(curTip, otherTip);
    CommitMeta curMeta, otherMeta, baseMeta;
    if (!StorageGraph::readCommitMeta(curTip, curMeta) || !StorageGraph::readCommitMeta(otherTip, otherMeta)) { std::cout << "error: cannot read branch tips\n"; return; }
    bool hasBase = (base != -1 && StorageGraph::readCommitMeta(base, baseMeta));

    StringArray names;
    for (int i = 0; i < curMeta.files.size; i++) if (names.find(curMeta.files.data[i].filename) < 0) names.push(curMeta.files.data[i].filename);
    for (int i = 0; i < otherMeta.files.size; i++) if (names.find(otherMeta.files.data[i].filename) < 0) names.push(otherMeta.files.data[i].filename);

    MetaArray mergedFiles; bool conflict = false;
    for (int i = 0; i < names.size; i++) {
        std::string name = names.data[i];
        bool inCur = curMeta.files.find(name) >= 0;
        bool inOther = otherMeta.files.find(name) >= 0;
        bool inBase = hasBase && (baseMeta.files.find(name) >= 0);
        StringArray curLines, otherLines, baseLines;
        if (inCur) mergeGetLines(curTip, name, curLines);
        if (inOther) mergeGetLines(otherTip, name, otherLines);
        if (inBase) mergeGetLines(base, name, baseLines);
        StringArray chosen; bool include = true;
        if (inCur && inOther) {
            if (stringArraysEqual(curLines, otherLines)) chosen.copyFrom(curLines);
            else if (inBase && stringArraysEqual(curLines, baseLines)) chosen.copyFrom(otherLines);
            else if (inBase && stringArraysEqual(otherLines, baseLines)) chosen.copyFrom(curLines);
            else { chosen.copyFrom(curLines); conflict = true; std::cout << "Warning: conflict in file " << name << "; current branch version kept\n"; }
        } else if (inCur) {
            if (inBase && stringArraysEqual(curLines, baseLines)) include = false; else chosen.copyFrom(curLines);
        } else if (inOther) {
            if (inBase && stringArraysEqual(otherLines, baseLines)) include = false; else chosen.copyFrom(otherLines);
        }
        if (!include) { std::error_code ec; fs::remove("./" + name, ec); continue; }
        if (!writeFileLines("./" + name, chosen)) { std::cout << "error: cannot write merged file: " << name << "\n"; return; }
        FileMeta fm;
        if (!fillFileMeta(name, fm)) { std::cout << "error: cannot read merged file: " << name << "\n"; return; }
        mergedFiles.push(fm);
    }

    int id = readNextCommitId();
    std::string backupDir = ".minigit/commits_files/" + std::to_string(id);
    std::error_code ec; fs::create_directories(backupDir, ec);
    if (ec) { std::cout << "error: cannot create delta directory\n"; return; }
    for (int i = 0; i < mergedFiles.size; i++) {
        StringArray lines; std::string name = mergedFiles.data[i].filename;
        if (!readFileLines(name, lines) || !StorageGraph::saveFileDelta(id, name, lines, curTip)) {
            fs::remove_all(backupDir, ec); std::cout << "error: cannot save delta for file: " << name << "\n"; return;
        }
    }
    CommitMeta meta;
    meta.id = id; meta.message = "Merge branch '" + otherBranch + "' into '" + curBranch + "'";
    meta.timestamp = static_cast<long>(time(nullptr)); meta.parent = curTip; meta.parent2 = otherTip; meta.files.copyFrom(mergedFiles);
    if (!StorageGraph::saveCommitMeta(meta)) { fs::remove_all(backupDir, ec); std::cout << "error: cannot write merge commit\n"; return; }
    MyQueue emptyQueue;
    if (!saveStagingQueue(emptyQueue)) { StorageGraph::deleteCommit(id); std::cout << "error: cannot clear staging area\n"; return; }
    bm.setBranchTip(curBranch, id);
    bm.setHeadCommit(id);
    writeNextCommitId(id + 1);
    recordUndo("COMMIT:" + std::to_string(id));
    std::cout << "Merge commit created: " << id << "\n";
    if (conflict) std::cout << "Merge completed with conflicts.\n";
}