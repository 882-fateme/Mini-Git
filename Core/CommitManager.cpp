#include "CommitManager.h"
#include "../datastructures/BranchManager.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <ctime>
namespace fs = std::filesystem;

static std::string trimCR(std::string s) {
    if (!s.empty() && s.back() == '\r') s.pop_back();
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

static int calcChecksum(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    int sum = 0, ch;
    while ((ch = f.get()) != EOF) sum = (sum + ch) % 100000;
    return sum;
}

void doCommit(const std::string& message) {
    if (!fs::exists(".minigit")) {
        std::cout << "error: not a minigit repository\n";
        return;
    }
    BranchManager bm;
    std::string branch = trimCR(bm.getCurrentBranch());
    int parent = bm.getBranchTip(branch);

    std::string names[200]; int n = 0;
    for (auto& e : fs::directory_iterator(".minigit/staging")) {
        if (e.is_regular_file() && n < 200)
            names[n++] = e.path().filename().string();
    }
    if (n == 0) {
        std::cout << "nothing to commit\n";
        return;
    }

    int id = readNextId();
    long ts = (long)time(nullptr);

    std::ofstream c(".minigit/commits/" + std::to_string(id) + ".txt");
    c << "ID=" << id << "\n";
    c << "MESSAGE=" << message << "\n";
    c << "TIMESTAMP=" << ts << "\n";
    if (parent == -1) c << "PARENT=NONE\n";
    else c << "PARENT=" << parent << "\n";
    c << "FILES=" << n << "\n";
    for (int i = 0; i < n; i++) {
        std::string p = ".minigit/staging/" + names[i];
        int sz = (int)fs::file_size(p);
        int cs = calcChecksum(p);
        c << names[i] << "|" << sz << "|" << cs << "\n";
    }
    c.close();

    std::string backupDir = ".minigit/commits_files/" + std::to_string(id);
    fs::create_directories(backupDir);
    for (int i = 0; i < n; i++) {
        try {
            fs::copy_file(".minigit/staging/" + names[i],
                          backupDir + "/" + names[i],
                          fs::copy_options::overwrite_existing);
        } catch (...) {}
    }

    for (int i = 0; i < n; i++)
        fs::remove(".minigit/staging/" + names[i]);

    bm.setBranchTip(branch, id);
    writeNextId(id + 1);

    fs::create_directories(".minigit/undo");
std::ofstream uh(".minigit/undo/history.txt", std::ios::app);
uh << "COMMIT:" << id << "\n";
uh.close();
    std::cout << "Committed " << id << "\n";
}