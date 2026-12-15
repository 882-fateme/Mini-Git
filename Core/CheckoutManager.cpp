#include "CheckoutManager.h"
#include "../datastructures/BranchManager.h"
#include <iostream>
#include <fstream>
#include <filesystem>
namespace fs = std::filesystem;

static std::string trimCR(std::string s) {
    if (!s.empty() && s.back() == '\r') s.pop_back();
    return s;
}

void doCheckout(int id) {
    if (!fs::exists(".minigit")) {
        std::cout << "error: not a minigit repository\n";
        return;
    }
    std::string cpath = ".minigit/commits/" + std::to_string(id) + ".txt";
    if (!fs::exists(cpath)) {
        std::cout << "error: commit " << id << " not found\n";
        return;
    }
    // خواندن لیست فایل‌های آن کامیت
    std::ifstream f(cpath);
    std::string line;
    std::string files[200]; int n = 0;
    bool inFiles = false;
    while (std::getline(f, line)) {
        line = trimCR(line);
        if (line.rfind("FILES=", 0) == 0) { inFiles = true; continue; }
        if (inFiles && n < 200) {
            auto p = line.find('|');
            if (p != std::string::npos) files[n++] = line.substr(0, p);
        }
    }
    f.close();

    // برگرداندن فایل‌ها به پوشه کاری
    // اگر بکاپ محتوایی وجود داشت از آن کپی کن، وگرنه فایل خالی بساز
    std::string backupDir = ".minigit/commits_files/" + std::to_string(id);
    for (int i = 0; i < n; i++) {
        std::string src = backupDir + "/" + files[i];
        std::string dst = "./" + files[i];
        try {
            if (fs::exists(src)) fs::copy_file(src, dst, fs::copy_options::overwrite_existing);
            else {
                std::ofstream o(dst);
                o.close();
            }
        } catch (...) {}
    }

    // اتصال HEAD به این گره: شاخه فعلی را روی همین id نگه می‌داریم
    BranchManager bm;
    std::string br = trimCR(bm.getCurrentBranch());
    bm.setBranchTip(br, id);
    std::cout << "Checked out " << id << "\n";
}