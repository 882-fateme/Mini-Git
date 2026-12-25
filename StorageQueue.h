#pragma once
#include "CommonTypes.h"
#include "DataStructures.h"
#include "FileUtils.h"
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

inline bool saveStagingQueue(const MyQueue& queue) {
    if (!minigitExists()) { std::cout << "Error: repository not initialized.\n"; return false; }
    fs::path path = fs::path(".minigit") / "staging" / "queue.txt";
    fs::create_directories(path.parent_path());
    std::ofstream out(path);
    if (!out) { std::cout << "Error: cannot write staging queue.\n"; return false; }
    QueueIterator it(queue.getFront());
    while (it.hasNext()) { FileMeta item = it.next(); out << item.filename << "\n" << item.size << "\n" << item.checksum << "\n"; }
    return true;
}

inline bool loadStagingQueue(MyQueue& queue) {
    queue.clear();
    fs::path path = fs::path(".minigit") / "staging" / "queue.txt";
    if (!fs::exists(path)) return true;
    std::ifstream in(path);
    if (!in) { std::cout << "Error: cannot read staging queue.\n"; return false; }
    std::string name, sizeLine, sumLine;
    while (std::getline(in, name)) {
        if (!std::getline(in, sizeLine)) break;
        if (!std::getline(in, sumLine)) break;
        name = trimCR(name);
        if (name.empty()) continue;
        try {
            FileMeta m; m.filename = name;
            m.size = std::stoi(trimCR(sizeLine));
            m.checksum = std::stoi(trimCR(sumLine));
            queue.enqueue(m);
        } catch (...) { continue; }
    }
    return true;
}