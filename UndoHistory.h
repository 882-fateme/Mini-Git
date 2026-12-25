#pragma once
#include "CommonTypes.h"
#include <string>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

inline bool g_suppressUndoRecord = false;

inline void setUndoSuppressed(bool v) { g_suppressUndoRecord = v; }

inline void recordUndo(const std::string& entry) {
    if (g_suppressUndoRecord) return;
    fs::create_directories(".minigit/undo");
    std::ofstream f(".minigit/undo/history.txt", std::ios::app);
    f << entry << "\n";
}

inline bool readUndoHistory(StringArray& arr) {
    arr.size = 0;
    std::ifstream f(".minigit/undo/history.txt");
    if (!f) return true;
    std::string line;
    while (std::getline(f, line)) {
        line = trimCR(line);
        if (!line.empty()) if (!arr.push(line)) return false;
    }
    return true;
}

inline void writeUndoHistory(const StringArray& arr) {
    fs::create_directories(".minigit/undo");
    std::ofstream f(".minigit/undo/history.txt");
    for (int i = 0; i < arr.size; i++) f << arr.data[i] << "\n";
}