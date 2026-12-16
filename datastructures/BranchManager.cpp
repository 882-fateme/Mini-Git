#include "BranchManager.h"
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

std::string BranchManager::getCurrentBranch() {
    std::ifstream h(".minigit/HEAD");
    std::string name;
    std::getline(h, name);
    return name;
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
    std::string val = line.substr(pos + 1);
    if (val == "NONE") return -1;
    return std::stoi(val);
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

void BranchManager::getBranchNames(std::string* out, int& n) {
    n = 0;
    for (auto& e : fs::directory_iterator(".minigit/branches")) {
        std::string fname = e.path().filename().string();
        if (fname.size() > 4 && fname.substr(fname.size() - 4) == ".txt") {
            out[n++] = fname.substr(0, fname.size() - 4);
        }
    }
}