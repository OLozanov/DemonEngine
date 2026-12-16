#include "bmp.h"

#include "Resources/Image.h"
#include "Resources/ResourceFile.h"
#include <iostream>

#include <algorithm>
#include <memory>

#undef min

Image* LoadBmp(ResourceFile& file)
{
	BmpFileHeader fileHeader;
	BmpInfoHeader infoHeader;

	file.read(&fileHeader, sizeof(BmpFileHeader), 1);
	if (fileHeader.type != 0x4d42)
	{
		std::cout << "LoadBMP: incorrect header type" << std::endl;
		return nullptr;
	}

	size_t infoSz = fileHeader.offBits - sizeof(BmpFileHeader);

	file.read(&infoHeader, std::min(infoSz, sizeof(BmpInfoHeader)), 1);

	if (infoSz > sizeof(BmpInfoHeader)) file.move(fileHeader.offBits);

	if (infoHeader.bitCount != 32 && infoHeader.bitCount != 24)
		return nullptr;

	if (infoHeader.compression != BmpCompression::RGB && 
		infoHeader.compression != BmpCompression::BITFIELDS)
		return nullptr;

	Image* image = new Image;

	image->width = infoHeader.width;
	image->height = infoHeader.height;
	image->depth = 0;

	image->mipmaps = log2(std::min(infoHeader.width, infoHeader.height));
	image->faces = 1;

	image->format = infoHeader.bitCount == 32 ? FORMAT_B8G8R8A8_UNORM : FORMAT_B8G8R8X8_UNORM;
	image->elemsz = 4;

	image->data = new uint8_t*[image->mipmaps];
	image->size = new long[image->mipmaps];

	size_t size = infoHeader.width * infoHeader.height * sizeof(uint32_t);

	image->data[0] = new uint8_t[size];
	image->size[0] = size;

	// For BMP Y goes from bottom up, while conventionally from top down
	if (infoHeader.bitCount == 32)
	{
		for (size_t i = 0; i < infoHeader.height; i++)
		{
			size_t offset = (infoHeader.height - i - 1) * infoHeader.width * 4;
			file.read(image->data[0] + offset, 4, infoHeader.width);
		}
	}
	else
	{
		for (size_t k = 0; k < infoHeader.height; k++)
			for (size_t i = 0; i < infoHeader.width; i++)
			{
				size_t offset = ((infoHeader.height - k - 1) * infoHeader.width + i) * 4;

				file.read(image->data[0] + offset, 3, 1);
			}
	}

	BuildMipMaps(image);

	return image;
}