#include "FileMapping.h"

FileMapping::FileMapping()
: m_file(INVALID_HANDLE_VALUE)
, m_mapping(INVALID_HANDLE_VALUE)
{
}

FileMapping::~FileMapping()
{
    if (m_file != INVALID_HANDLE_VALUE)
    {
        CloseHandle(m_mapping);
        CloseHandle(m_file);
    }
}

void FileMapping::open(const std::string& file)
{
    m_file = CreateFileA(file.c_str(), GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

    DWORD hiword;
    DWORD loword = GetFileSize(m_file, &hiword);

    m_mapping = CreateFileMappingA(m_file, NULL, PAGE_READONLY, hiword, loword, NULL);
}

const void* FileMapping::map()
{
    DWORD hiword;
    DWORD loword = GetFileSize(m_file, &hiword);

    return MapViewOfFile(m_mapping, FILE_MAP_READ, 0, 0, (size_t(hiword) << 32) | loword);
}

const void* FileMapping::map(size_t offset, size_t size)
{
    return MapViewOfFile(m_mapping, FILE_MAP_READ, HIWORD(offset), LOWORD(offset), size);
}

void FileMapping::unmap(const void* address)
{
    UnmapViewOfFile(address);
}

