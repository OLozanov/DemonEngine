#include "Package.h"

#include "Resources/ResourceFile.h"

#include "zlib.h"

#include <iostream>
#include "stdio.h"

#pragma pack(push, 1)
struct PackEnd
{
	uint32_t magic;
	uint16_t thisDisk;
	uint16_t centralDisk;
	uint16_t recordNum;
	uint16_t totalNum;
	uint32_t size;
	uint32_t offset;
	uint16_t commentLength;
};

struct PackFileEntry
{
	uint32_t magic;
	uint16_t version;
	uint16_t minVersion;
	uint16_t flags;
	uint16_t compression;
	uint16_t modifyTime;
	uint16_t modifyDate;
	uint32_t crc;
	uint32_t compressedSize;
	uint32_t uncompressedSize;
	uint16_t nameLength;
	uint16_t extraLength;
	uint16_t commentLength;
	uint16_t disk;
	uint16_t internalAttributes;
	uint32_t externalAttributes;
	uint32_t fileOffset;
};

struct PackFileHeader
{
	uint32_t magic;
	uint16_t version;
	uint16_t flags;
	uint16_t compression;
	uint16_t modifyTime;
	uint16_t modifyDate;
	uint32_t crc;
	uint32_t compressedSize;
	uint32_t uncompressedSize;
	uint16_t nameLength;
	uint16_t extraLength;
};
#pragma pack(pop)

enum Compression : uint16_t
{
	NoCompression = 0,
	Deflate = 8,
	Deflate64 = 9
};

enum FileAttribute : uint32_t
{
	pack_directory = 16,
	pack_file = 32
};

Package::Package(const std::string& fname)
: m_name(fname)
{
    FILE* file;

	//Open file
	errno_t error = fopen_s(&file, fname.c_str(), "rb");

	if (error)
	{
		std::cout << "Can't open file " << fname << std::endl;
		return;
	}

	long offset;
	uint32_t signature;

	constexpr long maxoffset = 0xFFFF + sizeof(PackEnd);

	for (offset = 4; offset < maxoffset; offset++)
	{
		fseek(file, -offset, SEEK_END);
		fread(&signature, sizeof(uint32_t), 1, file);

		if (signature == 0x06054B50) break;
	}

	if (offset >= maxoffset) return;

	fseek(file, -offset, SEEK_END);

	PackEnd dirEnd;
	fread(&dirEnd, sizeof(PackEnd), 1, file);

	fseek(file, dirEnd.offset, SEEK_SET);

	for (size_t i = 0; i < dirEnd.totalNum; i++)
	{
		PackFileEntry entry;
		fread(&entry, sizeof(PackFileEntry), 1, file);

		if (entry.externalAttributes & pack_directory)
		{
			fseek(file, entry.nameLength + entry.extraLength + entry.commentLength, SEEK_CUR);
			continue;
		}

		std::string name;
		name.resize(entry.nameLength);

		fread(name.data(), 1, entry.nameLength, file);

		size_t id = m_entries.size();
		m_entries.emplace_back(entry.fileOffset, entry.compressedSize, entry.uncompressedSize);
		m_files[name] = id;

		fseek(file, entry.extraLength + entry.commentLength, SEEK_CUR);
	}

	fclose(file);
}

Package::FileId Package::find(const std::string& path) const
{
	auto it = m_files.find(path);
	return it == m_files.end() ? InvalidFileId : it->second;
}

MemoryFile* Package::open(FileId id)
{
	if (!m_fileMapping)
	{
		m_fileMapping.open(m_name);
		m_mapping = reinterpret_cast<const uint8_t*>(m_fileMapping.map());
	}

	const PackFileHeader* header = reinterpret_cast<const PackFileHeader*>(m_mapping + m_entries[id].offset);

	uint8_t* inbuffer = (uint8_t*)header + sizeof(PackFileHeader) + header->nameLength + header->extraLength;
	MemoryFile* memfile = nullptr;

	if (header->compression == NoCompression)
		memfile = new MemoryFile(inbuffer, header->uncompressedSize);
	else if (header->compression == Deflate)
	{
		memfile = new MemoryFile(header->uncompressedSize);

		z_stream stream;

		int level = 1;

		stream.zalloc = Z_NULL;
		stream.zfree = Z_NULL;
		stream.opaque = Z_NULL;

		int ret = inflateInit2(&stream, -MAX_WBITS);

		if (ret != Z_OK) return nullptr;

		stream.avail_in = header->compressedSize;
		stream.next_in = (uint8_t*)inbuffer;
		stream.avail_out = header->uncompressedSize;
		stream.next_out = memfile->address();

		ret = inflate(&stream, Z_NO_FLUSH);

		if (ret == Z_STREAM_ERROR)
			return nullptr;

		inflateEnd(&stream);
	}

	return memfile;
}