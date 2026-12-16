#pragma once
#include <string>
#include "../CommonTypes.h"

bool minigitExists();
bool ensureRepositoryReady();

bool workingFileExists(const std::string& filename);
bool isRegularWorkingFile(const std::string& filename);
bool isValidAddFilename(const std::string& filename);

int getFileSize(const std::string& filename);
int computeChecksum(const std::string& filename);
bool fillFileMeta(const std::string& filename, FileMeta& out);