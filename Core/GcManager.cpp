#include "GcManager.h"
#include "../datastructures/MyStack.h"

#include <iostream>
#include <string>
#include <fstream>
#include <filesystem>

namespace fs = std::filesystem;

static std::string trimCR(std::string s) {
    if (!s.empty() && s.back() == '\r') {
        s.pop_back();
    }
    return s;
}

static int getParentOf(int id) {
    std::ifstream f(".minigit/commits/" +
                    std::to_string(id) + ".txt");
    if (!f) return -1;

    std::string line;
    while (std::getline(f, line)) {
        line = trimCR(line);
        if (line.rfind("PARENT=", 0) == 0) {
            std::string v = line.substr(7);
            if (v == "NONE") return -1;
            return std::stoi(v);
        }
    }
    return -1;
}

static int getTipFromBranchFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) return -1;

    std::string line;
    std::getline(f, line);
    line = trimCR(line);

    auto pos = line.find('=');
    if (pos == std::string::npos) return -1;

    std::string v = line.substr(pos + 1);
    if (v == "NONE") return -1;

    return std::stoi(v);
}

void doGc() {
    if (!fs::exists(".minigit")) {
        std::cout << "error: not a minigit repository\n";
        return;
    }

    bool visited[10000] = {false};

    MyStack<int> st;

    // نوک همه شاخه‌ها را داخل استک بگذار
    for (auto& e : fs::directory_iterator(".minigit/branches")) {
        if (!e.is_regular_file()) continue;

        int tip = getTipFromBranchFile(e.path().string());
        if (tip != -1) {
            st.push(tip);
        }
    }

    // پیمایش DFS با لینک parent به عقب
    while (!st.isEmpty()) {
        int cur;
        st.pop(cur);

        if (cur < 0 || cur >= 10000) continue;
        if (visited[cur]) continue;

        visited[cur] = true;

        int parent = getParentOf(cur);
        if (parent != -1) {
            st.push(parent);
        }
    }

    // اول اسم همه فایل کامیت‌ها را جمع کن، بعد پاک کن
    std::string names[500];
    int n = 0;

    for (auto& e : fs::directory_iterator(".minigit/commits")) {
        if (!e.is_regular_file()) continue;
        if (n >= 500) break;

        names[n++] = e.path().filename().string();
    }

    int deleted = 0;

    for (int i = 0; i < n; i++) {
        std::string fname = names[i];

        if (fname.size() > 4 &&
            fname.substr(fname.size() - 4) == ".txt") {

            int id = std::stoi(fname.substr(0, fname.size() - 4));

            if (id >= 0 && id < 10000 && !visited[id]) {
                fs::remove(".minigit/commits/" + fname);

                std::string bdir =
                    ".minigit/commits_files/" + std::to_string(id);

                if (fs::exists(bdir)) {
                    fs::remove_all(bdir);
                }

                deleted++;
            }
        }
    }

    std::cout << "GC removed " << deleted
              << " orphan commit(s)\n";
}