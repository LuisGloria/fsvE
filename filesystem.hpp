#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct Node {
    std::string name;
    std::string fullPath;
    bool isDir;
    uint64_t size;
    std::vector<Node> children;
};

// maxDepth:
//           how many levels deep to recurse,                     -1 = unlimited,
//           list direct children only, do not recurse into them,    1 = limited.
Node scanPath(const std::string& path, int maxDepth = -1);
