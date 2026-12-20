#include "CommitManager.h"
#include "StorageQueue.h"
#include "../datastructures/BranchManager.h"
#include "../datastructures/MyQueue.h"
#include "../datastructures/QueueIterator.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <ctime>
#include <vector>

namespace fs = std::filesystem;

static std::string trimCR(std::string s) {
    if (!s.empty() && s.back() == '\r') s.pop_back();
    if (!s.empty() && s.back() == '\n') s.pop_back();
    return s;
}

static int readNextId() {
    std::ifstream f(".minigit/metadata.txt");
    std::string line;
    while (std::getline(f, line)) {
        line = trimCR(line);
        if (line.rfind("NEXT_COMMIT_ID=", 0) == 0)
            return std::stoi(line.substr(15));
    }
    return 1;
}

static void writeNextId(int id) {
    std::ifstream f(".minigit/metadata.txt");
    std::string lines[10]; int n = 0; std::string line;
    while (std::getline(f, line) && n < 10) {
        line = trimCR(line);
        if (line.rfind("NEXT_COMMIT_ID=", 0) == 0)
            line = "NEXT_COMMIT_ID=" + std::to_string(id);
        lines[n++] = line;
    }
    f.close();
    std::ofstream o(".minigit/metadata.txt");
    for (int i = 0; i < n; i++) o << lines[i] << "\n";
}

void doCommit(const std::string& message) {
    if (!fs::exists(".minigit")) {
        std::cout << "error: not a minigit repository\n";
        return;
    }

    MyQueue staging;
    if (!loadStagingQueue(staging) || staging.isEmpty()) {
        std::cout << "nothing to commit\n";
        return;
    }

    std::vector<FileMeta> files;
    QueueIterator it(staging.getFront());
    while (it.hasNext()) {
        files.push_back(it.next());
    }
    if (files.empty()) {
        std::cout << "nothing to commit\n";
        return;
    }

    BranchManager bm;
    std::string branch = trimCR(bm.getCurrentBranch());
    int parent = bm.getBranchTip(branch);
    int id = readNextId();
    long ts = (long)time(nullptr);

    std::ofstream c(".minigit/commits/" + std::to_string(id) + ".txt");
    c << "ID=" << id << "\n";
    c << "MESSAGE=" << message << "\n";
    c << "TIMESTAMP=" << ts << "\n";
    if (parent == -1) c << "PARENT=NONE\n";
    else c << "PARENT=" << parent << "\n";
    c << "FILES=" << files.size() << "\n";
    for (auto& meta : files) {
        std::string name = fs::path(meta.filename).filename().string();
        c << name << "|" << meta.size << "|" << meta.checksum << "\n";
    }
    c.close();

    std::string backupDir = ".minigit/commits_files/" + std::to_string(id);
    fs::create_directories(backupDir);
    for (auto& meta : files) {
        std::string name = fs::path(meta.filename).filename().string();
        try {
            if (fs::exists(name))
                fs::copy_file(name, backupDir + "/" + name,
                              fs::copy_options::overwrite_existing);
        } catch (...) {}
    }

    MyQueue emptyQueue;
    saveStagingQueue(emptyQueue);

    bm.setBranchTip(branch, id);
    writeNextId(id + 1);

    fs::create_directories(".minigit/undo");
    std::ofstream uh(".minigit/undo/history.txt", std::ios::app);
    uh << "COMMIT:" << id << "\n";
    uh.close();

    std::cout << "Committed " << id << "\n";
}