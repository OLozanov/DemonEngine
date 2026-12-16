#include "png.h"
#include "Formats.h"
#include "Resources/Image.h"
#include "Resources/ResourceFile.h"

#undef min

static void ReadFile(png_structp png_ptr, png_bytep out, png_size_t length) 
{
	ResourceFile* file = (ResourceFile*)png_get_io_ptr(png_ptr);

	file->read(out, 1, length);
}

Image* LoadPng(ResourceFile& file)
{
	png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
	if (!png) return nullptr;

	png_infop info = png_create_info_struct(png);
	if (!info) return nullptr;

	if (setjmp(png_jmpbuf(png))) return nullptr;

	png_set_read_fn(png, &file, ReadFile);
	png_read_info(png, info);

	Image* image = new Image();

	image->width = png_get_image_width(png, info);
	image->height = png_get_image_height(png, info);
	png_byte colortype = png_get_color_type(png, info);
	png_byte bitdepth = png_get_bit_depth(png, info);

	image->mipmaps = 1;
	image->faces = 1;
	image->elemsz = 4;

	bool alpha = true;

	// These color_type don't have an alpha channel then fill it with 0xff.
	if (colortype == PNG_COLOR_TYPE_RGB ||
		colortype == PNG_COLOR_TYPE_PALETTE)
	{
		png_set_filler(png, 0xFF, PNG_FILLER_AFTER);
		alpha = false;
	}

	if (colortype == PNG_COLOR_TYPE_GRAY)
		alpha = false;

	if (colortype == PNG_COLOR_TYPE_GRAY_ALPHA)
		png_set_gray_to_rgb(png);

	if (colortype == PNG_COLOR_TYPE_PALETTE)
	{
		png_set_palette_to_rgb(png);
		image->format = FORMAT_R8G8B8A8_UNORM;
		image->elemsz = 4;
	}
	else if (colortype == PNG_COLOR_TYPE_GRAY)
	{
		if (bitdepth < 8)
		{
			png_set_expand_gray_1_2_4_to_8(png);
			image->format = FORMAT_R8_UNORM;
			image->elemsz = 1;
		}
		else if (bitdepth == 8)
		{
			image->format = FORMAT_R8_UNORM;
			image->elemsz = 1;
		}
		else
		{
			image->format = FORMAT_R16_UNORM;
			image->elemsz = 2;
			png_set_swap(png);
		}
	} 
	else
	{
		image->format = FORMAT_R8G8B8A8_UNORM;
		image->elemsz = 4;
	}

	if (png_get_valid(png, info, PNG_INFO_tRNS))
		png_set_tRNS_to_alpha(png);

	png_read_update_info(png, info);

	image->mipmaps = log2(std::min(image->width, image->height));

	size_t size = image->width * image->height * image->elemsz;

	image->data = new uint8_t*[image->mipmaps];
	image->size = new long[image->mipmaps];

	image->data[0] = new uint8_t[size];
	image->size[0] = size;

	// Read image
	png_bytep* rows = new png_bytep[image->height];

	for (uint32_t y = 0; y < image->height; y++) 
	{
		rows[y] = (png_byte*)image->data[0] + png_get_rowbytes(png, info) * y;
	}

	png_read_image(png, rows);

	png_destroy_read_struct(&png, &info, NULL);
	delete [] rows;

	BuildMipMaps(image);

    return image;
}