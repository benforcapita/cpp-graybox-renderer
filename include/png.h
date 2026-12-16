#pragma once

#include "raster.h"

#include <filesystem>

using Bytes=std::vector<uint8_t>;
Bytes png(const Image& image);
void save(const std::filesystem::path& path,const void* data,size_t size);
void prepare(const std::filesystem::path& path,bool force);
std::filesystem::path versionDir(const std::string& name);
std::string padded(int n,int digits);
