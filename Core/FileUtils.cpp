#include "FileUtils.h"
#include <iostream>
#include <fstream>
#include <filesystem>

namespace fs = std::filesystem;

bool minigitExists() {
    return fs::exists(".minigit");
}

bool ensureRepositoryReady() {
    if (!minigitExists()) {
        std::cout << "Error: repository not initialized. Run init first." << std::endl;
        return false;
    }
    return true;
}

bool isValidAddFilename(const std::string& filename) {
    if (filename.empty()) return false;
    if (filename == "." || filename == "..") return false;
    if (filename == ".minigit") return false;

    // طبق پروژه فقط اسم فایل، نه مسیر
    if (filename.find('/') != std::string::npos) return false;
    if (filename.find('\\') != std::string::npos) return false;

    return true;
}

bool workingFileExists(const std::string& filename) {
    return fs::exists(filename);
}

bool isRegularWorkingFile(const std::string& filename) {
    return fs::exists(filename) && fs::is_regular_file(filename);
}

int getFileSize(const std::string& filename) {
    return static_cast<int>(fs::file_size(filename));
}

int computeChecksum(const std::string& filename) {
    std::ifstream in(filename, std::ios::binary);
    if (!in) return 0;

    int sum = 0;
    char ch;
    while (in.get(ch)) {
        sum += static_cast<unsigned char>(ch);
    }
    return sum;
}

bool fillFileMeta(const std::string& filename, FileMeta& out) {
    if (!isValidAddFilename(filename)) return false;
    if (!isRegularWorkingFile(filename)) return false;

    out.filename = filename;
    out.size = getFileSize(filename);
    out.checksum = computeChecksum(filename);
    return true;
}