#include "InitManager.h"
#include <iostream>
#include <filesystem>
#include <fstream>
#include <string>
#include <stdexcept>

namespace fs = std::filesystem;

//bool minigitExists() {
//    return fs::exists(".minigit");
//}

void initRepository() {
    fs::path repo = ".minigit";
    if (fs::exists(repo)) {
        std::cout << "Warning: Repository already initialized!" << std::endl;
        return;
    }
    try {
        fs::create_directories(repo / "staging");
        fs::create_directories(repo / "commits");
        fs::create_directories(repo / "commits_files");
        fs::create_directories(repo / "branches");
        fs::create_directories(repo / "stash");
        fs::create_directories(repo / "undo");

        std::ofstream metadata(repo / "metadata.txt");
        if (!metadata) throw std::runtime_error("Cannot create metadata file!");
        metadata << "MINIGIT_VERSION=1\n";
        metadata << "NEXT_COMMIT_ID=1\n";
        metadata.close();

        std::ofstream head(repo / "HEAD");
        head << "master\n";
        head.close();

        std::ofstream master(repo / "branches" / "master.txt");
        master << "HEAD_COMMIT=NONE\n";
        master.close();

        std::cout << "Mini-Git repository initialized successfully!" << std::endl;
    }
    catch (const std::exception& e) {
        std::cout << "Initialization failed: " << e.what() << std::endl;
    }
}