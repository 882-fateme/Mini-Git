#include "LsFilesManager.h"
#include "StorageQueue.h"
#include "../datastructures/MyQueue.h"
#include "../datastructures/QueueIterator.h"
#include "../sorting/LinearSort.h"

#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;

void doLsFiles(bool sortBySize)
{
    if (!fs::exists(".minigit")) {
        std::cout << "error: not a minigit repository\n";
        return;
    }

    MyQueue staging;
    if (!loadStagingQueue(staging)) {
        return;
    }

    if (staging.isEmpty()) {
        std::cout << "No files staged.\n";
        return;
    }

    FileMeta arr[200];
    int n = 0;

    QueueIterator it(staging.getFront());
    while (it.hasNext() && n < 200) {
        arr[n++] = it.next();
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