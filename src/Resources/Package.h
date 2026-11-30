#pragma once

#include "System/Win32/FileMapping.h"

#include <string>
#include <vector>
#include <unordered_map>

class MemoryFile;

struct FileEntry
{
    uint32_t offset;
    uint32_t compressedSize;
    uint32_t uncompressedSize;
};

class Package
{
public:
    using FileId = size_t;
    static constexpr size_t InvalidFileId = -1;

public:
    Package(const std::string& fname);

    FileId find(const std::string& path) const;
    MemoryFile* open(FileId id);

private:
    std::string m_name;

    std::vector<FileEntry> m_entries;
    std::unordered_map<std::string, FileId> m_files;

    FileMapping m_fileMapping;

    const uint8_t* m_mapping;
};
