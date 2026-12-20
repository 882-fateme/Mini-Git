#include "LsFilesManager.h"
#include "StorageQueue.h"
#include "../datastructures/MyQueue.h"
#include "../datastructures/QueueIterator.h"
#include "../datastructures/BranchManager.h"
#include "../sorting/LinearSort.h"

#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>

namespace fs = std::filesystem;

static std::string trimCR(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back();
    return s;
}

static bool loadTrackedFiles(FileMeta* arr, int& n) {
    n = 0;

    BranchManager bm;
    int tip = bm.getHeadCommit();

    if (tip == -1) {
        std::string br = bm.getCurrentBranch();
        if (br.empty()) return false;
        tip = bm.getBranchTip(br);
    }

    if (tip == -1) return false;

    std::ifstream f(".minigit/commits/" + std::to_string(tip) + ".txt");
    if (!f) return false;

    std::string line;
    bool inFiles = false;

    while (std::getline(f, line) && n < 200) {
        line = trimCR(line);

        if (line.rfind("FILES=", 0) == 0) {
            inFiles = true;
            continue;
        }
        if (!inFiles) continue;

        auto p1 = line.find('|');
        auto p2 = (p1 == std::string::npos) ? p1 : line.find('|', p1 + 1);
        if (p1 == std::string::npos || p2 == std::string::npos) continue;

        try {
            arr[n].filename = line.substr(0, p1);
            arr[n].size = std::stoi(line.substr(p1 + 1, p2 - p1 - 1));
            arr[n].checksum = std::stoi(line.substr(p2 + 1));
            n++;
        } catch (...) {
            continue;
        }
    }

    return n > 0;
}

void doLsFiles(bool sortBySize) {
    if (!fs::exists(".minigit")) {
        std::cout << "error: not a minigit repository\n";
        return;
    }

    FileMeta arr[200];
    int n = 0;

    bool fromTracked = loadTrackedFiles(arr, n);

    if (!fromTracked) {
        MyQueue staging;
        if (!loadStagingQueue(staging)) return;

        if (staging.isEmpty()) {
            std::cout << "No files staged.\n";
            return;
        }

        QueueIterator it(staging.getFront());
        while (it.hasNext() && n < 200) {
            arr[n++] = it.next();
        }
    }

    if (n == 0) {
        std::cout << "No files tracked.\n";
        return;
    }

    if (sortBySize) {
        LinearSort::radixSortBySize(arr, n);
    }

    for (int i = 0; i < n; i++) {
        std::cout << arr[i].filename
                  << "  size=" << arr[i].size
                  << "  checksum=" << arr[i].checksum
                  << "\n";
    }
}