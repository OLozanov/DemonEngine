#include "tga.h"
#include "Formats.h"
#include "Resources/Image.h"
#include "Resources/ResourceFile.h"

#include "stdio.h"
#include "string.h"

#include <iostream>

Image* LoadTga(ResourceFile& file)
{
    Image* img = nullptr;

    TgaHeader header;

    file.read(&header, sizeof(TgaHeader), 1);

    if (header.dataType == TgaDataType::Rgb)
    {
        if (header.bitsPerPixel != 32 && header.bitsPerPixel != 24)
            return nullptr;

        img = new Image;

        img->width = header.width;
        img->height = header.height;
        img->depth = 0;

        img->mipmaps = 1;
        img->faces = 1;

        img->elemsz = 4;

        if (header.bitsPerPixel == 24)
            img->format = FORMAT_B8G8R8X8_UNORM;

        if (header.bitsPerPixel == 32)
            img->format = FORMAT_B8G8R8A8_UNORM;

        size_t size = img->width * img->height * 4;

        img->data = new uint8_t*[1];
        img->size = new long[1];

        img->data[0] = new uint8_t[size];

        if (header.idLength) file.move(header.idLength, ResourceFile::Cur);

        bool invertY = (header.imageDescriptor & TopToBottom) == 0;

        if (invertY)
        {
            if (header.bitsPerPixel == 32)
            {
                for (size_t i = 0; i < header.height; i++)
                {
                    size_t offset = (header.height - i - 1) * header.width * 4;
                    file.read(img->data[0] + offset, 4, header.width);
                }
            }
            else
            {
                for (size_t k = 0; k < header.height; k++)
                    for (size_t i = 0; i < header.width; i++)
                    {
                        size_t offset = ((header.height - k - 1) * header.width + i) * 4;

                        file.read(img->data[0] + offset, 3, 1);
                    }
            }
        }
        else
        {
            if (header.bitsPerPixel == 32)
                file.read(img->data[0], 1, size);
            else
                for (size_t i = 0; i < header.width * header.height; i++) file.read(img->data[0] + i * 4, 3, 1);
        }
    }

    return img;
}