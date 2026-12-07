#pragma once
#include <string>

struct FileMeta {
    std::string filename;
    int size = 0;
    int checksum = 0;
};

struct StashState {
    FileMeta* files = nullptr;
    int fileCount = 0;
    long timestamp = 0;
};