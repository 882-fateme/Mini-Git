#pragma once
#include "CommonTypes.h"
#include <string>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

class BranchManager {
public:
    std::string getCurrentBranch() {
        std::ifstream h(".minigit/HEAD");
        if (!h) return "";
        std::string name; std::getline(h, name); return trimCR(name);
    }
    void setCurrentBranch(const std::string& name) {
        std::ofstream h(".minigit/HEAD"); h << name << "\n";
    }
    int getHeadCommit() {
        std::ifstream f(".minigit/HEAD_COMMIT");
        if (!f) return -1;
        std::string line; std::getline(f, line); line = trimCR(line);
        auto pos = line.find('=');
        if (pos != std::string::npos) line = trimCR(line.substr(pos + 1));
        if (line.empty() || line == "NONE") return -1;
        try { return std::stoi(line); } catch (...) { return -1; }
    }
    void setHeadCommit(int id) {
        std::ofstream f(".minigit/HEAD_COMMIT");
        if (id == -1) f << "HEAD_COMMIT=NONE\n"; else f << "HEAD_COMMIT=" << id << "\n";
    }
    int getBranchTip(const std::string& branch) {
        std::ifstream f(".minigit/branches/" + branch + ".txt");
        if (!f) return -1;
        std::string line; std::getline(f, line);
        auto pos = line.find('=');
        if (pos == std::string::npos) return -1;
        std::string v = trimCR(line.substr(pos + 1));
        if (v == "NONE" || v.empty()) return -1;
        try { return std::stoi(v); } catch (...) { return -1; }
    }
    void setBranchTip(const std::string& branch, int id) {
        std::ofstream f(".minigit/branches/" + branch + ".txt");
        if (id == -1) f << "HEAD_COMMIT=NONE\n"; else f << "HEAD_COMMIT=" << id << "\n";
    }
    bool branchExists(const std::string& branch) { return fs::exists(".minigit/branches/" + branch + ".txt"); }
    void createBranch(const std::string& name) {
        if (name.empty() || name.find('/') != std::string::npos || name.find('\\') != std::string::npos) { std::cout << "error: invalid branch name\n"; return; }
        if (branchExists(name)) { std::cout << "Warning: branch already exists: " << name << "\n"; return; }
        int tip = getBranchTip(getCurrentBranch());
        setBranchTip(name, tip);
        std::cout << "Branch created: " << name << "\n";
    }
    void getBranchNames(StringArray& out) {
        out.size = 0;
        if (!fs::exists(".minigit/branches")) return;
        for (auto& e : fs::directory_iterator(".minigit/branches")) {
            std::string fn = e.path().filename().string();
            if (fn.size() > 4 && fn.substr(fn.size() - 4) == ".txt") out.push(fn.substr(0, fn.size() - 4));
        }
    }
};