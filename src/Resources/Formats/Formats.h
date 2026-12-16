#pragma once

#include <string>
#include <memory>

class Image;
class Sound;

class ResourceFile;

Image* LoadBmp(ResourceFile& file);
Image* LoadTga(ResourceFile& file);
Image* LoadPng(ResourceFile& file);
Image* LoadDds(ResourceFile& file);
Sound* LoadWav(ResourceFile& file);