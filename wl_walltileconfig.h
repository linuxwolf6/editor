#pragma once

#include <filesystem>
#include <GL/gl.h>
#include <GL/glu.h>
#include <string>
#include <unordered_map>
#include <vector>

namespace TileShooterExport
{
struct WallTileTextures
{
    std::string all;
    std::string horizontal;
    std::string vertical;
    std::string east;
    std::string west;
    std::string south;
    std::string north;
    bool isVerticalDoor = false;
    float width = 1.0;
    float height = 1.0;
};

struct FloorTileTextures
{
    std::string all;
    std::string up;
    std::string down;
};

class WallTileConfig {
public:
    // writes out the JSON file
    bool saveConfig(const std::string& filename);

    int texturePageCount = 0;
    int PMSpriteStart = 0;
    std::unordered_map<int, WallTileTextures> wallTiles;
    std::unordered_map<int, FloorTileTextures> floorTiles;
    std::unordered_map<int, WallTileTextures> doorTiles;
    std::unordered_map<int, WallTileTextures> doorSideTiles;
    std::vector<std::string> spriteNames;
};
}  // namespace TileShooterExport
