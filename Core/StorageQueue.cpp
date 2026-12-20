#include "StorageQueue.h"
#include "FileUtils.h"
#include "../datastructures/QueueIterator.h"
#include <fstream>
#include <iostream>
#include <string>
#include <filesystem>

namespace fs = std::filesystem;

static fs::path queueFilePath() {
    return fs::path(".minigit") / "staging" / "queue.txt";
}

static std::string trimCR(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back();
    return s;
}

bool saveStagingQueue(const MyQueue& queue) {
    if (!minigitExists()) {
        std::cout << "Error: repository not initialized." << std::endl;
        return false;
    }

    fs::create_directories(queueFilePath().parent_path());

    std::ofstream out(queueFilePath());
    if (!out) {
        std::cout << "Error: cannot write staging queue." << std::endl;
        return false;
    }

    QueueIterator it(queue.getFront());
    while (it.hasNext()) {
        FileMeta item = it.next();
        out << item.filename << '\n';
        out << item.size << '\n';
        out << item.checksum << '\n';
    }

    return true;
}

bool loadStagingQueue(MyQueue& queue) {
    queue.clear();

    fs::path path = queueFilePath();
    if (!fs::exists(path)) {
        return true;
    }

    std::ifstream in(path);
    if (!in) {
        std::cout << "Error: cannot read staging queue." << std::endl;
        return false;
    }

    std::string name;
    std::string sizeLine;
    std::string sumLine;

    while (std::getline(in, name)) {
        if (!std::getline(in, sizeLine)) break;
        if (!std::getline(in, sumLine)) break;

        name = trimCR(name);
        sizeLine = trimCR(sizeLine);
        sumLine = trimCR(sumLine);

        if (name.empty()) continue;

        FileMeta meta;
        meta.filename = name;
        try {
            meta.size = std::stoi(sizeLine);
            meta.checksum = std::stoi(sumLine);
        } catch (...) {
            continue;
        }
        queue.enqueue(meta);
    }

    return true;
}