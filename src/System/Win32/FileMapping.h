#pragma once

#include "windows.h"
#include <string>

class FileMapping
{
public:
    FileMapping();
    ~FileMapping();

    void open(const std::string& file);
    const void* map(size_t offset, size_t size);
    const void* map();
    static void unmap(const void* address);

    operator bool() const { return m_file != INVALID_HANDLE_VALUE; }

private:
    HANDLE m_file;
    HANDLE m_mapping;
};
