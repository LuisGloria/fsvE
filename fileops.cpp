#include "fileops.hpp"
#include <filesystem>
#include <stdexcept>

namespace fs = std::filesystem;

FileOpResult fileRename(const std::string& oldPath, const std::string& newName) {
    try {
        fs::path op(oldPath);
        fs::path np = op.parent_path() / newName;
        if (fs::exists(np))
            return { false, "'" + newName + "' already exists" };
        fs::rename(op, np);
        return { true, {} };
    } catch (const std::exception& e) {
        return { false, e.what() };
    }
}

FileOpResult fileDelete(const std::string& path, bool isDir) {
    try {
        if (isDir)
            fs::remove_all(path);
        else
            fs::remove(path);
        return { true, {} };
    } catch (const std::exception& e) {
        return { false, e.what() };
    }
}

FileOpResult fileMove(const std::string& srcPath, const std::string& destDir) {
    try {
        fs::path src(srcPath);
        fs::path dst = fs::path(destDir) / src.filename();
        if (fs::exists(dst))
            return { false, "Target '" + dst.string() + "' already exists" };
        fs::rename(src, dst);
        return { true, {} };
    } catch (const std::exception& e) {
        return { false, e.what() };
    }
}
