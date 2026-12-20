#include "BranchManager.h"
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

static std::string trimCR(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back();
    return s;
}

static bool parseInt(const std::string& s, int& out) {
    try { out = std::stoi(trimCR(s)); return true; }
    catch (...) { return false; }
}

std::string BranchManager::getCurrentBranch() {
    std::ifstream h(".minigit/HEAD");
    if (!h) return "";
    std::string name;
    std::getline(h, name);
    return trimCR(name);
}

void BranchManager::setCurrentBranch(const std::string& name) {
    std::ofstream h(".minigit/HEAD");
    h << name << "\n";
}

int BranchManager::getBranchTip(const std::string& branch) {
    std::ifstream f(".minigit/branches/" + branch + ".txt");
    if (!f) return -1;
    std::string line;
    std::getline(f, line);
    auto pos = line.find('=');
    if (pos == std::string::npos) return -1;
    std::string val = trimCR(line.substr(pos + 1));
    if (val == "NONE" || val.empty()) return -1;
    int v;
    return parseInt(val, v) ? v : -1;
}

void BranchManager::setBranchTip(const std::string& branch, int id) {
    std::ofstream f(".minigit/branches/" + branch + ".txt");
    if (id == -1) f << "HEAD_COMMIT=NONE\n";
    else f << "HEAD_COMMIT=" << id << "\n";
}

bool BranchManager::branchExists(const std::string& branch) {
    return fs::exists(".minigit/branches/" + branch + ".txt");
}

void BranchManager::createBranch(const std::string& name) {
    if (branchExists(name)) return;
    int tip = getBranchTip(getCurrentBranch());
    setBranchTip(name, tip);
}

void BranchManager::getBranchNames(std::string* out, int& n, int capacity) {
    n = 0;
    if (!fs::exists(".minigit/branches")) return;
    for (auto& e : fs::directory_iterator(".minigit/branches")) {
        if (n >= capacity) break;
        std::string fname = e.path().filename().string();
        if (fname.size() > 4 && fname.substr(fname.size() - 4) == ".txt") {
            out[n++] = fname.substr(0, fname.size() - 4);
        }
    }
}
int BranchManager::getHeadCommit() {
    std::ifstream f(".minigit/HEAD_COMMIT");
    if (!f) return -1;
    std::string line;
    std::getline(f, line);
    auto pos = line.find('=');
    if (pos == std::string::npos) return -1;
    std::string v = trimCR(line.substr(pos + 1));
    if (v == "NONE" || v.empty()) return -1;
    int id;
    return parseInt(v, id) ? id : -1;
}

void BranchManager::setHeadCommit(int id) {
    std::ofstream f(".minigit/HEAD_COMMIT");
    if (id == -1) f << "HEAD_COMMIT=NONE\n";
    else f << "HEAD_COMMIT=" << id << "\n";
}