#pragma once
#include "CommonTypes.h"
#include <string>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

inline bool minigitExists() { return fs::exists(".minigit"); }

inline bool ensureRepositoryReady() {
    if (!minigitExists()) { std::cout << "Error: repository not initialized. Run init first.\n"; return false; }
    return true;
}

inline bool isValidAddFilename(const std::string& filename) {
    if (filename.empty()) return false;
    if (filename == "." || filename == "..") return false;
    if (filename == ".minigit") return false;
    if (filename.find('/') != std::string::npos) return false;
    if (filename.find('\\') != std::string::npos) return false;
    return true;
}

inline bool workingFileExists(const std::string& filename) { return fs::exists(filename); }
inline bool isRegularWorkingFile(const std::string& filename) { return fs::is_regular_file(filename); }

inline int getFileSize(const std::string& filename) {
    std::error_code ec; auto s = fs::file_size(filename, ec);
    return ec ? 0 : static_cast<int>(s);
}

inline int computeChecksum(const std::string& filename) {
    std::ifstream in(filename, std::ios::binary);
    if (!in) return 0;
    int sum = 0; char ch;
    while (in.get(ch)) sum += static_cast<unsigned char>(ch);
    return sum;
}

inline bool fillFileMeta(const std::string& filename, FileMeta& out) {
    if (!isValidAddFilename(filename)) return false;
    if (!isRegularWorkingFile(filename)) return false;
    out.filename = filename; out.size = getFileSize(filename); out.checksum = computeChecksum(filename);
    return true;
}

inline bool readFileLines(const std::string& path, StringArray& out) {
    out.size = 0;
    std::ifstream in(path);
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) if (!out.push(trimCR(line))) return false;
    return true;
}

inline bool writeFileLines(const std::string& path, const StringArray& lines) {
    std::ofstream out(path);
    if (!out) return false;
    for (int i = 0; i < lines.size; i++) out << lines.data[i] << "\n";
    return static_cast<bool>(out);
}

inline bool loadIgnoreList(StringArray& out) {
    out.size = 0;
    std::ifstream in(".minigitignore");
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        line = trimCR(line);
        if (line.empty() || line[0] == '#') continue;
        if (!out.push(line)) return false;
    }
    for (int i = 1; i < out.size; i++) {
        std::string key = out.data[i]; int j = i - 1;
        while (j >= 0 && out.data[j] > key) { out.data[j + 1] = out.data[j]; j--; }
        out.data[j + 1] = key;
    }
    return true;
}

inline bool wildcardMatch(const std::string& pat, const std::string& str) {
    int p = 0, s = 0, star = -1, mark = 0;
    while (s < static_cast<int>(str.size())) {
        if (p < static_cast<int>(pat.size()) && (pat[p] == '?' || pat[p] == str[s])) { p++; s++; }
        else if (p < static_cast<int>(pat.size()) && pat[p] == '*') { star = p++; mark = s; }
        else if (star != -1) { p = star + 1; s = ++mark; }
        else return false;
    }
    while (p < static_cast<int>(pat.size()) && pat[p] == '*') p++;
    return p == static_cast<int>(pat.size());
}

inline bool binarySearchExact(const StringArray& arr, const std::string& value) {
    int lo = 0, hi = arr.size - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (arr.data[mid] == value) return true;
        if (arr.data[mid] < value) lo = mid + 1;
        else hi = mid - 1;
    }
    return false;
}

inline bool isIgnoredFile(const std::string& filename) {
    StringArray ignored;
    if (!loadIgnoreList(ignored)) return false;
    if (binarySearchExact(ignored, filename)) return true;
    for (int i = 0; i < ignored.size; i++) {
        const std::string& pat = ignored.data[i];
        bool hasWildcard = pat.find('*') != std::string::npos || pat.find('?') != std::string::npos;
        if (hasWildcard && wildcardMatch(pat, filename)) return true;
    }
    return false;
}