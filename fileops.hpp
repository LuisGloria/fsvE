#pragma once
#include <string>

struct FileOpResult {
    bool ok;
    std::string error;
};

FileOpResult fileRename(const std::string& oldPath, const std::string& newName);
FileOpResult fileDelete(const std::string& path, bool isDir);
FileOpResult fileMove  (const std::string& srcPath, const std::string& destDir);
