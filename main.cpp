#include <iostream>
#include <string>
#include "Core/InitManager.h"
#include "Core/FileUtils.h"
#include "Core/StorageQueue.h"
#include "datastructures/MyQueue.h"
#include "datastructures/QueueIterator.h"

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
        /* نفر ۲ */
    }
    else {
        std::cout << "Unknown command!" << std::endl;
        return 1;
    }

    return 0;
}