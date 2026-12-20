#include "StashManager.h"
#include "UndoManager.h"
#include "StorageQueue.h"
#include "../datastructures/MyStack.h"
#include "../datastructures/MyQueue.h"
#include "../datastructures/QueueIterator.h"
#include <iostream>
#include <string>
#include <fstream>
#include <filesystem>
#include <ctime>

namespace fs = std::filesystem;

static std::string trimCR(std::string s) {
    if (!s.empty() && s.back() == '\r') s.pop_back();
    if (!s.empty() && s.back() == '\n') s.pop_back();
    return s;
}

static void readIds(std::string* arr, int& n) {
    n = 0;
    std::ifstream f(".minigit/stash/stack.txt");
    if (!f) return;
    std::string line;
    while (std::getline(f, line) && n < 200) {
        line = trimCR(line);
        if (!line.empty()) arr[n++] = line;
    }
}

static void writeIds(std::string* arr, int n) {
    fs::create_directories(".minigit/stash");
    std::ofstream f(".minigit/stash/stack.txt");
    for (int i = 0; i < n; i++) f << arr[i] << "\n";
}

void doStash() {
    if (!fs::exists(".minigit")) {
        std::cout << "error: not a minigit repository\n";
        return;
    }

    MyQueue staging;
    if (!loadStagingQueue(staging) || staging.isEmpty()) {
        std::cout << "nothing to stash\n";
        return;
    }

    FileMeta files[200];
    int fileCount = 0;
    QueueIterator it(staging.getFront());
    while (it.hasNext() && fileCount < 200) {
        files[fileCount++] = it.next();
    }
    if (fileCount == 0) {
        std::cout << "nothing to stash\n";
        return;
    }

    long ts = (long)time(nullptr);
    std::string sid = std::to_string(ts);
    int suffix = 0;
    while (fs::exists(".minigit/stash/" + sid)) {
        suffix++;
        sid = std::to_string(ts) + "_" + std::to_string(suffix);
    }

    fs::create_directories(".minigit/stash/" + sid);

    if (fs::exists(".minigit/staging/queue.txt")) {
        try {
            fs::copy_file(".minigit/staging/queue.txt",
                          ".minigit/stash/" + sid + "/queue.txt",
                          fs::copy_options::overwrite_existing);
        } catch (...) {}
    }

    for (int i = 0; i < fileCount; i++) {
        FileMeta& meta = files[i];
        std::string name = fs::path(meta.filename).filename().string();
        try {
            if (fs::exists(name))
                fs::copy_file(name, ".minigit/stash/" + sid + "/" + name,
                              fs::copy_options::overwrite_existing);
        } catch (...) {}
    }

    MyQueue emptyQueue;
    saveStagingQueue(emptyQueue);

    MyStack<std::string> st;
    std::string oldIds[200]; int oldN = 0;
    readIds(oldIds, oldN);
    for (int i = 0; i < oldN; i++) st.push(oldIds[i]);
    st.push(sid);

    std::string all[200]; int m = 0;
    while (!st.isEmpty()) {
        std::string v; st.pop(v);
        all[m++] = v;
    }
    for (int i = 0; i < m / 2; i++) {
        std::string t = all[i]; all[i] = all[m-1-i]; all[m-1-i] = t;
    }
    writeIds(all, m);
    recordUndo("STASH:" + sid);
    std::cout << "Stashed " << sid << "\n";
}

void doStashPop() {
    if (!fs::exists(".minigit")) {
        std::cout << "error: not a minigit repository\n";
        return;
    }

    std::string ids[200]; int n = 0;
    readIds(ids, n);
    if (n == 0) {
        std::cout << "no stash to pop\n";
        return;
    }

    MyStack<std::string> st;
    for (int i = 0; i < n; i++) st.push(ids[i]);
    std::string top; st.pop(top);

    std::string srcDir = ".minigit/stash/" + top;
    if (!fs::exists(srcDir)) {
        writeIds(ids, n - 1);
        std::cout << "no stash to pop\n";
        return;
    }

    fs::create_directories(".minigit/staging");

    if (fs::exists(srcDir + "/queue.txt")) {
        try {
            fs::copy_file(srcDir + "/queue.txt",
                          ".minigit/staging/queue.txt",
                          fs::copy_options::overwrite_existing);
        } catch (...) {}
    }
    for (auto& e : fs::directory_iterator(srcDir)) {
        if (e.is_regular_file()) {
            std::string fn = e.path().filename().string();
            if (fn == "queue.txt") continue;
            try {
                fs::copy_file(srcDir + "/" + fn, "./" + fn,
                              fs::copy_options::overwrite_existing);
            } catch (...) {}
        }
    }

    fs::remove_all(srcDir);
    writeIds(ids, n - 1);
    recordUndo("STASH_POP:" + top);
    std::cout << "Restored " << top << "\n";
}