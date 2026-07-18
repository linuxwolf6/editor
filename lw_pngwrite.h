#pragma once

#include <cstdint>
#include <filesystem>

namespace lwlib
{
bool WriteTrueColorPng(const std::filesystem::path &filename,
                       const uint8_t *data,
                       int width,
                       int height,
                       int pitch,
                       int channels = 3);
}
