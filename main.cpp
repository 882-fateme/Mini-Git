#include <iostream>
#include <string>
#include "Core/InitManager.h"
#include "Core/FileUtils.h"
#include "Core/StorageQueue.h"
#include "datastructures/MyQueue.h"
#include "datastructures/QueueIterator.h"
#include "Core/CommitManager.h"
#include "Core/CheckoutManager.h"
#include "Core/LogManager.h"
#include "Core/StashManager.h"
#include "Core/UndoManager.h"
#include "Core/GcManager.h"
#include "datastructures/BranchManager.h"
#include "sorting/BasicSort.h"
#include "Core/LsFilesManager.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: minigit <init|add|status|commit...>" << std::endl;
        return 1;
    }

    std::string cmd = argv[1];

    if (cmd == "init") {
        initRepository();
        return 0;
    }

    if (!minigitExists()) {
        std::cerr << "error: not a minigit repository" << std::endl;
        return 1;
    }

    if (cmd == "add") {
        if (argc < 3) {
            std::cout << "Error: missing filename. Usage: minigit add [filename]" << std::endl;
            return 1;
        }

        std::string filename = argv[2];

        if (!isValidAddFilename(filename)) {
            std::cout << "Error: invalid filename." << std::endl;
            return 1;
        }

        if (!isRegularWorkingFile(filename)) {
            std::cout << "Error: file not found in working directory: " << filename << std::endl;
            return 1;
        }

        MyQueue staging;
        if (!loadStagingQueue(staging)) {
            return 1;
        }

        if (staging.contains(filename)) {
            std::cout << "Warning: " << filename << " is already in staging area." << std::endl;
            return 0;
        }

        FileMeta meta;
        if (!fillFileMeta(filename, meta)) {
            std::cout << "Error: cannot read file metadata." << std::endl;
            return 1;
        }

        staging.enqueue(meta);

        if (!saveStagingQueue(staging)) {
            return 1;
        }

recordUndo("ADD:" + filename);

        std::cout << "Added " << filename << " to staging area." << std::endl;
        return 0;
    }
    else if (cmd == "status") {
        MyQueue staging;
        if (!loadStagingQueue(staging)) {
            return 1;
        }

        if (staging.isEmpty()) {
            std::cout << "Staging area is empty." << std::endl;
            return 0;
        }

        std::cout << "Staged files:" << std::endl;
        QueueIterator it(staging.getFront());
        while (it.hasNext()) {
            FileMeta item = it.next();
            std::cout << item.filename
                      << "  size=" << item.size
                      << "  checksum=" << item.checksum
                      << std::endl;
        }
        return 0;
    }
 else if (cmd == "commit") {
    if (argc < 4 || std::string(argv[2]) != "-m") {
        std::cout << "Usage: minigit commit -m \"message\"" << std::endl;
        return 1;
    }
    std::string message = argv[3];
    for (int i = 4; i < argc; i++) message += " " + std::string(argv[i]);
    doCommit(message);
    return 0;
}
  else if (cmd == "log") {
    if (argc == 2 || (argc == 3 && std::string(argv[2]) == "--date-order")) {
        doLogDateOrder();
    } else {
        std::cout << "Usage: minigit log [--date-order]" << std::endl;
        return 1;
    }
    return 0;
}
    else if (cmd == "checkout") {
        if (argc < 3) {
            std::cout << "Usage: minigit checkout [id]" << std::endl;
            return 1;
        }
        try {
            doCheckout(std::stoi(argv[2]));
        } catch (...) {
            std::cout << "Error: invalid commit id." << std::endl;
            return 1;
        }
        return 0;
    }
    else if (cmd == "stash") {
        if (argc >= 3 && std::string(argv[2]) == "pop") {
            doStashPop();
        } else {
            doStash();
        }
        return 0;
    }
    else if (cmd == "undo") {
        doUndo();
        return 0;
    }
    else if (cmd == "gc") {
        doGc();
        return 0;
    }
else if (cmd == "branch") {
    BranchManager bm;
    if (argc == 2) {
        std::string names[100]; int n = 0;
        bm.getBranchNames(names, n, 100);
        BasicSort::insertionSort(names, n);
        std::string cur = bm.getCurrentBranch();
        if (!cur.empty() && cur.back() == '\r') cur.pop_back();
        for (int i = 0; i < n; i++)
            std::cout << (names[i] == cur ? "* " : "  ") << names[i] << std::endl;
        return 0;
    }
    if (argc == 3) { bm.createBranch(argv[2]); return 0; }
    if (argc == 4 && std::string(argv[2]) == "-c") { bm.createBranch(argv[3]); return 0; }
    std::cout << "Usage: minigit branch [-c] [name]" << std::endl;
    return 1;
}

else if (cmd == "ls-files") {
    bool sortBySize = false;

    if (argc == 2) {
        sortBySize = false;
    }
    else if (argc == 3 && std::string(argv[2]) == "--sort=size") {
        sortBySize = true;
    }
    else {
        std::cout << "Usage: minigit ls-files [--sort=size]" << std::endl;
        return 1;
    }

    doLsFiles(sortBySize);
    return 0;
}
    else {
        std::cout << "Unknown command!" << std::endl;
        return 1;
    }

    return 0;
}