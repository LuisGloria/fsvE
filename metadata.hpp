#pragma once
#include <string>
#include <vector>
#include <cstdint>

struct MetaField {
    std::string key;
    std::string value;
};

struct Metadata {
    std::vector<MetaField> fields;  // ordered key/value pairs for display
    bool loaded = false;
};

Metadata loadMetadata(const std::string& path, bool isDir, uint64_t size);
