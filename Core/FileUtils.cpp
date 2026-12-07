#include "FileUtils.h"
#include <filesystem>
bool minigitExists() {
    return std::filesystem::exists(".minigit");
}