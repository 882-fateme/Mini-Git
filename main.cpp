#include <iostream>
#include <string>
#include "core/InitManager.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: minigit <init|add|status|commit...>" << std::endl;
        return 1;
    }
    std::string cmd = argv[1];

    if (cmd == "init") {
        initRepository();
        return 0;
    }

    if (!minigitExists()) {
        std::cerr << "error: not a minigit repository" << std::endl;
        return 1;
    }

    if (cmd == "add") { /* هفته ۲ نفر ۱ */ }
    else if (cmd == "commit") { /* هفته ۲ نفر ۲ */ }
    else {
        std::cout << "Unknown command!" << std::endl;
        return 1;
    }
    return 0;
}