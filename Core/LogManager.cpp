#include "LogManager.h"
#include "../datastructures/CommitList.h"
#include "../sorting/FastSort.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>

namespace fs = std::filesystem;

static std::string trimCR(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back();
    return s;
}

void doLogDateOrder() {
    if (!fs::exists(".minigit")) {
        std::cout << "error: not a minigit repository\n";
        return;
    }

    if (!fs::exists(".minigit/commits")) {
        std::cout << "no commits\n";
        return;
    }

    CommitList list;

    for (auto& e : fs::directory_iterator(".minigit/commits")) {
        if (!e.is_regular_file()) continue;

        std::ifstream f(e.path());
        if (!f) continue;

        CommitNode* c = new CommitNode();
        bool hasId = false;
        std::string line;

        try {
            while (std::getline(f, line)) {
                line = trimCR(line);

                if (line.rfind("ID=", 0) == 0) {
                    c->id = std::stoi(line.substr(3));
                    hasId = true;
                } else if (line.rfind("MESSAGE=", 0) == 0) {
                    c->message = line.substr(8);
                } else if (line.rfind("TIMESTAMP=", 0) == 0) {
                    c->timestamp = std::stol(line.substr(10));
                } else if (line.rfind("PARENT=", 0) == 0) {
                    std::string v = line.substr(7);
                    c->parentId = (v == "NONE") ? -1 : std::stoi(v);
                }
            }
        } catch (...) {
            hasId = false;
        }

        if (hasId) list.addToTail(c);
        else delete c;
    }

    CommitNode* arr[500];
    int n = 0;
    list.collectToArray(arr, n, 500);

    if (n == 0) {
        std::cout << "no commits\n";
        list.clear();
        return;
    }

    // mergeSort پایدار است و با timestampهای برابر هم بدترین حالت O(n log n) دارد
    FastSort::mergeSort(arr, 0, n - 1);

    for (int i = n - 1; i >= 0; i--) {
        std::cout << "commit " << arr[i]->id
                  << " - " << arr[i]->timestamp
                  << " : " << arr[i]->message << std::endl;
    }

    list.clear();
}