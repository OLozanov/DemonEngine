#pragma once

#include "stdio.h"
#include <string>
#include <stdint.h>

class ResourceFile
{
public:
    enum Origin
    {
        Cur = 1,
        End = 2,
        Set = 0
    };

public:
    virtual ~ResourceFile() = default;

    virtual size_t read(void* dst, size_t size, size_t count) = 0;
    virtual void move(int64_t offset, Origin origin = Set) = 0;
};

class DiskFile : public ResourceFile
{
public:
    DiskFile(const std::string& filename);
    DiskFile(FILE* file);
    ~DiskFile() override;

    size_t read(void* dst, size_t size, size_t count) override;
    void move(int64_t offset, Origin origin) override;

private:
    FILE* m_file;
};

class MemoryFile : public ResourceFile
{
public:
    MemoryFile(uint8_t* address, size_t size);
    explicit MemoryFile(size_t size);

    ~MemoryFile();

    uint8_t* address() { return m_buffer; }
    const uint8_t* address() const { return m_buffer; }

    size_t read(void* dst, size_t size, size_t count) override;
    void move(int64_t offset, Origin origin) override;

private:
    const bool m_allocate;
    uint8_t* m_buffer;

    size_t m_size;
    size_t m_offset;
};