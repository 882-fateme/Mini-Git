#include "CommitManager.h"
#include "StorageQueue.h"
#include "FileUtils.h"
#include "UndoManager.h"
#include "../datastructures/BranchManager.h"
#include "../datastructures/MyQueue.h"
#include "../datastructures/QueueIterator.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <ctime>
#include <string>

namespace fs = std::filesystem;

static std::string trimCR(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back();
    return s;
}

static int readNextId() {
    std::ifstream f(".minigit/metadata.txt");
    std::string line;
    while (std::getline(f, line)) {
        line = trimCR(line);
        if (line.rfind("NEXT_COMMIT_ID=", 0) == 0) {
            try {
                return std::stoi(line.substr(15));
            } catch (...) {
                return 1;
            }
        }
    }
    return 1;
}

static void writeNextId(int id) {
    std::string lines[100];
    int n = 0;
    bool found = false;
    std::string line;

    std::ifstream f(".minigit/metadata.txt");
    while (std::getline(f, line) && n < 100) {
        line = trimCR(line);
        if (line.rfind("NEXT_COMMIT_ID=", 0) == 0) {
            line = "NEXT_COMMIT_ID=" + std::to_string(id);
            found = true;
        }
        lines[n++] = line;
    }
    f.close();

    if (!found && n < 100) {
        lines[n++] = "NEXT_COMMIT_ID=" + std::to_string(id);
    }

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

    // بدون std::vector؛ آرایهٔ ثابت + شمارنده
    FileMeta files[200];
    int cnt = 0;
    QueueIterator it(staging.getFront());
    while (it.hasNext() && cnt < 200) {
        files[cnt++] = it.next();
    }
    if (cnt == 0) {
        std::cout << "nothing to commit\n";
        return;
    }

    // متادیتا را تازه می‌کنیم؛ اگر فایل بعد از add عوض شده باشد، مقدار کهنه ذخیره نمی‌شود
    for (int i = 0; i < cnt; i++) {
        FileMeta fresh;
        if (fillFileMeta(files[i].filename, fresh)) files[i] = fresh;
    }

    BranchManager bm;
    std::string branch = trimCR(bm.getCurrentBranch());
    int branchTip = bm.getBranchTip(branch);
    int headCommit = bm.getHeadCommit();

    // والد کامیت جدید: اول HEAD جدا، وگرنه نوک شاخه
    int parent = (headCommit != -1) ? headCommit : branchTip;
    bool detached = (headCommit != -1 && headCommit != branchTip);

    int id = readNextId();
    long ts = (long)time(nullptr);

    fs::create_directories(".minigit/commits");
    std::ofstream c(".minigit/commits/" + std::to_string(id) + ".txt");
    c << "ID=" << id << "\n";
    c << "MESSAGE=" << message << "\n";
    c << "TIMESTAMP=" << ts << "\n";
    if (parent == -1) c << "PARENT=NONE\n";
    else c << "PARENT=" << parent << "\n";
    c << "FILES=" << cnt << "\n";
    for (int i = 0; i < cnt; i++) {
        std::string name = fs::path(files[i].filename).filename().string();
        c << name << "|" << files[i].size << "|" << files[i].checksum << "\n";
    }
    c.close();

    std::string backupDir = ".minigit/commits_files/" + std::to_string(id);
    fs::create_directories(backupDir);
    for (int i = 0; i < cnt; i++) {
        std::string name = fs::path(files[i].filename).filename().string();
        try {
            if (fs::exists(name)) {
                fs::copy_file(name, backupDir + "/" + name,
                              fs::copy_options::overwrite_existing);
            }
        } catch (...) {}
    }

    MyQueue emptyQueue;
    saveStagingQueue(emptyQueue);

    // HEAD همیشه جلو می‌رود؛ شاخه فقط وقتی detached نیستیم جلو می‌رود
    bm.setHeadCommit(id);
    if (!detached) bm.setBranchTip(branch, id);

    writeNextId(id + 1);
    recordUndo("COMMIT:" + std::to_string(id));
    std::cout << "Committed " << id << "\n";
}