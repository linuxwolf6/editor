#include "wl_walltileconfig.h"

#include <cstdio>
#include <algorithm>
#include <fstream>
#include <vector>

#include <nlohmann/json.hpp>
using namespace TileShooterExport;

namespace
{
using json = nlohmann::ordered_json;

template <typename TMap>
static std::vector<std::pair<typename TMap::key_type, typename TMap::mapped_type>>
sortedEntries(const TMap &values)
{
    std::vector<std::pair<typename TMap::key_type, typename TMap::mapped_type>> entries;
    entries.reserve(values.size());
    for (const auto &entry : values)
    {
        entries.emplace_back(entry.first, entry.second);
    }
    std::sort(entries.begin(), entries.end(),
              [](const std::pair<typename TMap::key_type, typename TMap::mapped_type> &lhs,
                 const std::pair<typename TMap::key_type, typename TMap::mapped_type> &rhs) {
                  return lhs.first < rhs.first;
              });
    return entries;
}

static void addTextureField(json &obj, const char *name, const std::string &value)
{
    if (!value.empty())
    {
        obj[name] = value;
    }
}

static json wallTileJson(const WallTileTextures &textures, bool doorTile)
{
    json obj = json::object();
    addTextureField(obj, "all", textures.all);
    addTextureField(obj, "horizontal", textures.horizontal);
    addTextureField(obj, "vertical", textures.vertical);
    addTextureField(obj, "east", textures.east);
    addTextureField(obj, "west", textures.west);
    addTextureField(obj, "south", textures.south);
    addTextureField(obj, "north", textures.north);
    if (doorTile)
    {
        obj["isVerticalDoor"] = textures.isVerticalDoor;
    }
    return obj;
}

static json floorTileJson(const FloorTileTextures &textures)
{
    json obj = json::object();
    addTextureField(obj, "all", textures.all);
    addTextureField(obj, "up", textures.up);
    addTextureField(obj, "down", textures.down);
    return obj;
}
}

bool WallTileConfig::saveConfig(const std::string &filename)
{
    json root = json::object();

    json textureNames = json::object();
    for (int i = 0; i < texturePageCount; ++i)
    {
        char key[16];
        char value[16];
        snprintf(key, sizeof(key), "wall%03d", i + 1);
        snprintf(value, sizeof(value), "%d.png", i + 1);
        textureNames[key] = value;
    }
    root["texture_names"] = textureNames;

    json wallTilesJson = json::object();
    for (const auto &entry : sortedEntries(wallTiles))
    {
        wallTilesJson[std::to_string(entry.first)] = wallTileJson(entry.second, false);
    }
    root["wall_tiles"] = wallTilesJson;

    json doorTilesJson = json::object();
    for (const auto &entry : sortedEntries(doorTiles))
    {
        doorTilesJson[std::to_string(entry.first)] = wallTileJson(entry.second, true);
    }
    root["door_tiles"] = doorTilesJson;

    json doorSideTilesJson = json::object();
    for (const auto &entry : sortedEntries(doorSideTiles))
    {
        doorSideTilesJson[std::to_string(entry.first)] = wallTileJson(entry.second, false);
    }
    root["doorside_tiles"] = doorSideTilesJson;

    json floorTilesJson = json::object();
    for (const auto &entry : sortedEntries(floorTiles))
    {
        floorTilesJson[std::to_string(entry.first)] = floorTileJson(entry.second);
    }
    root["floor_tiles"] = floorTilesJson;

    // shading_parameters
    json shadingParams = json::object();
    {
        json normal = json::object();
        normal["fallOff"] = 12.0;
        normal["intensity"] = 1.0;
        shadingParams["SHADING_NORMAL"] = normal;

        json dark = json::object();
        dark["fallOff"] = 64.0;
        dark["intensity"] = 0.6;
        shadingParams["SHADING_DARK"] = dark;

        json none = json::object();
        none["fallOff"] = 0.0;
        none["intensity"] = 1.5;
        shadingParams["SHADING_NONE"] = none;
    }
    root["shading_parameters"] = shadingParams;

    // sprite_map
    json spriteMap = json::object();
    json spriteOrdered = json::array();
    for (size_t i = 0; i < spriteNames.size(); ++i)
    {
        json entry = json::object();
        entry["name"] = spriteNames[i];
        char texBuf[16];
        snprintf(texBuf, sizeof(texBuf), "wall%03d", PMSpriteStart + (int)i);
        entry["texture"] = texBuf;
        spriteOrdered.push_back(entry);
    }
    spriteMap["ordered"] = spriteOrdered;
    root["sprite_map"] = spriteMap;

    std::ofstream fs(filename.c_str(), std::ios::binary | std::ios::trunc);
    if (!fs.is_open())
    {
        return false;
    }

    fs << root.dump(4) << "\n";
    return true;
}
