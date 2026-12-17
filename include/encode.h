#pragma once

#include "png.h"

#include <functional>

std::string ffmpegVersion();
bool hasEncoder();
void encode(const std::filesystem::path& frames,int first,int count,int fps,
            const std::filesystem::path& output,bool force);
void streamVideo(const Settings& s,int first,int last,const std::filesystem::path& output,
                 bool force,const std::function<Image(int)>& produce);
void sheet(Scene scene,const Timeline& t,Style style,const std::string& out,bool force);
