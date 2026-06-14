#include "filesystem.hpp"
#include <filesystem>

namespace fs = std::filesystem;

Node scanPath(const std::string& path, int maxDepth) {
    Node root;
    root.fullPath = path;
    root.name = fs::path(path).filename().string();
    if (root.name.empty()) root.name = path;
    root.isDir = true;
    root.size = 0;

    // maxDepth == 0: No recursion
    // maxDepth  < 0: Full recursion
    // maxDepth  > 0: Recurse but decrement each level

    try {
        for (const auto& entry : fs::directory_iterator(path,
            fs::directory_options::skip_permission_denied)) {
            Node n;
        n.name     = entry.path().filename().string();
        n.fullPath = entry.path().string();
        n.isDir    = entry.is_directory();
        n.size     = 0;

        if (n.isDir && maxDepth != 0) {
            int nextDepth = (maxDepth < 0) ? -1 : maxDepth - 1;
            n = scanPath(entry.path().string(), nextDepth);
        } else if (!n.isDir) {
            try {
                n.size = entry.is_regular_file() ? entry.file_size() : 0;
            } catch (...) {
                n.size = 0;
            }
        }
        // placeholder node (no children) so it shows as a plane stub.

        root.size += n.size;
        root.children.push_back(n);
        }
    } catch (...) {}

    return root;
}
