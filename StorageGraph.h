#pragma once
#include "CommonTypes.h"
#include "FileUtils.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <new>
#include <system_error>

namespace fs = std::filesystem;

inline int readNextCommitId() {
    std::ifstream f(".minigit/metadata.txt"); std::string line;
    while (std::getline(f, line)) {
        line = trimCR(line);
        if (line.rfind("NEXT_COMMIT_ID=", 0) == 0) { try { return std::stoi(line.substr(15)); } catch (...) { return 1; } }
    }
    return 1;
}

inline void writeNextCommitId(int id) {
    StringArray lines; std::ifstream f(".minigit/metadata.txt"); std::string line; bool found = false;
    while (std::getline(f, line)) {
        line = trimCR(line);
        if (line.rfind("NEXT_COMMIT_ID=", 0) == 0) { line = "NEXT_COMMIT_ID=" + std::to_string(id); found = true; }
        lines.push(line);
    }
    if (!found) lines.push("NEXT_COMMIT_ID=" + std::to_string(id));
    std::ofstream o(".minigit/metadata.txt");
    for (int i = 0; i < lines.size; i++) o << lines.data[i] << "\n";
}

struct StorageGraph {
    static bool readCommitMeta(int id, CommitMeta& out) {
        out.id = -1; out.message.clear(); out.timestamp = 0; out.parent = -1; out.parent2 = -1; out.files.size = 0;
        std::ifstream f(".minigit/commits/" + std::to_string(id) + ".txt");
        if (!f) return false;
        std::string line; bool inFiles = false; bool hasId = false;
        try {
            while (std::getline(f, line)) {
                line = trimCR(line);
                if (line.rfind("ID=", 0) == 0) { out.id = std::stoi(line.substr(3)); hasId = true; }
                else if (line.rfind("MESSAGE=", 0) == 0) out.message = line.substr(8);
                else if (line.rfind("TIMESTAMP=", 0) == 0) out.timestamp = std::stol(line.substr(10));
                else if (line.rfind("PARENT2=", 0) == 0) { std::string v = line.substr(8); out.parent2 = (v == "NONE") ? -1 : std::stoi(v); }
                else if (line.rfind("PARENT=", 0) == 0) { std::string v = line.substr(7); out.parent = (v == "NONE") ? -1 : std::stoi(v); }
                else if (line.rfind("FILES=", 0) == 0) { inFiles = true; continue; }
                if (!inFiles) continue;
                auto p1 = line.find('|'); if (p1 == std::string::npos) continue;
                auto p2 = line.find('|', p1 + 1); if (p2 == std::string::npos) continue;
                FileMeta m; m.filename = line.substr(0, p1);
                m.size = std::stoi(line.substr(p1 + 1, p2 - p1 - 1));
                m.checksum = std::stoi(line.substr(p2 + 1));
                if (!out.files.push(m)) return false;
            }
        } catch (...) { return false; }
        return hasId;
    }

    static bool saveCommitMeta(const CommitMeta& meta) {
        std::error_code ec; fs::create_directories(".minigit/commits", ec); if (ec) return false;
        std::ofstream out(".minigit/commits/" + std::to_string(meta.id) + ".txt");
        if (!out) return false;
        out << "ID=" << meta.id << "\n";
        out << "MESSAGE=" << meta.message << "\n";
        out << "TIMESTAMP=" << meta.timestamp << "\n";
        out << "PARENT=" << (meta.parent == -1 ? "NONE" : std::to_string(meta.parent)) << "\n";
        out << "PARENT2=" << (meta.parent2 == -1 ? "NONE" : std::to_string(meta.parent2)) << "\n";
        out << "FILES=" << meta.files.size << "\n";
        for (int i = 0; i < meta.files.size; i++)
            out << meta.files.data[i].filename << "|" << meta.files.data[i].size << "|" << meta.files.data[i].checksum << "\n";
        return static_cast<bool>(out);
    }

    static bool fileExistsInCommit(int commitId, const std::string& filename) {
        if (commitId == -1) return false;
        CommitMeta m; if (!readCommitMeta(commitId, m)) return false;
        return m.files.find(filename) >= 0;
    }

    static bool loadFileLines(int commitId, const std::string& filename, StringArray& out) {
        out.size = 0;
        CommitMeta meta; if (!readCommitMeta(commitId, meta)) return false;
        std::string path = ".minigit/commits_files/" + std::to_string(commitId) + "/" + filename;
        std::ifstream in(path); if (!in) return false;
        std::string header; if (!std::getline(in, header)) return true;
        header = trimCR(header);
        if (header == "TYPE=FULL") {
            std::string line; while (std::getline(in, line)) if (!out.push(trimCR(line))) return false;
            return true;
        }
        if (header == "TYPE=SAME") {
            if (meta.parent == -1) return false;
            return loadFileLines(meta.parent, filename, out);
        }
        if (header == "TYPE=DIFF") {
            if (meta.parent == -1) return false;
            StringArray base; if (!loadFileLines(meta.parent, filename, base)) return false;
            int idx = 0; std::string op;
            while (std::getline(in, op)) {
                op = trimCR(op);
                if (op == "K") { if (idx >= base.size) return false; if (!out.push(base.data[idx++])) return false; }
                else if (op == "D") { if (idx >= base.size) return false; idx++; }
                else if (op.rfind("I|", 0) == 0) { if (!out.push(op.substr(2))) return false; }
                else return false;
            }
            return true;
        }
        if (!out.push(header)) return false;
        std::string line; while (std::getline(in, line)) if (!out.push(trimCR(line))) return false;
        return true;
    }

    static bool saveFileDelta(int commitId, const std::string& filename, const StringArray& newLines, int parentId) {
        std::string path = ".minigit/commits_files/" + std::to_string(commitId) + "/" + filename;
        std::error_code ec; fs::create_directories(fs::path(path).parent_path(), ec); if (ec) return false;
        std::ofstream out(path); if (!out) return false;
        if (parentId == -1 || !fileExistsInCommit(parentId, filename)) {
            for (int i = 0; i < newLines.size; i++) out << newLines.data[i] << "\n";
            return static_cast<bool>(out);
        }
        StringArray parentLines;
        if (!loadFileLines(parentId, filename, parentLines)) return false;
        if (stringArraysEqual(parentLines, newLines)) { out << "TYPE=SAME\n"; return static_cast<bool>(out); }
        int n = parentLines.size, m = newLines.size, cols = m + 1;
        int* dp = new (std::nothrow) int[(n + 1) * (m + 1)]();
        if (!dp) return false;
        for (int i = n - 1; i >= 0; i--)
            for (int j = m - 1; j >= 0; j--) {
                if (parentLines.data[i] == newLines.data[j]) dp[i * cols + j] = 1 + dp[(i + 1) * cols + j + 1];
                else dp[i * cols + j] = dp[(i + 1) * cols + j] > dp[i * cols + j + 1] ? dp[(i + 1) * cols + j] : dp[i * cols + j + 1];
            }
        out << "TYPE=DIFF\n";
        int i = 0, j = 0;
        while (i < n || j < m) {
            if (i < n && j < m && parentLines.data[i] == newLines.data[j]) { out << "K\n"; i++; j++; }
            else if (j < m && (i == n || dp[i * cols + j + 1] >= dp[(i + 1) * cols + j])) { out << "I|" << newLines.data[j] << "\n"; j++; }
            else { out << "D\n"; i++; }
        }
        delete[] dp;
        return static_cast<bool>(out);
    }

    static bool deleteCommit(int id) {
        std::error_code ec; bool ok = true;
        if (!fs::remove(".minigit/commits/" + std::to_string(id) + ".txt", ec)) ok = false;
        ec.clear(); fs::remove_all(".minigit/commits_files/" + std::to_string(id), ec);
        if (ec) ok = false;
        return ok;
    }
};