#include "UndoManager.h"
#include "../datastructures/BranchManager.h"
#include "../datastructures/MyStack.h"
#include "StorageQueue.h"
#include "StashManager.h"
#include "CheckoutManager.h"
#include "../datastructures/MyQueue.h"
#include "../datastructures/QueueIterator.h"
#include <iostream>
#include <string>
#include <fstream>
#include <filesystem>

namespace fs = std::filesystem;

static bool suppressRecord = false;

static std::string trimCR(std::string s) {
    if (!s.empty() && s.back() == '\r') {
        s.pop_back();
    }
    return s;
}

static void readHistory(std::string* arr, int& n) {
    n = 0;
    std::ifstream f(".minigit/undo/history.txt");
    if (!f) return;

    std::string line;
    while (std::getline(f, line) && n < 500) {
        line = trimCR(line);
        if (!line.empty()) {
            arr[n++] = line;
        }
    }
}

static void writeHistory(std::string* arr, int n) {
    fs::create_directories(".minigit/undo");

    std::ofstream f(".minigit/undo/history.txt");
    for (int i = 0; i < n; i++) {
        f << arr[i] << "\n";
    }
}

void recordUndo(const std::string& entry) {
    if (suppressRecord) return;

    fs::create_directories(".minigit/undo");

    std::ofstream f(".minigit/undo/history.txt", std::ios::app);
    f << entry << "\n";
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

void doUndo() {
    if (!fs::exists(".minigit")) {
        std::cout << "error: not a minigit repository\n";
        return;
    }

    std::string arr[500];
    int n = 0;
    readHistory(arr, n);

    if (n == 0) {
        std::cout << "nothing to undo\n";
        return;
    }

    MyStack<std::string> st;

    for (int i = 0; i < n; i++) {
        st.push(arr[i]);
    }

    std::string last;
    st.pop(last);

    std::string remainRev[500];
    int m = 0;

    while (!st.isEmpty()) {
        std::string v;
        st.pop(v);
        remainRev[m++] = v;
    }

    for (int i = 0; i < m / 2; i++) {
        std::string t = remainRev[i];
        remainRev[i] = remainRev[m - 1 - i];
        remainRev[m - 1 - i] = t;
    }

    writeHistory(remainRev, m);

    if (last.rfind("COMMIT:", 0) == 0) {
        int id = std::stoi(last.substr(7));
        int parent = getParentOf(id);

        std::string cpath =
            ".minigit/commits/" + std::to_string(id) + ".txt";

        if (fs::exists(cpath)) {
            std::ifstream cf(cpath);
            std::string line;
            bool inFiles = false;
            MyQueue restored;
            while (std::getline(cf, line)) {
                line = trimCR(line);
                if (line.rfind("FILES=", 0) == 0) { inFiles = true; continue; }
                if (!inFiles) continue;
                auto p1 = line.find('|');
                auto p2 = (p1 == std::string::npos) ? p1 : line.find('|', p1 + 1);
                if (p1 == std::string::npos || p2 == std::string::npos) continue;
                try {
                    FileMeta mf;
                    mf.filename = line.substr(0, p1);
                    mf.size = std::stoi(line.substr(p1 + 1, p2 - p1 - 1));
                    mf.checksum = std::stoi(line.substr(p2 + 1));
                    restored.enqueue(mf);
                } catch (...) { continue; }
            }
            cf.close();
            saveStagingQueue(restored);
    
        std::error_code ec;
        fs::remove(cpath, ec);
        if(ec){
            std::cout<<"error removing commit file\n";
            return;
        }
    }
    

        std::string bdir =
            ".minigit/commits_files/" + std::to_string(id);

        if (fs::exists(bdir)) {
            fs::remove_all(bdir);
        }
        BranchManager bm;
        std::string br = trimCR(bm.getCurrentBranch());
        if (bm.getBranchTip(br) == id) bm.setBranchTip(br, parent);
        if (bm.getHeadCommit() == id) bm.setHeadCommit(parent);

        {
            std::ifstream mf(".minigit/metadata.txt");
            std::string lines[100]; int nn = 0; std::string line;
            while (std::getline(mf, line) && nn < 100) {
                line = trimCR(line);
                if (line.rfind("NEXT_COMMIT_ID=", 0) == 0)
                    line = "NEXT_COMMIT_ID=" + std::to_string(id);
                lines[nn++] = line;
            }
            mf.close();
            std::ofstream mo(".minigit/metadata.txt");
            for (int i = 0; i < nn; i++) mo << lines[i] << "\n";
        }

        std::cout << "Undid commit " << id << "\n";
    }
    else if (last.rfind("ADD:", 0) == 0) {
        std::string fn = last.substr(4);

        MyQueue staging;
        if (loadStagingQueue(staging)) {
            MyQueue newQueue;
            QueueIterator it(staging.getFront());
            while (it.hasNext()) {
                FileMeta item = it.next();
                if (item.filename != fn) newQueue.enqueue(item);
            }
            saveStagingQueue(newQueue);
        }

        std::cout << "Undid add " << fn << "\n";
    }
    else if (last.rfind("STASH_POP:", 0) == 0) {
        suppressRecord = true;
        doStash();
        suppressRecord = false;
    }
    else if (last.rfind("STASH:", 0) == 0) {
        suppressRecord = true;
        doStashPop();
        suppressRecord = false;
    }
    else if (last.rfind("CHECKOUT:", 0) == 0) {
        int prev = std::stoi(last.substr(9));
        suppressRecord = true;
        if (prev == -1) {
            BranchManager bm;
            bm.setHeadCommit(-1);
        } else {
            doCheckout(prev);
        }
        suppressRecord = false;
        std::cout << "Undid checkout\n";
    }
    else {
        std::cout << "Undid: " << last << "\n";
    }
}