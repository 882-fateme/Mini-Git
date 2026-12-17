#include "StashManager.h"
#include "../datastructures/MyStack.h"
#include <iostream>
#include <string>
#include <fstream>
#include <filesystem>
#include <ctime>
namespace fs = std::filesystem;

static std::string trimCR(std::string s) {
    if (!s.empty() && s.back() == '\r') s.pop_back();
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
    std::ofstream f(".minigit/stash/stack.txt");
    for (int i = 0; i < n; i++) f << arr[i] << "\n";
}

void doStash() {
    if (!fs::exists(".minigit")) {
        std::cout << "error: not a minigit repository\n";
        return;
    }
    std::string names[200]; int n = 0;
    for (auto& e : fs::directory_iterator(".minigit/staging")) {
        if (e.is_regular_file() && n < 200)
            names[n++] = e.path().filename().string();
    }
    if (n == 0) {
        std::cout << "nothing to stash\n";
        return;
    }
    long ts = (long)time(nullptr);
    std::string sid = std::to_string(ts);
    fs::create_directories(".minigit/stash/" + sid);
    for (int i = 0; i < n; i++) {
        try {
            fs::copy_file(".minigit/staging/" + names[i],
                          ".minigit/stash/" + sid + "/" + names[i],
                          fs::copy_options::overwrite_existing);
        } catch (...) {}
    }
    for (int i = 0; i < n; i++)
        fs::remove(".minigit/staging/" + names[i]);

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
    for (auto& e : fs::directory_iterator(srcDir)) {
        if (e.is_regular_file()) {
            std::string fn = e.path().filename().string();
            try {
                fs::copy_file(srcDir + "/" + fn,
                              ".minigit/staging/" + fn,
                              fs::copy_options::overwrite_existing);
            } catch (...) {}
        }
    }
    fs::remove_all(srcDir);
    writeIds(ids, n - 1);
    std::cout << "Restored " << top << "\n";
}