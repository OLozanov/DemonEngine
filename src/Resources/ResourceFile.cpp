#include "ResourceFile.h"

#include "memory.h"
#include <algorithm>
#include <stdexcept>

DiskFile::DiskFile(const std::string& filename)
{
    errno_t error = fopen_s(&m_file, filename.c_str(), "rb");
    if (error) throw std::runtime_error("Can't open file.");
}

DiskFile::DiskFile(FILE* file)
: m_file(file)
{
}

DiskFile::~DiskFile()
{
    fclose(m_file);
}

size_t DiskFile::read(void* dst, size_t size, size_t count)
{
    return fread(dst, size, count, m_file);
}

void DiskFile::move(int64_t offset, Origin origin)
{
    fseek(m_file, offset, origin);
}

MemoryFile::MemoryFile(uint8_t* address, size_t size)
: m_allocate(false)
, m_buffer(address)
, m_size(size)
, m_offset(0)
{
}

MemoryFile::MemoryFile(size_t size)
: m_allocate(true)
, m_buffer(new uint8_t[size])
, m_size(size)
, m_offset(0)
{

}

MemoryFile::~MemoryFile()
{
    if (m_allocate) delete[] m_buffer;
}

size_t MemoryFile::read(void* dst, size_t size, size_t count)
{
    if (m_offset == m_size) return 0; // eof

    size_t num = std::min(size * count, m_size - m_offset);

    const uint8_t* src = m_buffer + m_offset;
    memcpy(dst, src, num);

    m_offset += num;

    return num;
}

void MemoryFile::move(int64_t offset, Origin origin)
{
    switch (origin)
    {
    case Set: m_offset = std::min(size_t(offset), m_size); break;
    case Cur: m_offset = std::min(m_offset + offset, m_size); break;
    case End: m_offset = std::clamp(m_size + offset, size_t(0), m_size); break;
    }
}