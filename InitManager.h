#pragma once
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

inline void initRepository() {
    fs::path repo = ".minigit";
    if (fs::exists(repo)) { std::cout << "Warning: Repository already initialized!\n"; return; }
    try {
        fs::create_directories(repo / "staging");
        fs::create_directories(repo / "commits");
        fs::create_directories(repo / "commits_files");
        fs::create_directories(repo / "branches");
        fs::create_directories(repo / "stash");
        fs::create_directories(repo / "undo");
        std::ofstream metadata(repo / "metadata.txt");
        if (!metadata) throw std::runtime_error("Cannot create metadata file");
        metadata << "MINIGIT_VERSION=1\nNEXT_COMMIT_ID=1\n";
        std::ofstream head(repo / "HEAD"); head << "master\n";
        std::ofstream headCommit(repo / "HEAD_COMMIT"); headCommit << "HEAD_COMMIT=NONE\n";
        std::ofstream master(repo / "branches" / "master.txt"); master << "HEAD_COMMIT=NONE\n";
        std::cout << "Mini-Git repository initialized successfully!\n";
    } catch (const std::exception& e) {
        std::cout << "Initialization failed: " << e.what() << "\n";
    }
}