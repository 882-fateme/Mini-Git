#pragma once
#include "CommonTypes.h"
#include "DataStructures.h"
#include "StorageQueue.h"
#include "UndoHistory.h"
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <system_error>

namespace fs = std::filesystem;

inline bool stashCopyFileOverwrite(const std::string& src, const std::string& dst) {
    std::ifstream in(src, std::ios::binary);
    if (!in) return false;
    std::ofstream out(dst, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << in.rdbuf();
    return static_cast<bool>(out);
}

inline void stashReadIds(StringArray& arr) {
    arr.size = 0;
    std::ifstream f(".minigit/stash/stack.txt"); if (!f) return;
    std::string line;
    while (std::getline(f, line)) { line = trimCR(line); if (!line.empty()) arr.push(line); }
}
inline void stashWriteIds(const StringArray& arr) {
    fs::create_directories(".minigit/stash");
    std::ofstream f(".minigit/stash/stack.txt");
    for (int i = 0; i < arr.size; i++) f << arr.data[i] << "\n";
}

inline void doStash() {
    if (!fs::exists(".minigit")) { std::cout << "error: not a minigit repository\n"; return; }
    MyQueue staging;
    if (!loadStagingQueue(staging) || staging.isEmpty()) { std::cout << "nothing to stash\n"; return; }
    MetaArray files;
    QueueIterator it(staging.getFront());
    while (it.hasNext()) files.push(it.next());

    long ts = static_cast<long>(time(nullptr));
    std::string sid = std::to_string(ts); int suffix = 0;
    while (fs::exists(".minigit/stash/" + sid)) { suffix++; sid = std::to_string(ts) + "_" + std::to_string(suffix); }
    std::string dir = ".minigit/stash/" + sid;
    fs::create_directories(dir);
    std::error_code ec;
    if (fs::exists(".minigit/staging/queue.txt")) stashCopyFileOverwrite(".minigit/staging/queue.txt", dir + "/queue.txt");
    for (int i = 0; i < files.size; i++) {
        std::string name = files.data[i].filename;
        if (fs::exists(name) && !stashCopyFileOverwrite(name, dir + "/" + name)) {
            fs::remove_all(dir, ec); std::cout << "error: cannot stash file: " << name << "\n"; return;
        }
    }
    MyQueue emptyQueue; saveStagingQueue(emptyQueue);
    StringArray oldIds; stashReadIds(oldIds);
    MyStack stack;
    for (int i = 0; i < oldIds.size; i++) stack.push(oldIds.data[i]);
    stack.push(sid);
    StringArray all; std::string v;
    while (stack.pop(v)) all.push(v);
    for (int i = 0; i < all.size / 2; i++) { std::string t = all.data[i]; all.data[i] = all.data[all.size - 1 - i]; all.data[all.size - 1 - i] = t; }
    stashWriteIds(all);
    recordUndo("STASH:" + sid);
    std::cout << "Stashed " << sid << "\n";
}

inline void doStashPop() {
    if (!fs::exists(".minigit")) { std::cout << "error: not a minigit repository\n"; return; }
    StringArray ids; stashReadIds(ids);
    if (ids.size == 0) { std::cout << "no stash to pop\n"; return; }
    std::string top = ids.data[ids.size - 1];
    StringArray remain;
    for (int i = 0; i < ids.size - 1; i++) remain.push(ids.data[i]);
    std::string srcDir = ".minigit/stash/" + top;
    if (!fs::exists(srcDir)) { stashWriteIds(remain); std::cout << "no stash to pop\n"; return; }
    fs::create_directories(".minigit/staging");
    StringArray names;
    {
        for (auto& e : fs::directory_iterator(srcDir)) {
            if (!e.is_regular_file()) continue;
            names.push(e.path().filename().string());
        }
    }
    if (fs::exists(srcDir + "/queue.txt")) {
        if (!stashCopyFileOverwrite(srcDir + "/queue.txt", ".minigit/staging/queue.txt")) { std::cout << "error: cannot restore file: queue.txt\n"; return; }
    }
    for (int i = 0; i < names.size; i++) {
        std::string fn = names.data[i];
        if (fn == "queue.txt") continue;
        if (!stashCopyFileOverwrite(srcDir + "/" + fn, "./" + fn)) { std::cout << "error: cannot restore file: " << fn << "\n"; return; }
    }
    std::error_code ec;
    fs::remove_all(srcDir, ec);
    stashWriteIds(remain);
    recordUndo("STASH_POP:" + top);
    std::cout << "Restored " << top << "\n";
}