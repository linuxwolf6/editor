#pragma once

#include <cstdint>
#include <filesystem>

namespace lwlib
{
bool WriteTrueColorPng(const std::filesystem::path &filename,
                       const uint8_t *rgbData,
                       int width,
                       int height,
                       int pitch);
}
