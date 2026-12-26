#include <iostream>
#include <string>
#include "CommonTypes.h"
#include "DataStructures.h"
#include "FileUtils.h"
#include "BranchManager.h"
#include "Sorting.h"
#include "StorageQueue.h"
#include "StorageGraph.h"
#include "UndoHistory.h"
#include "InitManager.h"
#include "CommitManager.h"
#include "CheckoutManager.h"
#include "LogManager.h"
#include "LsFilesManager.h"
#include "StashManager.h"
#include "UndoManager.h"
#include "GcManager.h"
#include "MergeManager.h"

int main(int argc, char* argv[]) {
    if (argc < 2) { std::cout << "Usage: minigit <command>\n"; return 1; }
    std::string cmd = argv[1];
    if (cmd == "init") { initRepository(); return 0; }
    if (!minigitExists()) { std::cerr << "error: not a minigit repository\n"; return 1; }

    if (cmd == "add") {
        if (argc < 3) { std::cout << "Error: missing filename. Usage: minigit add [filename]\n"; return 1; }
        std::string filename = argv[2];
        if (!isValidAddFilename(filename)) { std::cout << "Error: invalid filename.\n"; return 1; }
        if (isIgnoredFile(filename)) { std::cout << "Ignored file: " << filename << "\n"; return 0; }
        if (!isRegularWorkingFile(filename)) { std::cout << "Error: file not found in working directory: " << filename << "\n"; return 1; }
        MyQueue staging;
        if (!loadStagingQueue(staging)) return 1;
        if (staging.contains(filename)) { std::cout << "Warning: " << filename << " is already in staging area.\n"; return 0; }
        FileMeta meta;
        if (!fillFileMeta(filename, meta)) { std::cout << "Error: cannot read file metadata.\n"; return 1; }
        staging.enqueue(meta);
        if (!saveStagingQueue(staging)) return 1;
        recordUndo("ADD:" + filename);
        std::cout << "Added " << filename << " to staging area.\n";
        return 0;
    }

    if (cmd == "status") {
        MyQueue staging;
        if (!loadStagingQueue(staging)) return 1;
        if (staging.isEmpty()) { std::cout << "Staging area is empty.\n"; return 0; }
        std::cout << "Staged files:\n";
        QueueIterator it(staging.getFront());
        while (it.hasNext()) { FileMeta item = it.next(); std::cout << item.filename << " size=" << item.size << " checksum=" << item.checksum << "\n"; }
        return 0;
    }

    if (cmd == "commit") {
        if (argc < 4 || std::string(argv[2]) != "-m") { std::cout << "Usage: minigit commit -m \"message\"\n"; return 1; }
        std::string message = argv[3];
        for (int i = 4; i < argc; i++) message += " " + std::string(argv[i]);
        doCommit(message);
        return 0;
    }

    if (cmd == "log") {
        if (argc == 2 || (argc == 3 && std::string(argv[2]) == "--date-order")) { doLogDateOrder(); return 0; }
        std::cout << "Usage: minigit log [--date-order]\n"; return 1;
    }

    if (cmd == "checkout") {
        if (argc < 3) { std::cout << "Usage: minigit checkout [commit-id|branch-name]\n"; return 1; }
        std::string arg = argv[2];
        BranchManager bm;
        if (bm.branchExists(arg)) { doSwitchBranch(arg); return 0; }
        bool numeric = !arg.empty();
        for (size_t i = 0; i < arg.size(); i++) if (arg[i] < '0' || arg[i] > '9') numeric = false;
        if (!numeric) { std::cout << "Error: invalid commit id or branch name.\n"; return 1; }
        try { doCheckout(std::stoi(arg)); } catch (...) { std::cout << "Error: invalid commit id.\n"; return 1; }
        return 0;
    }

    if (cmd == "merge") {
        if (argc < 3) { std::cout << "Usage: minigit merge [branch-name]\n"; return 1; }
        doMerge(argv[2]); return 0;
    }

    if (cmd == "stash") {
        if (argc == 2) { doStash(); return 0; }
        if (argc == 3 && std::string(argv[2]) == "pop") { doStashPop(); return 0; }
        std::cout << "Usage: minigit stash [pop]\n"; return 1;
    }
    if (cmd == "undo") { doUndo(); return 0; }
    if (cmd == "gc") { doGc(); return 0; }

    if (cmd == "branch") {
        BranchManager bm;
        if (argc == 2) {
            StringArray names;
            bm.getBranchNames(names);
            BasicSort::insertionSort(names.data, names.size);
            std::string cur = bm.getCurrentBranch();
            for (int i = 0; i < names.size; i++) std::cout << (names.data[i] == cur ? "* " : "  ") << names.data[i] << "\n";
            return 0;
        }
        if (argc == 3) { bm.createBranch(argv[2]); return 0; }
        if (argc == 4 && std::string(argv[2]) == "-c") { bm.createBranch(argv[3]); return 0; }
        std::cout << "Usage: minigit branch [-c] [name]\n"; return 1;
    }

    if (cmd == "ls-files") {
        bool sortBySize = false;
        if (argc == 2) sortBySize = false;
        else if (argc == 3 && std::string(argv[2]) == "--sort=size") sortBySize = true;
        else { std::cout << "Usage: minigit ls-files [--sort=size]\n"; return 1; }
        doLsFiles(sortBySize); return 0;
    }

    std::cout << "Unknown command!\n";
    return 1;
}