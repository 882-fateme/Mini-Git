#pragma once
#include <string>
#include <new>

struct FileMeta {
    std::string filename;
    int size = 0;
    int checksum = 0;
};

struct MetaArray {
    FileMeta* data = nullptr;
    int size = 0;
    int capacity = 0;
    MetaArray() = default;
    MetaArray(const MetaArray&) = delete;
    MetaArray& operator=(const MetaArray&) = delete;
    ~MetaArray() { delete[] data; }
    bool push(const FileMeta& item) {
        if (size == capacity) {
            int nc = capacity == 0 ? 16 : capacity * 2;
            if (nc < capacity) return false;
            FileMeta* nd = new (std::nothrow) FileMeta[nc];
            if (!nd) return false;
            for (int i = 0; i < size; i++) nd[i] = data[i];
            delete[] data; data = nd; capacity = nc;
        }
        data[size++] = item; return true;
    }
    void copyFrom(const MetaArray& o) { size = 0; for (int i = 0; i < o.size; i++) push(o.data[i]); }
    int find(const std::string& name) const { for (int i = 0; i < size; i++) if (data[i].filename == name) return i; return -1; }
};

struct StringArray {
    std::string* data = nullptr;
    int size = 0;
    int capacity = 0;
    StringArray() = default;
    StringArray(const StringArray&) = delete;
    StringArray& operator=(const StringArray&) = delete;
    ~StringArray() { delete[] data; }
    bool push(const std::string& item) {
        if (size == capacity) {
            int nc = capacity == 0 ? 16 : capacity * 2;
            if (nc < capacity) return false;
            std::string* nd = new (std::nothrow) std::string[nc];
            if (!nd) return false;
            for (int i = 0; i < size; i++) nd[i] = data[i];
            delete[] data; data = nd; capacity = nc;
        }
        data[size++] = item; return true;
    }
    void copyFrom(const StringArray& o) { size = 0; for (int i = 0; i < o.size; i++) push(o.data[i]); }
    int find(const std::string& v) const { for (int i = 0; i < size; i++) if (data[i] == v) return i; return -1; }
};

struct CommitMeta {
    int id = -1;
    std::string message;
    long timestamp = 0;
    int parent = -1;
    int parent2 = -1;
    MetaArray files;
};

struct StashState {
    FileMeta* files = nullptr;
    int fileCount = 0;
    long timestamp = 0;
};

inline std::string trimCR(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back();
    return s;
}

inline bool stringArraysEqual(const StringArray& a, const StringArray& b) {
    if (a.size != b.size) return false;
    for (int i = 0; i < a.size; i++) if (a.data[i] != b.data[i]) return false;
    return true;
}