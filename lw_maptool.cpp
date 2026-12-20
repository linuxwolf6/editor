/*************************************************************************
** Wolf3D Legacy
** Copyright (C) 2012 by LinuxWolf - Team RayCAST
**
** This program is free software; you can redistribute it and/or
** modify it under the terms of the GNU General Public License
** as published by the Free Software Foundation; either version 2
** of the License, or (at your option) any later version.
**
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**************************************************************************
** LinuxWolf Library for Wolf3D Legacy
*************************************************************************/

#include <sys/types.h>

#include <atomic>
#include <algorithm>
#include <filesystem>
#include <functional>
#include <fstream>
#include <cstdio>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <type_traits>
#include <regex>
#include <set>
#include <vector>

#include <nlohmann/json.hpp>

#include "lw_misc.h"
#include "lw_picker.h"
#include "lw_vec.h"
#include "wl_ed.h"
#if defined _WIN32
#include <io.h>
#else
#include <sys/uio.h>
#include <unistd.h>
#endif
#include "lw_agent.h"
#include "lw_command.h"
#include "lw_imgui.h"
#include "lw_session.h"
#include "lw_maptool.h"
#include "lw_pngwrite.h"
#include "lw_nbmap.h"
#include "lw_timer.h"
#include "wl_walltileconfig.h"
#include "wl_def.h"
#ifdef USE_IMGUI
#include <imgui.h>
#endif
using namespace lwlib;

static bool MapTool_AltKeyDown(lwlib_Keys_t keys)
{
#ifdef USE_IMGUI
    return (ImGui::GetIO().KeyMods & ImGuiMod_Alt) != 0 ||
           ImGui::IsKeyDown(ImGuiKey_LeftAlt) || ImGui::IsKeyDown(ImGuiKey_RightAlt) ||
           (SDL_GetModState() & KMOD_ALT) != 0;
#else
    return lwlib_Keys_CheckDown(keys, "alt");
#endif
}

#ifdef USE_IMGUI
static void MapTool_ImguiCommandButton(const char *label, lwlib::Command *command)
{
    const std::string buttonLabel = command->labelWithHotkey(label);
    if (ImGui::Button(buttonLabel.c_str(), ImVec2(-1.0f, 0.0f)))
    {
        command->trigger();
    }
    Imgui::commandTooltip(*command);
}

static void MapTool_ImguiCommandBindingButton(
    const char *label, lwlib::Command *command,
    lwlib::Command *&leftClickCommand, const char *&leftClickCommandName,
    lwlib::Command *&rightClickCommand, const char *&rightClickCommandName)
{
    const std::string buttonLabel = command->labelWithHotkey(label);
    const bool isBound = leftClickCommand == command || rightClickCommand == command;
    if (isBound)
    {
        const ImVec4 boundColor = ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
        ImGui::PushStyleColor(ImGuiCol_Button, boundColor);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, boundColor);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, boundColor);
    }
    ImGui::Button(buttonLabel.c_str(), ImVec2(-1.0f, 0.0f));
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
    {
        leftClickCommand = command;
        leftClickCommandName = label;
    }
    if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
    {
        rightClickCommand = command;
        rightClickCommandName = label;
    }
    if (isBound)
    {
        ImGui::PopStyleColor(3);
    }
    if (ImGui::IsItemHovered())
    {
        ImGui::SetTooltip("Left click binds map left clicks; right click binds map right clicks.\n%s",
                           command->inputHint().c_str());
    }
}

static void MapTool_ImguiCommandGroup(
    const char *label,
    const std::vector<std::pair<const char *, lwlib::Command *>> &commands,
    bool defaultOpen = false)
{
    const ImGuiTreeNodeFlags flags = defaultOpen ? ImGuiTreeNodeFlags_DefaultOpen : 0;
    if (!ImGui::CollapsingHeader(label, flags))
    {
        return;
    }

    ImGui::PushID(label);
    if (ImGui::BeginTable("commands", 2, ImGuiTableFlags_SizingStretchSame))
    {
        for (const auto &entry : commands)
        {
            ImGui::TableNextColumn();
            MapTool_ImguiCommandButton(entry.first, entry.second);
        }
        ImGui::EndTable();
    }
    ImGui::PopID();
}
#endif

// #define LWLIB_MAPTOOL_EDITORID "LWMTv1.0"
#define LWLIB_MAPTOOL_EDITORID \
    "CE1.27:3P:FF:Mapfile was edited with ChaosEdit (www.chaos-software.de.vu)"
#define LWLIB_MAPTOOL_RED 4
#define LWLIB_MAPTOOL_ORANGE 6
#define LWLIB_MAPTOOL_BLUE 7
#define LWLIB_MAPTOOL_WHITE 8
#define LWLIB_MAPTOOL_OTHER 9
#define LWLIB_MAPTOOL_GOLD 14

#define PLANESPOT(x, y, plane) plane[(y) * MAPSIZE + (x)]

#ifdef MAPSPOT
#undef MAPSPOT
#endif
#define MAPSPOT(x, y, plane) map->planes[plane][(y) * MAPSIZE + (x)]
#define MAPHEIGHT(x, y, floor) GetMapHeight(map, lwlib::vec2i(x, y), floor)
#define CURMAPSPOT(plane) MAPSPOT(lwlib_X(priv.tilePos), lwlib_Y(priv.tilePos), plane)
#define CURMAPHEIGHT(floor) GetMapHeight(map, priv.tilePos, floor)
#define CURMAPSPOT_ISSOLID() MAPSPOT_ISSOLID(lwlib_X(priv.tilePos), lwlib_Y(priv.tilePos))

#ifdef USE_FLOORCEILINGTEX
#define FLOORSPOT(x, y) MAPSPOT(x, y, 2)
#define CURFLOORSPOT() CURMAPSPOT(2)
#else
#define FLOORSPOT(x, y) map->floorplane[(y) * MAPSIZE + (x)]
#define CURFLOORSPOT() FLOORSPOT(lwlib_X(priv.tilePos), lwlib_Y(priv.tilePos))
#endif
#define LIGHTSPOT(x, y) map->lightplane[(y) * MAPSIZE + (x)]
#define CURLIGHTSPOT() LIGHTSPOT(lwlib_X(priv.tilePos), lwlib_Y(priv.tilePos))

#define MAPSPOT_ISDOOR(x, y)                                  \
    (TILEINMAP(x, y) && MAPSPOT(x, y, 0) >= DOORTILE_FIRST && \
     MAPSPOT(x, y, 0) <= DOORTILE_LAST)

#ifdef SDL_TRUE_COLOR
#define BOX_USE_LINES false
#else
#define BOX_USE_LINES true
#endif

static constexpr int MapTool_MessageQueueMaxItems = 5;
static constexpr int MapTool_MessageQueueDurationMs = 3000;

enum class MapTool_SingleMapReadResult
{
    Success,
    OpenFailed,
    Unsupported,
    Invalid,
};

static MapTool_SingleMapReadResult MapTool_ReadSingleMapFile(
    const std::filesystem::path &path, MapTool_Map_t &loadedMap,
    MapTool_FileFormat::e *loadedFileFormat = nullptr)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        return MapTool_SingleMapReadResult::OpenFailed;
    }

    loadedMap = {};
    char signature[32] = {};
    file.read(signature, sizeof(signature));
    const std::streamsize bytesRead = file.gcount();
    file.clear();
    file.seekg(0);

    MapTool_FileFormat::e fileFormat;
    if (bytesRead >= 3 && std::memcmp(signature, "CEv", 3) == 0)
    {
        char fileHeader[5];
        uint16_t width;
        uint16_t height;
        char reserved;
        file.seekg(8);
        file.read(fileHeader, sizeof(fileHeader));
        file.read(reinterpret_cast<char *>(&width), sizeof(width));
        file.read(reinterpret_cast<char *>(&height), sizeof(height));
        file.read(&reserved, sizeof(reserved));
        file.read(loadedMap.name, sizeof(loadedMap.name));
        file.read(reinterpret_cast<char *>(loadedMap.planes), sizeof(loadedMap.planes));
        file.read(reinterpret_cast<char *>(loadedMap.floorplane), sizeof(loadedMap.floorplane));

        uint8_t packedLight[MapTool_Const::MapArea * 2];
        file.read(reinterpret_cast<char *>(packedLight), sizeof(packedLight));
        if (!file || width == 0 || height == 0 || width > MapTool_Const::MapSize ||
            height > MapTool_Const::MapSize)
        {
            return MapTool_SingleMapReadResult::Invalid;
        }

        loadedMap.width = width;
        loadedMap.height = height;
        loadedMap.skyTexture = MapTool_SkyboxId::NONE;
        for (int tile = 0; tile < MapTool_Const::MapArea; ++tile)
        {
            for (int component = 0; component < MapTool_LightTileComponent::Max; ++component)
            {
                const uint8_t packed = packedLight[tile * 2 + component];
                loadedMap.lightplane[tile][component].first = packed & 0x0f;
                loadedMap.lightplane[tile][component].second = (packed >> 4) & 0x0f;
            }
        }
        fileFormat = MapTool_FileFormat::CE;
    }
    else if (bytesRead == sizeof(signature) && std::memcmp(signature, "MAP", 3) == 0)
    {
        file.seekg(sizeof(signature));
        file.read(reinterpret_cast<char *>(&loadedMap), sizeof(loadedMap));
        if (!file || loadedMap.width == 0 || loadedMap.height == 0 ||
            loadedMap.width > MapTool_Const::MapSize ||
            loadedMap.height > MapTool_Const::MapSize)
        {
            return MapTool_SingleMapReadResult::Invalid;
        }
        fileFormat = MapTool_FileFormat::Raw;
    }
    else
    {
        return MapTool_SingleMapReadResult::Unsupported;
    }

    if (loadedFileFormat != nullptr)
    {
        *loadedFileFormat = fileFormat;
    }
    return MapTool_SingleMapReadResult::Success;
}

namespace
{
constexpr const char *TILESET_PREFIX = "tileset-";
constexpr std::size_t TILESET_PREFIX_LEN = 8;

bool IsTilesetMapName(const std::string &rawFileName)
{
    return rawFileName.compare(0, TILESET_PREFIX_LEN, TILESET_PREFIX) == 0;
}

bool IsValidTilesetDimensions(Point2i dims)
{
    return dims.v[0] > 0 && dims.v[0] <= MapTool_Const::TilesetStride && dims.v[1] > 0 &&
           dims.v[1] <= MapTool_Const::TilesetMaxSize / MapTool_Const::TilesetStride;
}

bool ParseTilesetDimensions(const std::string &rawFileName, bool hasTilesetPrefix,
                            Point2i &dims)
{
    if (!hasTilesetPrefix)
    {
        return false;
    }

    int tileset_w = 0;
    int tileset_h = 0;
    if (std::sscanf(rawFileName.c_str() + TILESET_PREFIX_LEN, "%dx%d", &tileset_w,
                    &tileset_h) != 2)
    {
        return false;
    }

    const auto parsed_dims = vec2i(tileset_w, tileset_h);
    if (!IsValidTilesetDimensions(parsed_dims))
    {
        return false;
    }

    dims = parsed_dims;
    return true;
}

std::string ShellQuote(const std::string &value)
{
    std::string result("'");
    for (const char c : value)
    {
        result += (c == '\'') ? "'\\''" : std::string(1, c);
    }
    result += "'";
    return result;
}
}  // namespace

static void TruncSxW(int &sx, int &w)
{
    if (sx + w <= 0)
    {
        w = 0;
        return;
    }
    if (sx >= MAPSIZE)
    {
        w = 0;
        return;
    }
    if (sx + w > MAPSIZE)
    {
        w = MAPSIZE - sx;
    }
    if (sx < 0)
    {
        w += sx;
        sx = 0;
    }
}
#define TRUNC_SX_W TruncSxW

template <typename T >
void CA_CopyPlane(
    T dst[maparea], int dx, int dy, T src[maparea], int sx, int sy, int w, int h)
{
    int x, y;

    TRUNC_SX_W(sx, w);
    TRUNC_SX_W(sy, h);
    TRUNC_SX_W(dx, w);
    TRUNC_SX_W(dy, h);

    for (x = 0; x < w; x++)
    {
        for (y = 0; y < h; y++)
        {
            dst[(dy + y) * MAPSIZE + (dx + x)] = src[(sy + y) * MAPSIZE + (sx + x)];
        }
    }
}

template <typename T>
void CA_CopyPlaneCpt(T dst[maparea], int dx, int dy, T src[maparea], int sx, int sy, int w,
                     int h, int cpt)
{
    int x, y;

    TRUNC_SX_W(sx, w);
    TRUNC_SX_W(sy, h);
    TRUNC_SX_W(dx, w);
    TRUNC_SX_W(dy, h);

    for (x = 0; x < w; x++)
    {
        for (y = 0; y < h; y++)
        {
            dst[(dy + y) * MAPSIZE + (dx + x)].at(cpt) =
                src[(sy + y) * MAPSIZE + (sx + x)].at(cpt);
        }
    }
}

template< typename T>
void CA_CopyPlanes(T dst[MAPPLANES][maparea], int dx, int dy,
    T src[MAPPLANES][maparea], int sx, int sy, int w, int h)
{
    int i;
    int x, y;

    TRUNC_SX_W(sx, w);
    TRUNC_SX_W(sy, h);
    TRUNC_SX_W(dx, w);
    TRUNC_SX_W(dy, h);

    for (x = 0; x < w; x++)
    {
        for (y = 0; y < h; y++)
        {
            for (i = 0; i < MAPPLANES; i++)
            {
                dst[i][(dy + y) * MAPSIZE + (dx + x)] = 
                    src[i][(sy + y) * MAPSIZE + (sx + x)];
            }
        }
    }
}

template< typename T>
void CA_FlipXyPlanes(T dst[MAPPLANES][maparea], int w, int h)
{
    int i;
    int x, y;
    const int dims[2] = {w, h};
    const int xi = (w > h ? 0 : 1);

    for (x = 0; x < dims[xi]; x++)
    {
        for (y = 0; y < x; y++)
        {
            for (i = 0; i < MAPPLANES; i++)
                std::swap(dst[i][y * MAPSIZE + x], dst[i][x * MAPSIZE + y]);
        }
    }
}

template< typename T>
void CA_FlipXyPlane(T dst[maparea], int w, int h)
{
    int x, y;
    const int dims[2] = {w, h};
    const int xi = (w > h ? 0 : 1);

    for (x = 0; x < dims[xi]; x++)
    {
        for (y = 0; y < x; y++)
        {
            std::swap(dst[y * MAPSIZE + x], dst[x * MAPSIZE + y]);
        }
    }
}

template <typename TMap>
int &GetMapHeight(TMap *map, lwlib::Point2i tilePos, bool floor)
{
    if (!TILEINMAP(tilePos.v[0], tilePos.v[1]))
    {
        static int dummy_height = 0;
        return dummy_height;
    }
    const auto floor_or_ceil =
        (floor ? MapTool_Map_t::CHeightPair::FLOOR : MapTool_Map_t::CHeightPair::CEIL);
    return map->heightPlane[tilePos.v[1] * MAPSIZE + tilePos.v[0]].v[floor_or_ceil];
}

template <typename TMapDst, typename TMapSrc>
void CopyMapHeights(TMapDst *dst, int dx, int dy, TMapSrc *src, int sx, int sy, int w, int h)
{
    int x, y;

    auto trunc_sx_w = [](auto &sx, auto &w) {
        if (sx + w <= 0 || sx >= MAPSIZE)
        {
            return false;
        }
        if (sx + w > MAPSIZE)
        {
            w = MAPSIZE - sx;
        }
        if (sx < 0)
        {
            w += sx;
            sx = 0;
        }
        return true;
    };

    const bool early_return =
        !trunc_sx_w(sx, w) || !trunc_sx_w(sy, h) || !trunc_sx_w(dx, w) || !trunc_sx_w(dy, h);
    if (early_return)
    {
        return;
    }

    for (x = 0; x < w; x++)
    {
        for (y = 0; y < h; y++)
        {
            for (int i = 0; i < 2; ++i)
            {
                const bool floor = (i == 0);
                GetMapHeight(dst, vec2i(dx + x, dy + y), floor) =
                    GetMapHeight(src, vec2i(sx + x, sy + y), floor);
            }
        }
    }
}

template <typename TMap>
void FlipXyMapHeights(TMap *dst, int w, int h)
{
    int x, y;
    const int dims[2] = {w, h};
    const int xi = (w > h ? 0 : 1);

    for (x = 0; x < dims[xi]; x++)
    {
        for (y = 0; y < x; y++)
        {
            for (int i = 0; i < 2; i++)
            {
                const bool floor = (i == 0);
                std::swap(GetMapHeight(dst, vec2i(x, y), floor),
                          GetMapHeight(dst, vec2i(y, x), floor));
            }
        }
    }
}

template< typename T >
void FlipXPlanes(T dst[MAPPLANES][maparea], int w, int h)
{
    int i;
    int x, y;

    for (x = 0; x < w / 2; x++)
    {
        for (y = 0; y < h; y++)
        {
            for (i = 0; i < MAPPLANES; i++)
                std::swap(dst[i][y * MAPSIZE + x], dst[i][y * MAPSIZE + (w - x - 1)]);
        }
    }
}

template< typename T >
void FlipXPlane(T dst[maparea], int w, int h)
{
    int x, y;

    for (x = 0; x < w / 2; x++)
    {
        for (y = 0; y < h; y++)
        {
            std::swap(dst[y * MAPSIZE + x], dst[y * MAPSIZE + (w - x - 1)]);
        }
    }
}

template <typename TMap>
void FlipXMapHeights(TMap *dst, int w, int h)
{
    int x, y;

    for (x = 0; x < w/2; x++)
    {
        for (y = 0; y < h; y++)
        {
            for (int i = 0; i < 2; i++)
            {
                const bool floor = (i == 0);
                std::swap(GetMapHeight(dst, vec2i(x, y), floor),
                          GetMapHeight(dst, vec2i(w - x - 1, y), floor));
            }
        }
    }
}

template <typename T>
void FlipYPlanes(T dst[MAPPLANES][maparea], int w, int h)
{
    int i;
    int x, y;

    for (x = 0; x < w; x++)
    {
        for (y = 0; y < h / 2; y++)
        {
            for (i = 0; i < MAPPLANES; i++)
                std::swap(dst[i][y * MAPSIZE + x], dst[i][(h - y - 1) * MAPSIZE + x]);
        }
    }
}

template <typename T>
void FlipYPlane(T dst[maparea], int w, int h)
{
    int x, y;

    for (x = 0; x < w; x++)
    {
        for (y = 0; y < h / 2; y++)
        {
            std::swap(dst[y * MAPSIZE + x], dst[(h - y - 1) * MAPSIZE + x]);
        }
    }
}

template <typename TMap>
void FlipYMapHeights(TMap *dst, int w, int h)
{
    int x, y;

    for (x = 0; x < w; x++)
    {
        for (y = 0; y < h/2; y++)
        {
            for (int i = 0; i < 2; i++)
            {
                const bool floor = (i == 0);
                std::swap(GetMapHeight(dst, vec2i(x, y), floor),
                          GetMapHeight(dst, vec2i(x, h - y - 1), floor));
            }
        }
    }
}

template <typename T>
T FixUpFloorCeil(Point2i tilePos, const word tileplane[MapTool_Const::MapArea],
                 const T floorplane[MapTool_Const::MapArea])
{
    int i;
    T maxfloorceil = T{};
    int dxdy[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, -1}, {-1, 1}, {1, -1}};
    int x0, y0;

    vec2_get(tilePos, x0, y0);
    if (!TILEINMAP(x0, y0)) return T{};

    for (i = 0; i < 8; i++)
    {
        const int x = x0 + dxdy[i][0];
        const int y = y0 + dxdy[i][1];
        if (TILEINMAP(x, y) && PLANESPOT(x, y, tileplane) >= DOORTILE_FIRST &&
            PLANESPOT(x, y, tileplane) < AREATILE + NUMAREAS &&
            PLANESPOT(x, y, floorplane) > maxfloorceil)
        {
            maxfloorceil = PLANESPOT(x, y, floorplane);
            break;
        }
    }

    return maxfloorceil;
}

// Do not undefine this.
#define PANVIEW_MAP_BOUNDARY

struct CCorner
{
    int x{}, y{};
    constexpr CCorner(int x0, int y0) : x(x0), y(y0) {}
};
// The order of entries matters.
static constexpr std::array<CCorner, 8> CORNERS = {CCorner{-1, 0}, {1, 0},  {0, 1}, {0, -1},
                                                   {-1, -1},       {-1, 1}, {1, 1}, {1, -1}};

namespace TileShooterExport
{
static std::string ExportTextureName(int index)
{
    char buf[16];
    snprintf(buf, sizeof(buf), "wall%03d", index);
    return buf;
}

static std::string ExportPngName(int index)
{
    char buf[16];
    snprintf(buf, sizeof(buf), "%d.png", index);
    return buf;
}

static std::string ExportTextureNameAt(int index, int maxIndex)
{
    if (maxIndex <= 0)
    {
        return std::string{};
    }
    if (maxIndex > 0 && index > maxIndex)
    {
        index = maxIndex;
    }
    if (index < 1)
    {
        index = 1;
    }
    return ExportTextureName(index);
}

using json = nlohmann::ordered_json;

using FloorTileTable_t = std::map<word, int>;

static int NextFloorTileId(const FloorTileTable_t &floorTiles)
{
    int nextFloorId = 1;
    for (const auto &entry : floorTiles)
    {
        if (entry.second >= nextFloorId)
        {
            nextFloorId = entry.second + 1;
        }
    }
    return nextFloorId;
}

static void AssignFloorTileId(FloorTileTable_t &floorTiles, word floor)
{
    if (floor == 0)
    {
        return;
    }
    if (floorTiles.find(floor) == floorTiles.end())
    {
        floorTiles[floor] = NextFloorTileId(floorTiles);
    }
}

static bool LoadFloorTileTable(const std::filesystem::path &filename,
                               FloorTileTable_t &floorTiles)
{
    floorTiles.clear();

    std::ifstream fs(filename.c_str(), std::ios::binary);
    if (!fs.is_open())
    {
        return true;
    }

    std::ostringstream buffer;
    buffer << fs.rdbuf();

    const std::string contents = buffer.str();
    const std::regex entryRegex("\"([0-9]+)\"\\s*:\\s*\"?([0-9]+)\"?");
    auto entryIt = std::sregex_iterator(contents.begin(), contents.end(), entryRegex);
    const auto entryEnd = std::sregex_iterator();
    for (; entryIt != entryEnd; ++entryIt)
    {
        const auto &match = *entryIt;
        const int floor = std::stoi(match[1].str());
        const int id = std::stoi(match[2].str());
        floorTiles[(word)floor] = id;
    }

    return true;
}

static bool SaveFloorTileTable(const std::filesystem::path &filename,
                               const FloorTileTable_t &floorTiles)
{
    json root = json::object();
    json table = json::object();

    for (const auto &entry : floorTiles)
    {
        table[std::to_string(entry.first)] = std::to_string(entry.second);
    }
    root["floor_tiles"] = table;

    std::filesystem::create_directories(filename.parent_path());

    std::ofstream fs(filename.c_str(), std::ios::binary | std::ios::trunc);
    if (!fs.is_open())
    {
        return false;
    }

    fs << root.dump(4) << "\n";
    return true;
}

static void RemapFloorPlane(const MapTool_Map_t &srcMap, MapTool_Map_t &dstMap,
                            FloorTileTable_t &floorTiles)
{
    dstMap = srcMap;

    for (int i = 0; i < MAPSIZE * MAPSIZE; ++i)
    {
        const word floor = srcMap.floorplane[i];
        if (floor == 0)
        {
            continue;
        }

        AssignFloorTileId(floorTiles, floor);
        dstMap.floorplane[i] = (word)floorTiles[floor];
    }
}

static void BuildExportConfigAndRemap(WallTileConfig &config, FloorTileTable_t &floorTiles)
{
    std::map<int, bool> wallTiles;
    std::map<int, bool> doorTiles;

    config.texturePageCount = PMSoundStart;

    for (word wall = 0; wall < AMBUSHTILE; ++wall)
    {
        if (wall >= DOORTILE_FIRST && wall <= DOORTILE_LAST)
        {
            doorTiles[(wall - DOORTILE_FIRST) + 1] = true;
        }
        else if (wall > 0)
        {
            wallTiles[wall] = true;
        }
    }

    for (const auto &entry : wallTiles)
    {
        const int horzwallid = horizwall[entry.first];
        const int vertwallid = vertwall[entry.first];
        WallTileTextures textures;
        textures.all = ExportTextureNameAt(horzwallid, config.texturePageCount);
        textures.horizontal = textures.all;
        textures.vertical = ExportTextureNameAt(vertwallid, config.texturePageCount);
        config.wallTiles[entry.first] = textures;
    }

    for (const auto &entry : doorTiles)
    {
        if(entry.first <= 0)
            continue;
        const word maptile = (entry.first - 1) + DOORTILE_FIRST;
        const bool vertical = (maptile % 2 == 0);
        const int lock = (maptile - DOORTILE_FIRST) / 2;
        int tile = 429; // TODO: need a general approach to door themes
        tile += lock * 4 + vertical;
        WallTileTextures textures;
        textures.all = ExportTextureNameAt(tile, config.texturePageCount);
        textures.isVerticalDoor = vertical;
        config.doorTiles[entry.first] = textures;

        WallTileTextures sidetextures;
        sidetextures.all = ExportTextureNameAt(tile + 2, config.texturePageCount);
        config.doorSideTiles[entry.first] = sidetextures;
    }

    for (const auto &entry : floorTiles)
    {
        const int ceilpage = ((entry.first >> 8) & 0x00ff);
        const int floorpage = ((entry.first >> 0) & 0x00ff);
        FloorTileTextures textures;
        textures.all = ExportTextureNameAt(floorpage, config.texturePageCount);
        textures.up = textures.all;
        textures.down = ExportTextureNameAt(ceilpage, config.texturePageCount);
        config.floorTiles[entry.second] = textures;
    }

    config.PMSpriteStart = ::PMSpriteStart;
    const int numSprites = ED_NumSprites(::ed);
    config.spriteNames.reserve(numSprites);
    for (int i = 0; i < numSprites; ++i)
    {
        config.spriteNames.push_back(ED_SpriteName(::ed, i));
    }
}

static bool ExportWallTexturePages(const std::filesystem::path &pngDir)
{
    if (PMSoundStart <= 0)
    {
        return true;
    }

    std::filesystem::create_directories(pngDir);

    std::vector<uint8_t> rgb(TEXTURESIZE * TEXTURESIZE * 3);
    std::vector<uint8_t> rgba(TEXTURESIZE * TEXTURESIZE * 4);
    std::vector<uint8_t> pal(TEXTURESIZE * TEXTURESIZE);
    for (int page = 0; page < PMSoundStart; ++page)
    {
        if (page < PMSpriteStart)
        {
            const uint8_t *texture = PM_GetTexture(page);
            for (int y = 0; y < TEXTURESIZE; ++y)
            {
                for (int x = 0; x < TEXTURESIZE; ++x)
                {
                    // VSWAP pages are stored column-major, so transpose when exporting.
                    const uint8_t palIndex = texture[(x * TEXTURESIZE) + y];
                    const SDL_Color &col = gamepal[palIndex];
                    const int outIndex = ((y * TEXTURESIZE) + x) * 3;
                    rgb[outIndex + 0] = col.r;
                    rgb[outIndex + 1] = col.g;
                    rgb[outIndex + 2] = col.b;
                }
            }

            if (!lwlib::WriteTrueColorPng(pngDir / ExportPngName(page), rgb.data(),
                                          TEXTURESIZE, TEXTURESIZE, TEXTURESIZE * 3))
            {
                return false;
            }
        }
        else
        {
            PM_ShapeToImage(page - PMSpriteStart, pal.data(), 255);
            for (int y = 0; y < TEXTURESIZE; ++y)
            {
                for (int x = 0; x < TEXTURESIZE; ++x)
                {
                    // VSWAP pages are stored column-major, so transpose when exporting.
                    const uint8_t palIndex = pal[(x * TEXTURESIZE) + y];
                    const SDL_Color &col = gamepal[palIndex];
                    const int outIndex = ((y * TEXTURESIZE) + x) * 4;
                    rgba[outIndex + 0] = col.r;
                    rgba[outIndex + 1] = col.g;
                    rgba[outIndex + 2] = col.b;
                    rgba[outIndex + 3] = (palIndex == 255) ? 0 : 255;
                }
            }

            if (!lwlib::WriteTrueColorPng(pngDir / ExportPngName(page), rgba.data(),
                                          TEXTURESIZE, TEXTURESIZE, TEXTURESIZE * 4, 4))
            {
                return false;
            }
        }
    }

    return true;
}
}  // namespace TileShooterExport

lwlib_EnumStr(MapTool_FileFormat, "Game", "Raw", "Nb", "CE", "TileShooter", );

lwlib_EnumStr(MapTool_YankMode, "Wall", "Actor", "Floor", "WallPatch", "Picker", "TileBox", );

lwlib_EnumStr(MapTool_LockEditMode, "Wall", "Actor", "Floor", "LightLevel", );

lwlib_EnumStr(MapTool_SkyboxId, "StarrySky");

lwlib_EnumStr(MapTool_LightTileComponent, "Ambient", "Lit", );


struct MapTool::NonPodData
{
    struct SingleMapSource
    {
        std::filesystem::path path;
        MapTool_FileFormat::e fileFormat = MapTool_FileFormat::Raw;
        bool loaded = false;
    };

    std::filesystem::path programDataPath;
    std::filesystem::path promptTargetPath;
    std::filesystem::path rawmapsPath;
    std::function<void()> drawTilesCb;
    std::function<void()> otherDrawTilesCb;
    std::function<void()> lightModeCb;
    std::function<void()> toggleCeilingModeCb;
    std::function<void()> toggleShadedLightModeCb;
    std::function<bool()> yankTileCb;
    std::function<bool()> pasteTileCb;
    std::function<void(int)> numberDownCb;
    std::function<void()> drawTileInfoCb;
    std::function<void()> tilesetModeCb;
    std::function<void()> updateFrameTilesetCb;
    std::function<void()> cutTileCb;
    std::function<void()> flipXTileBoxCb;
    std::function<void()> flipYTileBoxCb;
    std::function<void()> flipXyTileBoxCb;
    AgentOpRoomOutline roomOutline;
    AgentOpLightHalo lightHalo;
    AgentOpLightScenery lightScenery;
    AgentOpSceneryBlocking sceneryBlocking;
    AgentOpEnginePrompt enginePrompt;
    std::map<std::size_t, MapTool_LayeredTileset> tilesets;
    std::map<std::pair<std::size_t, std::size_t>, Point2i> tilesetDimsByIdRange;
    std::filesystem::path singleMapDialogDirectory;
    std::filesystem::path selectedSingleMapPath;
    std::filesystem::path singleMapPreviewPath;
    MapTool_Map_t singleMapPreview{};
    bool singleMapPreviewValid = false;
    char singleMapSaveFilename[256] = "map.map";
    int singleMapSaveFormat = 0;
    std::array<SingleMapSource, MapTool_Const::NumMaps> singleMapSources;
    int tilesetToolsMapIndex = -1;
    bool tilesetToolsOpen = false;
    struct MapHistoryEntry
    {
        MapTool_Map_t map{};
        int64_t timestamp = 0;
    };
    std::filesystem::path mapHistoryFile;
    std::string mapHistoryKey;
    std::vector<MapHistoryEntry> mapHistoryEntries;
    MapTool_Map_t mapHistoryObserved{};
    std::size_t mapHistoryCursor = 0;
    std::size_t mapHistorySelected = 0;
    int mapHistoryMaxSizeMb = 64;
    bool mapHistoryEnabled = false;
    bool mapHistoryLoaded = false;
    bool mapHistoryMapLoaded = false;
    bool mapHistoryHasObserved = false;
    bool mapHistoryPending = false;
    std::chrono::steady_clock::time_point mapHistoryLastEdit{};
    std::string loggedAgentStatus;
    bool copyCommandActive = false;
};

void MapTool::map_UpdateEdit(Edit *edit)
{
    int i;
    int type;
    word maptile;
    ED_Spawn_t *spawn;
    MapTool_Map_t *map;
    lwlib_String_t tmpStr;

    map = &priv.maps[priv.mapIndex];

    edit->addItem_short("width", (short *)&map->width);
    edit->addItem_short("height", (short *)&map->height);
    edit->addItem_string("name", map->name, sizeof(map->name));

    edit->addItem_int("mapX", &lwlib_X(priv.tilePos));
    edit->addItem_int("mapY", &lwlib_Y(priv.tilePos));

    for (i = 0; i < MAPPLANES; i++)
    {
        lwlib_Snprintf(tmpStr, "tile[%d]", i);
        edit->addItem_short(tmpStr, (short *)&CURMAPSPOT(i));
    }
    edit->addItem_uchar("floor", &((unsigned char *)&CURFLOORSPOT())[0]);
    edit->addItem_uchar("ceiling", &((unsigned char *)&CURFLOORSPOT())[1]);
    edit->addItem_ushort("floorceil", &CURFLOORSPOT());
#ifdef USE_DIAGWALLS
    edit->addItem_uchar("walltile", &((unsigned char *)&CURMAPSPOT(0))[0]);
    edit->addItem_uchar("diagtile", &((unsigned char *)&CURMAPSPOT(0))[1]);
#endif
#ifdef USE_NBHEIGHTS
    edit->addItem_int("floorheight", &CURMAPHEIGHT(true));
    edit->addItem_int("ceilheight", &CURMAPHEIGHT(false));
#endif
    edit->addItem_uchar("amblight", &CURLIGHTSPOT().at(0).first);
    edit->addItem_uchar("amblightcontrolmask", &CURLIGHTSPOT().at(0).second);
    edit->addItem_uchar("litlight", &CURLIGHTSPOT().at(1).first);
    edit->addItem_uchar("litlightshapeid", &CURLIGHTSPOT().at(1).second);
    if (ED_GetTileInfo(ed)->enableDoorThemes)
    {
        edit->addItem_short("doorOffset", (short *)&MAPSPOT(MAPSIZE - 1, MAPSIZE - 1, 0));
    }

    maptile = CURMAPSPOT(1);

    type = ED_ActorStatInfo(ed, maptile);
    if (type != -1)
    {
        edit->addItem_string("statInfo.name", ED_STATINFO[type].name,
                             sizeof(ED_STATINFO[type].name));
    }

    spawn = ED_ActorSpawn(ed, maptile);
    if (spawn != NULL)
    {
        edit->addItem_string("spawn.enemyName", spawn->enemyName, sizeof(spawn->enemyName));
    }

    edit->addItem_int("secretLevelIndex", &map->secretLevelIndex);

    auto add_fog = [&]() {
        edit->addItem_uchar("color", (unsigned char *)&MAPSPOT(0, 0, 0));
        edit->addItem_uchar("strength", ((unsigned char *)&MAPSPOT(0, 0, 0)) + 1);
    };

    edit->addItem_group("fog");
    add_fog();
    edit->navigateBack();

    //edit->addItem_enum("skyTexture", (int *)&map->skyTexture, MapTool_SkyboxId_Str, NULL,
    //                   lwlib_CountArray(MapTool_SkyboxId_Str));

    edit->addItem_short("skyOffset", (short *)&MAPSPOT(0, MAPSIZE-1, 0));

    constexpr auto MXX = MAPSIZE-1;
    auto mapinfoid = (unsigned char*)&MAPSPOT(MXX-1, 0, 0);
    edit->addItem_uchar("customMapInfoId.low", mapinfoid);
    edit->addItem_uchar("customMapInfoId.high", mapinfoid+1);

    edit->addItem_short("music", (short *)&MAPSPOT(0, 1, 0));
}

int MapTool::map_ComputeSecretLevel(MapTool_Map_t *map)
{
    int x, y;

    for (x = 0; x < MAPSIZE; x++)
    {
        for (y = 0; y < MAPSIZE; y++)
        {
            if (MAPSPOT(x, y, 0) == 0 && MAPSPOT(x, y, 1) == ENDLEVELTILE)
            {
                return MAPSPOT(0, 3, 0);
            }
        }
    }

    return 0;
}

void CAL_SetupMapFile(void);

void MapTool::loadMaps_FileFormatGame()
{
    int i, j;
    maptype *mapheader;
    MapTool_Map_t *map;

    CAL_SetupMapFile();

    memset(priv.maps, 0, sizeof(priv.maps));

    for (i = 0; i < NUMMAPS; i++)
    {
        map = &priv.maps[i];
        mapheader = mapheaderseg[i];
        if (mapheader == NULL)
        {
            continue;
        }

        if (!(mapheader->width == NATIVEMAPSIZE && mapheader->height == NATIVEMAPSIZE))
        {
            continue;
        }

        map->width = MAPSIZE;
        map->height = MAPSIZE;
        lwlib_Copy(map->name, mapheader->name);

        CA_CacheMap(i);
        for (j = 0; j < MAPPLANES; j++)
        {
            memcpy(map->planes[j], mapsegs[j], maparea * 2);
        }
        if (mapplanes >= 3)
        {
            memcpy(map->floorplane, mapsegs[2], maparea * 2);
        }

        map->secretLevelIndex = map_ComputeSecretLevel(map);
    }
}

void MapTool::loadMaps_FileFormatRaw()
{
    FILE *fp;
    MapTool_Map_t *map;
    char tmpStr[32];

    int i;
    for (i = 0; (size_t)i < vec_size(priv.rawMapEntrySeq); i++)
    {
        auto entry = vec_at(priv.rawMapEntrySeq, i);
        if(!entry.loadable)
            continue;

        auto rawpath =
            (priv.nonPodData->rawmapsPath / entry.rawFileName.v).string();

        fp = fopen(rawpath.c_str(), "rb");
        if (fp != NULL)
        {
            map = &priv.maps[i];
            fread(tmpStr, 32, 1, fp);
            fread(map, sizeof(*map), 1, fp);

            fclose(fp);
        }
    }
}

bool MapTool::loadSingleMapFile(const std::filesystem::path &path)
{
    MapTool_Map_t loadedMap{};
    MapTool_FileFormat::e loadedFileFormat;
    const MapTool_SingleMapReadResult result =
        MapTool_ReadSingleMapFile(path, loadedMap, &loadedFileFormat);
    if (result != MapTool_SingleMapReadResult::Success)
    {
        const char *message = "Unsupported map format: %s";
        if (result == MapTool_SingleMapReadResult::OpenFailed)
        {
            message = "Could not open map file: %s";
        }
        else if (result == MapTool_SingleMapReadResult::Invalid)
        {
            message = "Invalid map file: %s";
        }
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, message, path.string().c_str());
        enqueueMessage(message, path.filename().string().c_str());
        return false;
    }

    priv.maps[priv.mapIndex] = loadedMap;
    auto &source = priv.nonPodData->singleMapSources[priv.mapIndex];
    source.path = path;
    source.fileFormat = loadedFileFormat;
    source.loaded = true;
    priv.nonPodData->tilesetToolsMapIndex = -1;
    priv.nonPodData->mapHistoryMapLoaded = true;
    if (loadedMap.secretLevelIndex == 0)
    {
        priv.maps[priv.mapIndex].secretLevelIndex = map_ComputeSecretLevel(&priv.maps[priv.mapIndex]);
    }
    enqueueMessage("Loaded map from %s", path.filename().string().c_str());
    return true;
}

void MapTool::loadMaps(MapTool_FileFormat::e fileFormat)
{
    switch (fileFormat)
    {
        case MapTool_FileFormat::Game:
            loadMaps_FileFormatGame();
            break;
        case MapTool_FileFormat::Raw:
            loadMaps_FileFormatRaw();
            break;
        case MapTool_FileFormat::Nb:
        case MapTool_FileFormat::CE:
        case MapTool_FileFormat::TileShooter:
            // only load raw, others are write-only
            loadMaps_FileFormatRaw();
            break;
    }
}

void MapTool::updateMapChecksums()
{
    int i;
    MapTool_Map_t *map;

    for (i = 0; i < NUMMAPS; i++)
    {
        map = &priv.maps[i];
        if (!(map->width == MAPSIZE && map->height == MAPSIZE))
        {
            continue;
        }

        const int32_t checksum = DoChecksum((byte *)map->planes, sizeof(map->planes), 0);
        if (checksum != mapchecksums[i])
        {
            std::cerr << "map[" << i << "] checksum 0x" << std::hex << std::setw(8)
                      << std::setfill('0') << mapchecksums[i] << " -> 0x" << std::hex
                      << std::setw(8) << std::setfill('0') << checksum << std::dec
                      << std::endl;
            mapchecksums[i] = checksum;
        }
    }
}

int MapTool::saveMapHead()
{
    int i;
    int off;
    int handle;
    char fname[13];
    int32_t length;
    mapfiletype tinf;
    MapTool_Map_t *map;

    strcpy(fname, mheadname);
    strcat(fname, extension);

    handle = open(fname, O_RDWR | O_BINARY);
    if (handle == -1) CA_CannotOpen(fname);

    lwlib_Zero(tinf);
    tinf.RLEWtag = RLEWtag;

    off = strlen(LWLIB_MAPTOOL_EDITORID);

    for (i = 0; i < NUMMAPS; i++)
    {
        map = &priv.maps[i];
        if (!(map->width == MAPSIZE && map->height == MAPSIZE))
        {
            tinf.headeroffsets[i] = -1;
            continue;
        }

        tinf.headeroffsets[i] = off;
        off += sizeof(maptype);
    }

    memcpy(&tinf.mapchecksums, mapchecksums, sizeof(tinf.mapchecksums));

    length = NUMMAPS * 4 + 2;
    length += NUMMAPS * 4;  // mapchecksums
    write(handle, &tinf, length);

    close(handle);

    return off;
}

lwlib_Byte_t *MapTool::mapPlaneOnDisk(int mapNum, int planeNum, int *onDiskSize)
{
    int expanded, rlew_size, compressed;
    byte *planeseg, *rlew_planeseg;
    MapTool_Map_t *map;

    map = &priv.maps[mapNum];

    expanded = maparea * 2;
    rlew_planeseg = lwlib_CallocMany(byte, expanded + 2);
    // FIXME: planeNum may and will overrun map->planes below.
    rlew_size =
        CA_RLEWCompress(map->planes[planeNum], expanded, ((word *)rlew_planeseg) + 1, RLEWtag);
    *((word *)rlew_planeseg) = (word)expanded;

    expanded = rlew_size + 2;
    planeseg = lwlib_CallocMany(byte, (expanded * 3 / 2) + 2);
    compressed = CAL_CarmackCompress((word *)rlew_planeseg, expanded, ((word *)planeseg) + 1);
    *((word *)planeseg) = (word)expanded;

    free(rlew_planeseg);

    if (onDiskSize != NULL)
    {
        *onDiskSize = compressed + 2;
    }
    return planeseg;
}

int MapTool::mapPlaneSizeOnDisk(int mapNum, int planeNum)
{
    int onDiskSize;
    byte *planeseg;

    planeseg = mapPlaneOnDisk(mapNum, planeNum, &onDiskSize);
    free(planeseg);

    return onDiskSize;
}

void MapTool::saveMapHeaders(int handle, int off)
{
    int i, j;
    int size;
    MapTool_Map_t *map;
    maptype mapheader;

    for (i = 0; i < NUMMAPS; i++)
    {
        map = &priv.maps[i];
        if (!(map->width == MAPSIZE && map->height == MAPSIZE))
        {
            continue;
        }

        lwlib_Zero(mapheader);
        for (j = 0; j < 3; j++)
        {
            size = mapPlaneSizeOnDisk(i, j);
            mapheader.planestart[j] = off;
            mapheader.planelength[j] = size;
            off += size;
        }
        mapheader.width = mapheader.height = MAPSIZE;
        lwlib_Copy(mapheader.name, map->name);

        write(handle, &mapheader, sizeof(mapheader));
    }
}

void MapTool::saveMapPlanes(int handle)
{
    int i, j;
    int onDiskSize;
    byte *planeseg;
    MapTool_Map_t *map;

    for (i = 0; i < NUMMAPS; i++)
    {
        map = &priv.maps[i];
        if (!(map->width == MAPSIZE && map->height == MAPSIZE))
        {
            continue;
        }

        for (j = 0; j < 3; j++)
        {
            planeseg = mapPlaneOnDisk(i, j, &onDiskSize);
            write(handle, planeseg, onDiskSize);
            free(planeseg);
        }
    }
}

void MapTool::saveMaps_FileFormatGame()
{
    int off;
    int handle;
    char fname[13];

    updateMapChecksums();

    off = saveMapHead();

    strcpy(fname, "gamemaps.");
    strcat(fname, extension);

    handle = open(fname, O_RDWR | O_BINARY);
    if (handle == -1)
    {
        CA_CannotOpen(fname);
    }

    write(handle, LWLIB_MAPTOOL_EDITORID, strlen(LWLIB_MAPTOOL_EDITORID));

    saveMapHeaders(handle, off);
    saveMapPlanes(handle);

    close(handle);
}

bool MapTool::saveMaps_FileFormatRaw(const char *rawFileName)
{
    FILE *fp;
    MapTool_Map_t *map;
    lwlib_String_t tmpStr;

    if (!rawFileName)
    {
        rawFileName = priv.rawFileName;

        if (priv.mapIndex < vec_size(priv.rawMapEntrySeq))
        {
            rawFileName = vec_at(priv.rawMapEntrySeq, priv.mapIndex).rawFileName;
        }
    }

    auto rawpath = (priv.nonPodData->rawmapsPath / rawFileName).string();
    fp = fopen(rawpath.c_str(), "wb");
    if (fp == NULL)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not open raw map for writing: %s", rawpath.c_str());
        return false;
    }

    map = &priv.maps[priv.mapIndex];

    lwlib_Zero(tmpStr);
    bool success = fwrite(lwlib_VaString(tmpStr, "MAP"), 32, 1, fp) == 1 &&
                   fwrite(map, sizeof(*map), 1, fp) == 1;

    if (fclose(fp) != 0)
    {
        success = false;
    }
    if (!success)
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not write raw map to %s", rawpath.c_str());
    return success;
}

void MapTool::exportTileShooterConfig()
{
    using namespace TileShooterExport;
    WallTileConfig exportConfig;
    FloorTileTable_t floorTiles;

    auto exportRoot = (priv.nonPodData->programDataPath / "ts_export");
    auto exportPngDir = exportRoot / "pngs";

    if (!LoadFloorTileTable(exportRoot / "floortiles.json", floorTiles))
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not read export floor tile table: %s",
                     (exportRoot / "floortiles.json").string().c_str());
        return;
    }

    BuildExportConfigAndRemap(exportConfig, floorTiles);

    std::filesystem::create_directories(exportPngDir);
    if (!exportConfig.saveConfig((exportRoot / "config.json").string()))
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not export tile configuration: %s",
                     (exportRoot / "config.json").string().c_str());
    }
    if (!ExportWallTexturePages(exportPngDir))
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not export wall texture PNGs to %s",
                     exportPngDir.string().c_str());
    }
}

void MapTool::saveMaps_FileFormatNb(const char *nbFileName)
{
    MapTool_Map_t *map;

    if (!nbFileName)
    {
        nbFileName = priv.nbFileName;
    }

    auto rawpath = (priv.nonPodData->rawmapsPath / nbFileName).string();

    lwlib::CNbMap nbmap(lwlib::vec2i(64, 64));
    map = &priv.maps[priv.mapIndex];

    // auto isSolidNotPw = [map](int x, int y)
    //{
    //     return MAPSPOT_ISSOLID(x, y) && MAPSPOT(x, y, 1) != PUSHABLETILE;
    // };
    auto isValidAreaTile = [map](int x, int y, bool allow_ambush_tile) {
        if (!TILEINMAP(x, y)) return false;
        const auto tile = MAPSPOT(x, y, 0);
        return (allow_ambush_tile && tile == AMBUSHTILE) ||
               (tile >= AREATILE && tile <= AREATILE + NUMAREAS);
    };
    auto getNearValidAreaTile = [map, isValidAreaTile](int x, int y, bool allow_ambush_tile) {
        for (auto corner : CORNERS)
        {
            if (isValidAreaTile(x + corner.x, y + corner.y, allow_ambush_tile))
                return MAPSPOT(x + corner.x, corner.y + y, 0);
        }
        return word{};
    };

    for (int x = 0; x < map->width; ++x)
    {
        for (int y = 0; y < map->height; ++y)
        {
            bool isDeafTile = false;
            short maptile = MAPSPOT(x, y, 0);
            if (maptile >= DOORTILE_FIRST && maptile <= DOORTILE_LAST)
            {
                bool vertical;
                int lock;
                vertical = (maptile % 2 == 0);
                lock = (maptile - DOORTILE_FIRST) / 2;

                using namespace lwlib::NbInfoEnums;
                using TLockPair = std::pair<NbInfoEnums::TileInfoId, NbInfoEnums::TileInfoId>;
                constexpr auto MAX_NB_DOORS = 6;
                constexpr std::array<TLockPair, MAX_NB_DOORS> NB_DOOR_TILES = {
                    TLockPair{til_DoorTileNS, til_DoorTileEW},              // dr_normal
                    TLockPair{til_KeyDoorRedNS, til_KeyDoorRedEW},          // dr_lock1
                    TLockPair{til_SwitchDoorANSExt, til_SwitchDoorAEWExt},  // dr_lock2
                    TLockPair{til_SwitchDoorANSInt, til_SwitchDoorAEWInt},  // dr_lock3
                    TLockPair{til_DoorTileNS, til_DoorTileEW},              // dr_lock4
                    TLockPair{til_BarDoorTileNS, til_BarDoorTileEW},        // dr_elevator
                    // TLockPair{til_BarDoorTileExtNS, til_BarDoorTileExtEW},
                };

                const auto nbDoorInd = (lock % MAX_NB_DOORS);
                const auto nbDoor = NB_DOOR_TILES[nbDoorInd];

                const auto til = (vertical ? nbDoor.first : nbDoor.second);
                nbmap.StoreTileInfo(til, x, y);
            }
            else if (MAPSPOT(x, y, 1) == PUSHABLETILE)
            {
                nbmap.StoreTileInfo(CNbMap::TTileInfo::til_PushWallTile, x, y);
            }
            else if (maptile == AMBUSHTILE ||
                     (maptile >= AREATILE && maptile < AREATILE + NUMAREAS))
            {
                if (maptile == AMBUSHTILE)
                {
                    const auto near_area_tile = getNearValidAreaTile(x, y, false);
                    maptile = (near_area_tile ? near_area_tile : AREATILE);
                    isDeafTile = true;
                }

                auto floor_til = CNbMap::TTileInfo{};
                maptile -= AREATILE;
                if (ED_NbRemapTile(ed, maptile, false, true))
                {
                    floor_til = static_cast<CNbMap::TTileInfo>(maptile);
                }

                nbmap.StoreTileInfo(floor_til, x, y);
            }
            else if (maptile == 21 &&
                     (isValidAreaTile(x - 1, y, true) || isValidAreaTile(x + 1, y, true)))
            {
                nbmap.StoreTileInfo(NbInfoEnums::til_Exit1, x, y);
            }
            else if ((maptile > 0 && maptile < AMBUSHTILE) &&
                     getNearValidAreaTile(x, y, true) != 0)
            {
                auto wall_til = CNbMap::TTileInfo{};
                if (ED_NbRemapTile(ed, maptile, true, false))
                {
                    wall_til = static_cast<CNbMap::TTileInfo>(maptile);
                }
                else
                {
                    using namespace NbInfoEnums;
                    constexpr std::array<NbInfoEnums::TileInfoId, 6> NB_TILES = {
                        til_WallTile1, til_WallTile2, til_WallTile3,
                        til_WallTile4, til_WallTile5, til_WallTile6,
                    };
                    constexpr auto numNbWalls = NB_TILES.size();
                    wall_til = NB_TILES[(maptile - 1) % numNbWalls];
                }
                nbmap.StoreTileInfo(wall_til, x, y);
            }

            bool useExistingMarker = false;
            NbInfoEnums::MarkerInfoId infoId = NbInfoEnums::mrk_NONE;
            NbInfoEnums::TileInfoId tileInfoId = NbInfoEnums::til_NONE;
            auto spawnFlags = NbMap::SpawnFlags::spf_None;
            auto spawnDir = NbMap::SpawnDir::spd_E;
            maptile = MAPSPOT(x, y, 1);
            auto type = ED_ActorStatInfo(ed, maptile);
            if (type != -1)
            {
                auto statInfo = &ED_STATINFO[type];
                if (statInfo->nbMrkId != NbInfoEnums::mrk_NONE)
                {
                    infoId = statInfo->nbMrkId;
                }
                if (statInfo->nbTileId != NbInfoEnums::til_NONE)
                {
                    tileInfoId = statInfo->nbTileId;
                }
            }
            else if (auto spawn = ED_ActorSpawn(ed, maptile))
            {
                if (spawn->nbMrkId != NbInfoEnums::mrk_NONE)
                {
                    // markerType = NbInfoEnums::mkt_ActorSpawn;
                    infoId = spawn->nbMrkId;
                    if (infoId == NbInfoEnums::mrk_PlayerSpawnPoint)
                    {
                        useExistingMarker = true;  // use existing marker
                    }

                    using namespace NbMap;
                    enum SpawnFlags skills[4] = {spf_Easy, spf_Easy, spf_Medium, spf_Hard};
                    for (int i = spawn->skill; i <= gd_hard; ++i)
                    {
                        spawnFlags = static_cast<decltype(spawnFlags)>(spawnFlags | skills[i]);
                    }
                    if (isDeafTile)
                    {
                        spawnFlags =
                            static_cast<decltype(spawnFlags)>(spawnFlags | NbMap::spf_Deaf);
                    }

                    enum SpawnDir dirs[4] = {spd_E, spd_N, spd_W, spd_S};
                    spawnDir = dirs[spawn->dir];
                }
            }
            if (tileInfoId != NbInfoEnums::til_NONE)
            {
                nbmap.StoreTileInfo(tileInfoId, x, y);
            }
            if (infoId != NbInfoEnums::mrk_NONE)
            {
                if (useExistingMarker)
                {
                    nbmap.StoreMarker(0, x + 0.5, y + 0.5, infoId);
                }
                else
                {
                    auto &marker = nbmap.AddMarker(x + 0.5, y + 0.5, infoId);
                    marker.spawnFlags = spawnFlags;
                    marker.spawnDir = spawnDir;
                }
            }
        }
    }

    auto col = vec_convert<unsigned char, uint32_t, 3>(map->fog.color);
    uint32_t nbfogcolor = col.v[0] + (col.v[1] << 8) + (col.v[2] << 16);
    float nbfogstrength = static_cast<float>(map->fog.strength);
    nbmap.GetMap().options.globalFog = NbMap::Fog{nbfogcolor, nbfogstrength};
    //    .color = 0x00200000;
    // nbmap.GetMap().globalFog.strength = 5.0;

    const auto skytex = map->skyTexture;
    if (skytex != MapTool_SkyboxId::NONE)
    {
        // nbmap.GetMap().options.skyboxId = skytex;
    }

    nbmap.WriteMapFile(rawpath.c_str());
}

bool MapTool::saveMaps_FileFormatCE(const char *ceFileName)
{
    FILE *fp;
    MapTool_Map_t *map;
    lwlib_String_t tmpStr;

    if (!ceFileName)
    {
        ceFileName = priv.ceFileName;

        if (priv.mapIndex < vec_size(priv.rawMapEntrySeq))
        {
            ceFileName = vec_at(priv.rawMapEntrySeq, priv.mapIndex).ceFileName;
        }
    }

    // auto rawpath = (priv.nonPodData->programDataPath / "rawmaps" / ceFileName).string();
    auto rawpath = std::string{} + ceFileName;
    fp = fopen(rawpath.c_str(), "wb");
    if (fp == NULL)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not open ChaosEdit map for writing: %s", rawpath.c_str());
        return false;
    }

    map = &priv.maps[priv.mapIndex];
    lwlib_Zero(tmpStr);
    bool success = fwrite(lwlib_VaString(tmpStr, "CEv1.23"), 8, 1, fp) == 1;
    // i assume the first byte is numplanes, the rest were copied from a valid map file.
    success = fwrite("\x03\x01\x00\x00\x00", 5, 1, fp) == 1 && success;
    success = fwrite(&map->width, sizeof(map->width), 1, fp) == 1 && success;
    success = fwrite(&map->height, sizeof(map->height), 1, fp) == 1 && success;
    lwlib_Zero(tmpStr);
    tmpStr[0] = 0x10;  // i don't know what this byte represents
    success = fwrite(tmpStr, 1, 1, fp) == 1 && success;
    success = fwrite(map->name, sizeof(map->name), 1, fp) == 1 && success;
    success = fwrite(map->planes, sizeof(map->planes), 1, fp) == 1 && success;
    success = fwrite(map->floorplane, sizeof(map->floorplane), 1, fp) == 1 && success;

    using LightTileValue = uint8_t;
    using LightLevel = std::array<LightTileValue, MapTool_LightTileComponent::Max>;
    using LightPlane = std::array<LightLevel, MapTool_Const::MapArea>;

    int i = 0;
    LightPlane lightplane;
    for(const auto& level : map->lightplane) {
        const auto ambtile = level.at(0);
        const auto littile = level.at(1);
        lightplane[i][0] = (ambtile.first & 0x0f) | ((ambtile.second & 0x0f) << 4);
        lightplane[i][1] = (littile.first & 0x0f) | ((littile.second & 0x0f) << 4);
        ++i;
    }

    success = fwrite(&lightplane, sizeof(lightplane), 1, fp) == 1 && success;

    if (fclose(fp) != 0)
    {
        success = false;
    }
    if (!success)
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not write ChaosEdit map to %s", rawpath.c_str());
    return success;
}

void MapTool::saveMaps_FileFormatTileShooter(const char *tsFileName)
{
    using namespace TileShooterExport;

    FILE *fp;
    MapTool_Map_t *map;
    MapTool_Map_t exportMap;
    lwlib_String_t tmpStr;
    FloorTileTable_t floorTiles;

    if (!tsFileName)
    {
        tsFileName = priv.tsFileName;

        if (priv.mapIndex < vec_size(priv.rawMapEntrySeq))
        {
            tsFileName = vec_at(priv.rawMapEntrySeq, priv.mapIndex).tsFileName;
        }
    }

    //auto rawpath = (priv.nonPodData->programDataPath / "rawmaps" / tsFileName).string();
    auto rawpath = std::string{} + tsFileName;
    auto exportRoot = (priv.nonPodData->programDataPath / "ts_export");
    auto floorTilesPath = exportRoot / "floortiles.json";
    if (!LoadFloorTileTable(floorTilesPath, floorTiles))
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not read export floor tile table: %s",
                     floorTilesPath.string().c_str());
        return;
    }

    fp = fopen(rawpath.c_str(), "wb");
    if (fp == NULL)
    {
        return;
    }

    map = &priv.maps[priv.mapIndex];
    RemapFloorPlane(*map, exportMap, floorTiles);
    if (!SaveFloorTileTable(floorTilesPath, floorTiles))
    {
        fclose(fp);
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not write export floor tile table: %s",
                     floorTilesPath.string().c_str());
        return;
    }

    lwlib_Zero(tmpStr);
    fwrite(lwlib_VaString(tmpStr, "MAP"), 32, 1, fp);
    fwrite(&exportMap, sizeof(exportMap), 1, fp);

    fclose(fp);
}

void MapTool::saveMaps()
{
    if (priv.mapIndex >= 0 && priv.mapIndex < MapTool_Const::NumMaps)
    {
        auto &source = priv.nonPodData->singleMapSources[priv.mapIndex];
        if (source.loaded)
        {
            const std::string savePath = source.path.string();
            const bool saved = source.fileFormat == MapTool_FileFormat::CE
                                   ? saveMaps_FileFormatCE(savePath.c_str())
                                   : saveMaps_FileFormatRaw(savePath.c_str());
            if (saved)
            {
                enqueueMessage("Saved map to %s", source.path.filename().string().c_str());
            }
            else
            {
                enqueueMessage("Could not save map to %s",
                               source.path.filename().string().c_str());
            }
            return;
        }
    }

    switch (priv.fileFormat)
    {
        case MapTool_FileFormat::Game:
            saveMaps_FileFormatGame();
            break;
        case MapTool_FileFormat::Raw:
            saveMaps_FileFormatRaw();
            break;
        case MapTool_FileFormat::Nb:
            // write out raw + NB
            saveMaps_FileFormatRaw();
            saveMaps_FileFormatNb();
            break;
        case MapTool_FileFormat::CE:
            // write out raw + CE
            saveMaps_FileFormatRaw();
            saveMaps_FileFormatCE();
            break;
        case MapTool_FileFormat::TileShooter:
            // write out raw + CE + TS
            saveMaps_FileFormatRaw();
            saveMaps_FileFormatCE();
            saveMaps_FileFormatTileShooter();
            break;
    }
}

void MapTool::tilePosMotion()
{
    int i;
    bool panning;
    Point2i mouseMove, mousePos;

    if (Imgui::wantsCaptureMouse())
    {
        if (priv.mouse->isCursorCentred())
        {
            priv.mouse->freeCursorMode();
        }
        return;
    }

    if (MapTool_AltKeyDown(priv.keys))
    {
        return;
    }

    panning = priv.commandSet.panView->pending();
    if (panning && !priv.mouse->isCursorCentred())
    {
        priv.mouse->centreCursorMode();
        return;
    }
    else if (!panning && priv.mouse->isCursorCentred())
    {
        priv.mouse->freeCursorMode();
        return;
    }

    mouseMove = priv.mouse->getMove();
    mousePos = priv.mouse->getPos();
    const int mapViewOrigin = (int)Imgui::mapViewOriginX();
    if (!panning && (mousePos.v[0] < mapViewOrigin ||
                     mousePos.v[0] >= mapViewOrigin + getActiveViewDims().v[0]))
        return;
    mousePos.v[0] -= mapViewOrigin;

    for (i = 0; i < 2; i++)
    {
        const auto igrid = priv.grid * priv.tilesetBounds.p[1].v[i];

        if (!panning)
        {
            auto oldPos = priv.tilePos;
            auto oldMove = priv.tileMove;

            const auto pos = (lwlib_C(mousePos, i) - static_cast<int>(lwlib_C(priv.pan, i)));
            const auto adjustPos = (pos - priv.grid * priv.tilesetBounds.p[0].v[i]);
            lwlib_C(priv.tilePos, i) = adjustPos / igrid;
            lwlib_C(priv.tileMove, i) = static_cast<double>(adjustPos % igrid) / igrid;

            // Do not let mouse move tile out of window boundary, to mitigate issue with view
            // panning off to infinity.
#ifdef PANVIEW_MAP_BOUNDARY
            auto glDims = getActiveViewDims();
            if (lwlib_C(priv.tilePos, i) * igrid < -lwlib_C(priv.pan, i))
            {
                priv.tilePos = oldPos;
                priv.tileMove = oldMove;
            }
            else if ((lwlib_C(priv.tilePos, i) + 1) * igrid >
                     -lwlib_C(priv.pan, i) + lwlib_C(glDims, i))
            {
                priv.tilePos = oldPos;
                priv.tileMove = oldMove;
            }
#endif

            continue;
        }

        if (lwlib_C(mouseMove, i) == 0)
        {
            continue;
        }

        lwlib_C(priv.tileMove, i) += (double)lwlib_C(mouseMove, i) * priv.tileMoveSensitivity;
        while (lwlib_C(priv.tileMove, i) >= 1.0)
        {
            lwlib_C(priv.tilePos, i)++;
            if (panning)
            {
                lwlib_C(priv.pan, i) -= igrid;
            }

            lwlib_C(priv.tileMove, i) -= 1.0;
        }
        while (lwlib_C(priv.tileMove, i) < 0.0)
        {
            lwlib_C(priv.tilePos, i)--;
            if (panning)
            {
                lwlib_C(priv.pan, i) += igrid;
            }

            lwlib_C(priv.tileMove, i) += 1.0;
        }

        if (priv.tilePos.v[i] < -MAPSIZE) priv.tilePos.v[i] = -MAPSIZE;
        if (priv.tilePos.v[i] > MAPSIZE * 2) priv.tilePos.v[i] = MAPSIZE * 2;
    }
}

void MapTool::panMotion()
{
    auto glDims = getActiveViewDims();

    if (view3DHasFocus())
    {
        priv.pan.v[0] = -priv.tilePos.v[0] * priv.grid + (glDims.v[0] / 2);
        priv.pan.v[1] = -priv.tilePos.v[1] * priv.grid + (glDims.v[1] / 2);
    }
    // view moves off to infinity when activate 3d view and tile position is outside view. so disable this change altogether.
#if 0
#ifdef PANVIEW_MAP_BOUNDARY
    for (i = 0; i < 2; i++)
    {
        if (lwlib_C(priv.tilePos, i) * priv.grid < -lwlib_C(priv.pan, i))
        {
            lwlib_C(priv.pan, i) = -lwlib_C(priv.tilePos, i) * priv.grid;
        }
        else if ((lwlib_C(priv.tilePos, i) + 1) * priv.grid >
                 -lwlib_C(priv.pan, i) + lwlib_C(glDims, i))
        {
            lwlib_C(priv.pan, i) =
                lwlib_C(glDims, i) - ((lwlib_C(priv.tilePos, i) + 1) * priv.grid);
        }
    }
#endif
#endif

    if (priv.commandSet.zoomIn->pending())
    {
        auto& grid = priv.gridValues[0];
        grid += 16;
        if (grid > 128)
        {
            grid = 128;
        }
    }

    if (priv.commandSet.zoomOut->pending())
    {
        auto& grid = priv.gridValues[0];
        grid -= 16;
        if (grid <= 0)
        {
            grid = 16;
        }
    }
}

void MapTool::setAreaTile(Point2i pos)
{
    int i;
    int x, y;
    Point2i neigh;
    MapTool_Map_t *map;

    map = &priv.maps[priv.mapIndex];

    x = lwlib_X(pos);
    y = lwlib_Y(pos);

    if (MAPSPOT_ISSOLID(x, y) || priv.areaTileVisit[y * MAPSIZE + x] ||
        MAPSPOT(x, y, 0) >= 256)
    {
        return;
    }
    priv.areaTileVisit[y * MAPSIZE + x] = true;

    if (MAPSPOT(x, y, 0) == 0 || MAPSPOT(x, y, 0) >= AREATILE)
    {
        MAPSPOT(x, y, 0) = priv.areaCode + AREATILE;
    }

    for (i = 0; i < 4; i++)
    {
        neigh = pos;
        lwlib_C(neigh, i / 2) += (i % 2) * 2 - 1;
        setAreaTile(neigh);
    }
}

void MapTool::setFloorTile(Point2i pos)
{
    int i;
    int x, y;
    Point2i neigh;
    MapTool_Map_t *map;
    int tile;
    Picker_ObjType::e pickerObjType;

    map = &priv.maps[priv.mapIndex];

    x = lwlib_X(pos);
    y = lwlib_Y(pos);

    if (MAPSPOT_ISSOLID(x, y) || priv.areaTileVisit[y * MAPSIZE + x])
    {
        return;
    }
    priv.areaTileVisit[y * MAPSIZE + x] = true;

    tile = priv.picker->tileSelector();
    pickerObjType = priv.picker->getObjType();

    switch (pickerObjType)
    {
        case Picker_ObjType::Floor:
            FLOORSPOT(x, y) = (FLOORSPOT(x, y) & 0xff00) + tile;
            break;
        case Picker_ObjType::Ceiling:
            FLOORSPOT(x, y) = (FLOORSPOT(x, y) & 0xff) + (tile << 8);
            break;
        default:
            break;
    }

    for (i = 0; i < 4; i++)
    {
        neigh = pos;
        lwlib_C(neigh, i / 2) += (i % 2) * 2 - 1;
        setFloorTile(neigh);
    }
}

void MapTool::removeSolidWall()
{
    int x, y;
    MapTool_Map_t *map;

    map = &priv.maps[priv.mapIndex];

    x = lwlib_X(priv.tilePos);
    y = lwlib_Y(priv.tilePos);
    if (!MAPSPOT_ISSOLID(x - 1, y))
    {
        CURMAPSPOT(0) = MAPSPOT(x - 1, y, 0);
        CURMAPSPOT(1) = 0;
        CURFLOORSPOT() = FLOORSPOT(x - 1, y);
        CURLIGHTSPOT() = LIGHTSPOT(x - 1, y);
    }
    if (!MAPSPOT_ISSOLID(x + 1, y))
    {
        CURMAPSPOT(0) = MAPSPOT(x + 1, y, 0);
        CURMAPSPOT(1) = 0;
        CURFLOORSPOT() = FLOORSPOT(x + 1, y);
        CURLIGHTSPOT() = LIGHTSPOT(x + 1, y);
    }
    if (!MAPSPOT_ISSOLID(x, y - 1))
    {
        CURMAPSPOT(0) = MAPSPOT(x, y - 1, 0);
        CURMAPSPOT(1) = 0;
        CURFLOORSPOT() = FLOORSPOT(x, y - 1);
        CURLIGHTSPOT() = LIGHTSPOT(x, y - 1);
    }
    if (!MAPSPOT_ISSOLID(x, y + 1))
    {
        CURMAPSPOT(0) = MAPSPOT(x, y + 1, 0);
        CURMAPSPOT(1) = 0;
        CURFLOORSPOT() = FLOORSPOT(x, y + 1);
        CURLIGHTSPOT() = LIGHTSPOT(x, y + 1);
    }

    // fix up floor/ceil on walls revealed
    {
        int i;
        int dxdy[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        int x0 = x, y0 = y;

        if (TILEINMAP(x0, y0))
        {
            for (i = 0; i < 4; i++)
            {
                const int x = x0 + dxdy[i][0];
                const int y = y0 + dxdy[i][1];
                if (TILEINMAP(x, y) && MAPSPOT_ISSOLID(x, y))
                {
                    FLOORSPOT(x, y) =
                        FixUpFloorCeil(vec2(x, y), map->planes[0], map->floorplane);
                    LIGHTSPOT(x, y) =
                        FixUpFloorCeil(vec2(x, y), map->planes[0], map->lightplane);
                }
            }
        }
    }
}

void MapTool::fixUpFloors()
{
    MapTool_Map_t *map;
    map = &priv.maps[priv.mapIndex];

    auto is_cornertile = [&](int x, int y) {
        constexpr auto SPECIALTILE_BORDER = 3;
        if ((y == 0 || y == map->height - 1) &&
            (x < SPECIALTILE_BORDER || x >= map->width - SPECIALTILE_BORDER))
        {
            return true;
        }
        if ((x == 0 || x == map->width - 1) &&
            (y < SPECIALTILE_BORDER || y >= map->height - SPECIALTILE_BORDER))
        {
            return true;
        }
        return false;
    };

    for (int x = 0; x < map->width; ++x)
    {
        for (int y = 0; y < map->height; ++y)
        {
            if (MAPSPOT(x, y, 0) < DOORTILE_FIRST && !is_cornertile(x, y) &&
                MAPSPOT(x, y, 1) != PUSHABLETILE)
            {
                FLOORSPOT(x, y) = FixUpFloorCeil(vec2(x, y), map->planes[0], map->floorplane);
                LIGHTSPOT(x, y) = FixUpFloorCeil(vec2(x, y), map->planes[0], map->lightplane);
            }
        }
    }
}

void MapTool::lightScenery()
{
    AgentOpLightScenery &op = priv.nonPodData->lightScenery;
    op.execute = false;
    MapTool_Map_t *map = &priv.maps[priv.mapIndex];
    MapAgent agent(map, priv.tilePos);
    const int numLit = agent.applyLightScenery(op);
    enqueueMessage("Scenery lighting applied (%d lights)", numLit);
}

void MapTool::setYankMode(MapTool_YankMode::e yankMode)
{
    priv.yank.mode = yankMode;
    if (yankMode != MapTool_YankMode::TileBox)
    {
        priv.yank.tileBoxForming = false;
        lwlib_Zero(priv.yank.tileBox);
    }
}

bool MapTool::yankTile()
{
    Point2i pos;
    Vector2i span;
    MapTool_Map_t *map;
    lwlib_MapTool_Yank_t *yank;

    map = &priv.maps[priv.mapIndex];
    yank = &priv.yank;

    if (yank->mode == MapTool_YankMode::TileBox)
    {
        if (yank->tileBoxForming)
        {
            lwlib_box_upper(yank->tileBox) = priv.tilePos;
            yank->tileBox = box_normalize(yank->tileBox);
            yank->tileBoxForming = false;
        }

        pos = lwlib_box_lower(yank->tileBox);
        span = box_span(yank->tileBox);

        CA_CopyPlanes(yank->planes, 0, 0, map->planes, lwlib_X(pos), lwlib_Y(pos),
                      lwlib_X(span) + 1, lwlib_Y(span) + 1);
        CA_CopyPlane(yank->floorplane, 0, 0, map->floorplane, lwlib_X(pos), lwlib_Y(pos),
                     lwlib_X(span) + 1, lwlib_Y(span) + 1);
        CA_CopyPlane(yank->lightplane, 0, 0, map->lightplane, lwlib_X(pos), lwlib_Y(pos),
                     lwlib_X(span) + 1, lwlib_Y(span) + 1);
        CopyMapHeights(yank, 0, 0, map, lwlib_X(pos), lwlib_Y(pos), lwlib_X(span) + 1,
                       lwlib_Y(span) + 1);
    }
    else if (CURMAPSPOT_ISSOLID())
    {
#ifdef USE_FLOORCEILINGRENDER
        int tile = CURMAPSPOT(1);
        if (ED_ActorIsWallPatch(ed, tile))
        {
            setYankMode(MapTool_YankMode::WallPatch);
            priv.yank.wall = CURMAPSPOT(0);
            priv.yank.wallPatch = tile;
        }
        else
#endif
        {
            setYankMode(MapTool_YankMode::Wall);
            priv.yank.wall = CURMAPSPOT(0);
            priv.yank.floorceil = CURFLOORSPOT();
            priv.yank.light = CURLIGHTSPOT();
            priv.yank.height = {};
        }
    }
    else if (CURMAPSPOT(1) != 0)
    {
        setYankMode(MapTool_YankMode::Actor);
        priv.yank.actor = CURMAPSPOT(1);
        priv.yank.wall = CURMAPSPOT(0);
        priv.yank.height = {};
    }
    else
    {
        if (disp.floor)
            priv.yank.floorceil = (CURFLOORSPOT() & 0xff);
        else if (disp.ceil)
            priv.yank.floorceil = (CURFLOORSPOT() >> 8) & 0xff;
        priv.yank.light = CURLIGHTSPOT();
        setYankMode(MapTool_YankMode::FloorCeil);
        priv.yank.wall = CURMAPSPOT(0);
        priv.yank.height.v[priv.yank.height.FLOOR] = CURMAPHEIGHT(true);
        priv.yank.height.v[priv.yank.height.CEIL] = CURMAPHEIGHT(false);
    }
    return true;
}

bool MapTool::yankTileLightMode()
{
    Point2i pos;
    Vector2i span;
    MapTool_Map_t *map;
    lwlib_MapTool_Yank_t *yank;

    map = &priv.maps[priv.mapIndex];
    yank = &priv.yank;

    if (yank->mode == MapTool_YankMode::TileBox)
    {
        if (yank->tileBoxForming)
        {
            lwlib_box_upper(yank->tileBox) = priv.tilePos;
            yank->tileBox = box_normalize(yank->tileBox);
            yank->tileBoxForming = false;
        }

        pos = lwlib_box_lower(yank->tileBox);
        span = box_span(yank->tileBox);

        CA_CopyPlane(yank->lightplane, 0, 0, map->lightplane, lwlib_X(pos), lwlib_Y(pos),
                     lwlib_X(span) + 1, lwlib_Y(span) + 1);
    }
    else
    {
        setYankMode(MapTool_YankMode::LightLevel);
        priv.yank.light = CURLIGHTSPOT();
    }
    return true;
}

void MapTool::lockEditTile()
{
    if (priv.lockEdit.active)
    {
        priv.lockEdit = lwlib::lwlib_MapTool_LockEdit_t{};
        return;
    }
    auto oldyank = priv.yank;
    priv.nonPodData->yankTileCb();
    priv.lockEdit = lwlib::lwlib_MapTool_LockEdit_t{};
    if (static_cast<int>(priv.yank.mode) < MapTool_LockEditMode::Max)
    {
        priv.lockEdit.mode = static_cast<MapTool_LockEditMode::e>(priv.yank.mode);
        priv.lockEdit.wall = priv.yank.wall;
        priv.lockEdit.actor = priv.yank.actor;
        priv.lockEdit.floorceil = priv.yank.floorceil;
        priv.lockEdit.light = priv.yank.light;
        priv.lockEdit.active = true;
    }
    priv.yank = oldyank;
}

void MapTool::unlockEditTile() { priv.lockEdit = lwlib::lwlib_MapTool_LockEdit_t{}; }

bool MapTool::insertPicked(Picker_ObjType::e pickerObjType, int tile)
{
    int x, y;
    int vertical;
    MapTool_Map_t *map;
    int currentFloorceil;
    bool allowRecurse = false;

    map = &priv.maps[priv.mapIndex];

    switch (pickerObjType)
    {
        case Picker_ObjType::Wall:
            if (priv.lockEdit.active && priv.lockEdit.mode == MapTool_LockEditMode::Wall &&
                CURMAPSPOT(0) != priv.lockEdit.wall)
            {
                break;
            }
            CURMAPSPOT(0) = tile;
            CURMAPSPOT(1) = 0;
            CURFLOORSPOT() = FixUpFloorCeil(priv.tilePos, map->planes[0], map->floorplane);
            CURLIGHTSPOT() = FixUpFloorCeil(priv.tilePos, map->planes[0], map->lightplane);
            allowRecurse = true;
            break;
        case Picker_ObjType::Floor:
        case Picker_ObjType::Ceiling:
            currentFloorceil = (disp.ceil ? ((CURFLOORSPOT() & 0xff00) >> 8)
                                          : (disp.floor ? (CURFLOORSPOT() & 0xff) : 0));
            if (priv.lockEdit.active &&
                priv.lockEdit.mode == MapTool_LockEditMode::FloorCeil &&
                (currentFloorceil != priv.lockEdit.floorceil || CURMAPSPOT_ISSOLID()))
            {
                break;
            }
            if (CURMAPSPOT_ISSOLID())
            {
                removeSolidWall();
            }

            if (disp.floor)
            {
                CURFLOORSPOT() = (CURFLOORSPOT() & 0xff00) + tile;
            }
            else if (disp.ceil)
            {
                CURFLOORSPOT() = (CURFLOORSPOT() & 0xff) + (tile << 8);
            }
            allowRecurse = true;
            break;
#ifdef USE_FLOORCEILINGRENDER
        case Picker_ObjType::WallPatch:
            if (CURMAPSPOT_ISSOLID())
            {
                CURMAPSPOT(1) = tile + ED_GetTileInfo(ed)->firstWallPatchActor;
                CURFLOORSPOT() = 0; // TODO: Why?
            }
            break;
#endif
        case Picker_ObjType::StatActor:
            if (priv.lockEdit.active && priv.lockEdit.mode == MapTool_LockEditMode::Actor &&
                CURMAPSPOT(1) != priv.lockEdit.actor)
            {
                break;
            }
            if (!CURMAPSPOT_ISSOLID())
            {
                CURMAPSPOT(1) = ED_STATINFO[tile].actor;
            }
            allowRecurse = true;
            break;
        case Picker_ObjType::EnemyActor:
            if (!CURMAPSPOT_ISSOLID())
            {
                CURMAPSPOT(1) = vec_at(ED_Spawns(ed), tile).actor;
                allowRecurse = true;
            }
            break;
        case Picker_ObjType::Door:
            x = lwlib_X(priv.tilePos);
            y = lwlib_Y(priv.tilePos);

            vertical = -1;
            if (MAPSPOT_ISSOLID(x + 1, y) && MAPSPOT_ISSOLID(x - 1, y))
            {
                vertical = 1;
            }
            else if (MAPSPOT_ISSOLID(x, y + 1) && MAPSPOT_ISSOLID(x, y - 1))
            {
                vertical = 0;
            }

            if (vertical != -1)
            {
                if (CURMAPSPOT_ISSOLID())
                {
                    removeSolidWall();
                }

                CURMAPSPOT(0) = (tile * 2) + DOORTILE_FIRST + vertical;
                CURMAPSPOT(1) = 0;
            }
            break;
        case Picker_ObjType::Area:
            if (!CURMAPSPOT_ISSOLID())
            {
                CURMAPSPOT(0) = tile + AREATILE;
                allowRecurse = true;
            }
            break;
        default:
            break;
    }

    return allowRecurse;
}

void MapTool::pasteTileBox()
{
    Point2i pos;
    Vector2i span;
    MapTool_Map_t *map;
    lwlib_MapTool_Yank_t *yank;

    map = &priv.maps[priv.mapIndex];
    yank = &priv.yank;

    if (yank->tileBoxForming)
    {
        return;
    }

    pos = priv.tilePos;
    span = box_span(yank->tileBox);

    CA_CopyPlanes(map->planes, lwlib_X(pos), lwlib_Y(pos), yank->planes, 0, 0,
                  lwlib_X(span) + 1, lwlib_Y(span) + 1);
    CA_CopyPlane(map->floorplane, lwlib_X(pos), lwlib_Y(pos), yank->floorplane, 0, 0,
                 lwlib_X(span) + 1, lwlib_Y(span) + 1);
    CA_CopyPlane(map->lightplane, lwlib_X(pos), lwlib_Y(pos), yank->lightplane, 0, 0,
                 lwlib_X(span) + 1, lwlib_Y(span) + 1);
    CopyMapHeights(map, lwlib_X(pos), lwlib_Y(pos), yank, 0, 0, lwlib_X(span) + 1,
                   lwlib_Y(span) + 1);
}

void MapTool::pasteTileBoxLightMode()
{
    Point2i pos;
    Vector2i span;
    MapTool_Map_t *map;
    lwlib_MapTool_Yank_t *yank;

    map = &priv.maps[priv.mapIndex];
    yank = &priv.yank;

    if (yank->tileBoxForming)
    {
        return;
    }

    pos = priv.tilePos;
    span = box_span(yank->tileBox);

    CA_CopyPlaneCpt(map->lightplane, lwlib_X(pos), lwlib_Y(pos), yank->lightplane, 0, 0,
                    lwlib_X(span) + 1, lwlib_Y(span) + 1, priv.lightTileComponent);
}

bool MapTool::pasteTile()
{
    int currentFloorceil;
    MapTool_Map_t *map;
    bool allowRecurse = false;

    map = &priv.maps[priv.mapIndex];

    switch (priv.yank.mode)
    {
        case MapTool_YankMode::Wall:
            if (priv.lockEdit.active && priv.lockEdit.mode == MapTool_LockEditMode::Wall &&
                CURMAPSPOT(0) != priv.lockEdit.wall)
            {
                break;
            }
            CURMAPSPOT(0) = priv.yank.wall;
            CURMAPSPOT(1) = 0;
            CURFLOORSPOT() = priv.yank.floorceil;
            //CURLIGHTSPOT() = priv.yank.light;
            CURMAPHEIGHT(true) = CURMAPHEIGHT(false) = 0;
            allowRecurse = true;
            break;
        case MapTool_YankMode::Actor:
            if (priv.lockEdit.active && priv.lockEdit.mode == MapTool_LockEditMode::Actor &&
                CURMAPSPOT(1) != priv.lockEdit.actor)
            {
                break;
            }
            if (!CURMAPSPOT_ISSOLID())
            {
                CURMAPSPOT(1) = priv.yank.actor;
                if (priv.yank.wall == AMBUSHTILE)
                {
                    CURMAPSPOT(0) = AMBUSHTILE;
                }
            }
            allowRecurse = true;
            break;
        case MapTool_YankMode::FloorCeil:
            currentFloorceil = disp.ceil ? ((CURFLOORSPOT() & 0xff00) >> 8)
                                         : (disp.floor ? (CURFLOORSPOT() & 0xff) : 0);
            if (priv.lockEdit.active &&
                priv.lockEdit.mode == MapTool_LockEditMode::FloorCeil &&
                (currentFloorceil != priv.lockEdit.floorceil || CURMAPSPOT_ISSOLID()))
            {
                break;
            }
            if (CURMAPSPOT_ISSOLID())
            {
                removeSolidWall();
            }

            if (disp.ceil)
            {
                CURFLOORSPOT() = (CURFLOORSPOT() & 0xff) + (priv.yank.floorceil << 8);
            }
            else if (disp.floor)
            {
                CURFLOORSPOT() = (CURFLOORSPOT() & 0xff00) + priv.yank.floorceil;
            }
            CURMAPSPOT(0) = priv.yank.wall;
            //CURLIGHTSPOT() = priv.yank.light;
            CURMAPHEIGHT(true) = priv.yank.height.v[priv.yank.height.FLOOR];
            CURMAPHEIGHT(false) = priv.yank.height.v[priv.yank.height.CEIL];
            allowRecurse = true;
            break;
        case MapTool_YankMode::WallPatch:
            if (CURMAPSPOT_ISSOLID())
            {
                CURMAPSPOT(1) = priv.yank.wallPatch;
            }
            else
            {
                CURMAPSPOT(0) = priv.yank.wall;
                CURMAPSPOT(1) = priv.yank.wallPatch;
                CURFLOORSPOT() = 0;
            }
            break;
        case MapTool_YankMode::Picker:
            allowRecurse = insertPicked(priv.picker->getObjType(),
                                        priv.picker->tileSelector());
            break;
        case MapTool_YankMode::TileBox:
            pasteTileBox();
            break;
        default:
            break;
    }

    return allowRecurse;
}

void MapTool::fillPasteTile()
{
    int x, y;
    int filledTiles[MAPSIZE][MAPSIZE] = {{0}};
    x = priv.tilePos.v[0];
    y = priv.tilePos.v[1];

    auto oldPos = priv.tilePos;

    std::function<void(int, int)> recurse_fn;
    recurse_fn = [&](int x, int y) {
        if (TILEINMAP(x, y) && !filledTiles[x][y])
        {
            priv.tilePos = vec2i(x, y);
            const auto allowRecurse = priv.nonPodData->pasteTileCb();
            filledTiles[x][y] = 1;
            if (allowRecurse)
            {
                if (x > 0 && !filledTiles[x - 1][y])
                {
                    recurse_fn(x - 1, y);
                }
                if (x < MAPSIZE - 1 && !filledTiles[x + 1][y])
                {
                    recurse_fn(x + 1, y);
                }
                if (y > 0 && !filledTiles[x][y - 1])
                {
                    recurse_fn(x, y - 1);
                }
                if (y < MAPSIZE - 1 && !filledTiles[x][y + 1])
                {
                    recurse_fn(x, y + 1);
                }
            }
        }
    };
    recurse_fn(x, y);

    priv.tilePos = oldPos;
}

bool MapTool::pasteTileLightMode()
{
    MapTool_Map_t *map;
    bool allowRecurse = false;

    map = &priv.maps[priv.mapIndex];

    switch (priv.yank.mode)
    {
        case MapTool_YankMode::TileBox:
            pasteTileBoxLightMode();
            break;
        default: {
            auto &dest = CURLIGHTSPOT().at(priv.lightTileComponent);
            if (priv.lockEdit.active &&
                priv.lockEdit.mode == MapTool_LockEditMode::LightLevel &&
                dest != priv.lockEdit.light.at(priv.lightTileComponent))
            {
                break;
            }
            dest = priv.yank.light.at(priv.lightTileComponent);
            allowRecurse = true;
            break;
        }
    }

    return allowRecurse;
}

void MapTool::flipXyTileBox()
{
    lwlib_MapTool_Yank_t *yank;

    yank = &priv.yank;
    if (yank->mode != MapTool_YankMode::TileBox) return;

    Vector2i span;
    span = box_span(yank->tileBox);

    CA_FlipXyPlanes(yank->planes, lwlib_X(span) + 1, lwlib_Y(span) + 1);
    CA_FlipXyPlane(yank->floorplane, lwlib_X(span) + 1, lwlib_Y(span) + 1);
    CA_FlipXyPlane(yank->lightplane, lwlib_X(span) + 1, lwlib_Y(span) + 1);
    FlipXyMapHeights(yank, lwlib_X(span) + 1, lwlib_Y(span) + 1);
    std::swap(span.v[0], span.v[1]);
    yank->tileBox.p[1] = vec_add(yank->tileBox.p[0], span);
    logClipboardOperation("Transposed clipboard", false);
}

void MapTool::flipXTileBox()
{
    lwlib_MapTool_Yank_t *yank;

    yank = &priv.yank;
    if (yank->mode != MapTool_YankMode::TileBox) return;

    Vector2i span;
    span = box_span(yank->tileBox);

    FlipXPlanes(yank->planes, lwlib_X(span) + 1, lwlib_Y(span) + 1);
    FlipXPlane(yank->floorplane, lwlib_X(span) + 1, lwlib_Y(span) + 1);
    FlipXPlane(yank->lightplane, lwlib_X(span) + 1, lwlib_Y(span) + 1);
    FlipXMapHeights(yank, lwlib_X(span) + 1, lwlib_Y(span) + 1);
    logClipboardOperation("Flipped clipboard horizontally", false);
}

void MapTool::flipYTileBox()
{
    lwlib_MapTool_Yank_t *yank;

    yank = &priv.yank;
    if (yank->mode != MapTool_YankMode::TileBox) return;

    Vector2i span;
    span = box_span(yank->tileBox);

    FlipYPlanes(yank->planes, lwlib_X(span) + 1, lwlib_Y(span) + 1);
    FlipYPlane(yank->floorplane, lwlib_X(span) + 1, lwlib_Y(span) + 1);
    FlipYPlane(yank->lightplane, lwlib_X(span) + 1, lwlib_Y(span) + 1);
    FlipYMapHeights(yank, lwlib_X(span) + 1, lwlib_Y(span) + 1);
    logClipboardOperation("Flipped clipboard vertically", false);
}

void MapTool::removeTile()
{
    MapTool_Map_t *map;

    map = &priv.maps[priv.mapIndex];

    if (CURMAPSPOT_ISSOLID() || CURMAPSPOT(0) == AMBUSHTILE)
    {
        removeSolidWall();
    }
    else
    {
        CURMAPSPOT(1) = 0;
    }
}

// Compare once at the user command boundary. Some tools also update
// neighboring tiles, and the paste callbacks return flood-fill traversal rules.
template <typename Edit>
static bool MapTool_ApplyMapEdit(const MapTool_Map_t &map, const Edit &edit)
{
    unsigned char before[sizeof(map)];
    std::memcpy(before, &map, sizeof(map));
    edit();
    return std::memcmp(before, &map, sizeof(map)) != 0;
}

void MapTool::logTileOperation(const char *action, Point2i position, int width, int height) const
{
    const char *mode = priv.tilesetMode ? "tileset" :
        (priv.planeEditMode == MapTool_PlaneEditMode::Light ? "lighting" : "tiles");
    SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION,
                "MapTool: %s map=%d x=%d y=%d width=%d height=%d mode=%s",
                action, priv.mapIndex + 1, position.v[0], position.v[1], width, height, mode);
}

void MapTool::logClipboardOperation(const char *action, bool paste) const
{
    if (priv.tilesetMode)
    {
        logTileOperation(action, tilesetCorner(),
                         priv.tilesetBounds.p[1].v[0], priv.tilesetBounds.p[1].v[1]);
    }
    else if (priv.yank.mode == MapTool_YankMode::TileBox)
    {
        const auto span = box_span(priv.yank.tileBox);
        const auto position = paste ? priv.tilePos : lwlib_box_lower(priv.yank.tileBox);
        const int width = paste ? std::min(span.v[0] + 1, MAPSIZE - position.v[0]) : span.v[0] + 1;
        const int height = paste ? std::min(span.v[1] + 1, MAPSIZE - position.v[1]) : span.v[1] + 1;
        logTileOperation(action, position, width, height);
    }
    else
    {
        logTileOperation(action, priv.tilePos);
    }
}

void MapTool::logPickerInsert(Picker_ObjType::e type, int tile) const
{
    const char *item;
    switch (type)
    {
        case Picker_ObjType::Wall: item = "wall"; break;
        case Picker_ObjType::Floor: item = "floor"; break;
        case Picker_ObjType::Ceiling: item = "ceiling"; break;
        case Picker_ObjType::WallPatch: item = "wall patch"; break;
        case Picker_ObjType::StatActor: item = "static actor"; break;
        case Picker_ObjType::EnemyActor: item = "enemy actor"; break;
        case Picker_ObjType::Door: item = "door"; break;
        case Picker_ObjType::Area: item = "area"; break;
        default: item = "picker item"; break;
    }

    SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "MapTool: Inserted %s item=%d map=%d x=%d y=%d",
                item, tile, priv.mapIndex + 1, priv.tilePos.v[0], priv.tilePos.v[1]);
}

void MapTool::cutTile()
{
    yankTile();
    if (MapTool_ApplyMapEdit(priv.maps[priv.mapIndex], [this] { removeTile(); }))
        logTileOperation("Cut tile", priv.tilePos);
}

void MapTool::tileManip()
{
    MapTool_Map_t *map;

    if (!TILEINMAP(lwlib_X(priv.tilePos), lwlib_Y(priv.tilePos)))
    {
        return;
    }

    map = &priv.maps[priv.mapIndex];

    auto &copyCommandActive = priv.nonPodData->copyCommandActive;
    if (priv.commandSet.yankTile->pending())
    {
        if (priv.nonPodData->yankTileCb() && !copyCommandActive)
        {
            logClipboardOperation("Copied", false);
            copyCommandActive = true;
        }
    }
    else
    {
        copyCommandActive = false;
    }

    if (priv.commandSet.pasteTile->pending() &&
        MapTool_ApplyMapEdit(*map, [this] { priv.nonPodData->pasteTileCb(); }))
    {
        if (!priv.tilesetMode && priv.planeEditMode == MapTool_PlaneEditMode::Normal &&
            priv.yank.mode == MapTool_YankMode::Picker)
            logPickerInsert(priv.picker->getObjType(), priv.picker->tileSelector());
        else
            logClipboardOperation("Pasted", true);
    }
    if (priv.commandSet.lockEditTile->pending())
    {
        lockEditTile();
    }
    if (priv.commandSet.unlockEditTile->pending())
    {
        unlockEditTile();
    }
    if (priv.commandSet.fillPasteTile->pending() &&
        MapTool_ApplyMapEdit(*map, [this] { fillPasteTile(); }))
    {
        SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "MapTool: Filled map=%d seed=(%d,%d)",
                    priv.mapIndex + 1, priv.tilePos.v[0], priv.tilePos.v[1]);
    }
    if (priv.commandSet.fixUpFloors->pending() &&
        MapTool_ApplyMapEdit(*map, [this] { fixUpFloors(); }))
    {
        logTileOperation("Fixed floors and ceilings", vec2i(0, 0), map->width, map->height);
    }
    if (priv.commandSet.pushWall->pending() && CURMAPSPOT(1) != PUSHABLETILE)
    {
        CURMAPSPOT(1) = PUSHABLETILE;
        logTileOperation("Set pushwall", priv.tilePos);
    }
    if (priv.commandSet.ambush->pending() && CURMAPSPOT(0) != AMBUSHTILE)
    {
        CURMAPSPOT(0) = AMBUSHTILE;
        logTileOperation("Set ambush tile", priv.tilePos);
    }
    if (priv.commandSet.flipXyTileBox->pending())
    {
        priv.nonPodData->flipXyTileBoxCb();
    }
    if (priv.commandSet.flipXTileBox->pending())
    {
        priv.nonPodData->flipXTileBoxCb();
    }
    if (priv.commandSet.flipYTileBox->pending())
    {
        priv.nonPodData->flipYTileBoxCb();
    }
}

static void MapTool_AppendTileInfo(char *buffer, size_t bufferSize, const char *format, ...)
{
    const size_t used = strlen(buffer);
    if (used >= bufferSize)
    {
        return;
    }

    va_list args;
    va_start(args, format);
    vsnprintf(buffer + used, bufferSize - used, format, args);
    va_end(args);
}

void MapTool::drawTileInfo()
{
    int tile;
    int type;
    word maptile;
    MapTool_Map_t *map;
    ED_Spawn_t *spawn;

    priv.tileInfoBuffer[0] = '\0';

#ifndef USE_IMGUI
    if (priv.edit->isActive())
    {
        return;
    }
#endif

    map = &priv.maps[priv.mapIndex];

    maptile = CURMAPSPOT(1);

    type = ED_ActorStatInfo(ed, maptile);
    if (type != -1)
    {
        MapTool_AppendTileInfo(priv.tileInfoBuffer, sizeof(priv.tileInfoBuffer),
                               "statInfo.name: \"%s\"\n", ED_STATINFO[type].name.v);
    }

    spawn = ED_ActorSpawn(ed, maptile);
    if (spawn != NULL)
    {
        MapTool_AppendTileInfo(priv.tileInfoBuffer, sizeof(priv.tileInfoBuffer),
                               "spawn.enemyName: \"%s\"\n", spawn->enemyName.v);
    }
    if (spawn != NULL && spawn->skill > 0 && spawn->skill < 4)
    {
        const char *skillNames[4] = {"baby", "easy", "medium", "hard"};
        MapTool_AppendTileInfo(priv.tileInfoBuffer, sizeof(priv.tileInfoBuffer),
                               "spawn.skill: \"%s\"\n", skillNames[spawn->skill]);
    }

    if (!CURMAPSPOT_ISSOLID())
    {
        maptile = CURMAPSPOT(0);
        if (maptile >= AREATILE && maptile < AREATILE + NUMAREAS)
        {
            MapTool_AppendTileInfo(priv.tileInfoBuffer, sizeof(priv.tileInfoBuffer),
                                   "areaCode: %d\n", maptile - AREATILE);
        }
#ifdef USE_DIAGWALLS
        if (maptile >= 256)
        {
            MapTool_AppendTileInfo(priv.tileInfoBuffer, sizeof(priv.tileInfoBuffer),
                                   "walltile: %d\n", maptile & 0xff);
            MapTool_AppendTileInfo(priv.tileInfoBuffer, sizeof(priv.tileInfoBuffer),
                                   "diagtile: %d\n", maptile >> 8);
        }
#endif
    }
    else
    {
        maptile = CURMAPSPOT(0);
        MapTool_AppendTileInfo(priv.tileInfoBuffer, sizeof(priv.tileInfoBuffer),
                               "tile: %d\n", maptile);
    }

    if (lwlib_X(priv.tilePos) == 0 && lwlib_Y(priv.tilePos) == 0)
    {
        tile = MAPSPOT(0, 0, 0);
        MapTool_AppendTileInfo(priv.tileInfoBuffer, sizeof(priv.tileInfoBuffer),
                               "fog color index: %d\n"
                               "fog strength: %d\n",
                               tile & 0xff, (tile & 0xff00) >> 8);
    }

    if (priv.agentStatusBuffer[0] != '\0')
    {
        MapTool_AppendTileInfo(priv.tileInfoBuffer, sizeof(priv.tileInfoBuffer),
                               "agent: %s\n", priv.agentStatusBuffer);
    }

    auto &loggedStatus = priv.nonPodData->loggedAgentStatus;
    if (!Session::active())
        loggedStatus.clear();
    else if (loggedStatus != priv.agentStatusBuffer)
    {
        loggedStatus = priv.agentStatusBuffer;
        Session::message(loggedStatus.c_str());
    }
}

void MapTool::drawTileInfoLightMode()
{
    MapTool_Map_t *map;

    priv.tileInfoBuffer[0] = '\0';

#ifndef USE_IMGUI
    if (priv.edit->isActive())
    {
        return;
    }
#endif

    map = &priv.maps[priv.mapIndex];

    MapTool_AppendTileInfo(priv.tileInfoBuffer, sizeof(priv.tileInfoBuffer),
                           "shaded(s): %s\n", priv.isShadedLightMode ? "Yes" : "No");

    MapTool_AppendTileInfo(priv.tileInfoBuffer, sizeof(priv.tileInfoBuffer),
                           "component(t): %s\n",
                           MapTool_LightTileComponent_Str[priv.lightTileComponent]);

    const int ind = priv.lightTileComponent;
    const MapTool_LightLevel_t level = CURLIGHTSPOT();
    MapTool_AppendTileInfo(priv.tileInfoBuffer, sizeof(priv.tileInfoBuffer), "(%d,%d)\n",
                           level.at(ind).first, level.at(ind).second);
}

void MapTool::drawTileCursor()
{
    int i;
    Point2f pos;
    Point2f size;

    const int grid = priv.grid;

    const Point2i tilesetAnchor = tilesetCorner();

    for (i = 0; i < 2; i++)
    {
        lwlib_C(pos, i) = (lwlib_C(tilesetAnchor, i) +
                           (lwlib_C(priv.tileMove, i) * priv.tilesetBounds.p[1].v[i]) -
                           (priv.tileCursorSize / 2)) *
                          grid;
        lwlib_C(size, i) = priv.tileCursorSize * grid;
    }

    priv.gl->drawBox((int)lwlib_X(pos), (int)lwlib_Y(pos), (int)lwlib_X(size),
                     (int)lwlib_Y(size), GAMEPAL_RGBA(LWLIB_MAPTOOL_BLUE, 0), BOX_USE_LINES, 0);
}

void MapTool::drawTileBox()
{
    int x, y, w, h;
    Box2i box;
    Point2i pos;
    Vector2i span;
    lwlib_MapTool_Yank_t *yank;

    yank = &priv.yank;
    const int grid = priv.grid;

    if (yank->mode != MapTool_YankMode::TileBox)
    {
        return;
    }

    box = box_normalize(yank->tileBox);
    pos = lwlib_box_lower(box);
    span = box_span(box);

    if (yank->tileBoxForming)
    {
        x = lwlib_X(pos);
        y = lwlib_Y(pos);
    }
    else
    {
        x = lwlib_X(priv.tilePos);
        y = lwlib_Y(priv.tilePos);
    }
    w = lwlib_X(span) + 1;
    h = lwlib_Y(span) + 1;

#ifdef SDL_TRUE_COLOR
    priv.gl->drawBox(x * grid, y * grid, w * grid, h * grid,
                     GAMEPAL_RGBA(LWLIB_MAPTOOL_WHITE, yank->tileBoxForming ? 128 : 192),
                     false, 0);
#endif
    priv.gl->drawBox(x * grid, y * grid, w * grid, h * grid,
                     GAMEPAL_RGBA(LWLIB_MAPTOOL_WHITE, 0), true, 0);
}

Img_t MapTool::captionImg(const std::string &str)
{
    const std::string caption = str;
    Img_t img = NULL;

    static std::map<std::string, Img_t> m;
    if (m.find(caption) != m.end())
    {
        img = m[caption];
    }
    else
    {
        uint8_t *data = (uint8_t *)malloc(TEXTURESIZE * TEXTURESIZE);
        CHECKMALLOCRESULT(data);
        memset(data, 0xff, TEXTURESIZE * TEXTURESIZE);

        int yoff = 0;
        PM_RenderText(caption, data, yoff);

        img = new Img();
        img->fromSource(data, TEXTURESIZE, TEXTURESIZE, 1, TEXTURESIZE, true, gamepal);
        img->expandPalette(true);

        m[caption] = img;
    }

    return img;
}

void MapTool::drawTiles()
{
    int type;
    int tile;
    word maptile;
    int x, y;
    Img_t img;
    Gl *gl;
    Point2i pos;
    Vector2i span;
    const ED_Spawn_t *spawn;
    lwlib_MapTool_Yank_t *yank;
    lwlib_MapTool_DrawCache_t *map;
    Point2i pan, p1, p2, glDims;

    map = &priv.drawCache;
    yank = &priv.yank;

    const bool isTilesetMap =
        priv.mapIndex >= 0 && priv.mapIndex < vec_size(priv.rawMapEntrySeq) &&
        vec_at(priv.rawMapEntrySeq, priv.mapIndex).isTileset;

    const bool inLightMode = (priv.planeEditMode == MapTool_PlaneEditMode::Light);

    auto isValidAreaTile = [map](int x, int y) {
        if (!TILEINMAP(x, y)) return false;
        const auto tile = MAPSPOT(x, y, 0);
        return tile == AMBUSHTILE || (tile >= AREATILE && tile <= AREATILE + NUMAREAS);
    };
    auto getNearValidAreaTile = [map, isValidAreaTile](int x, int y) {
        for (auto corner : CORNERS)
        {
            if (isValidAreaTile(x + corner.x, y + corner.y))
                return MAPSPOT(x + corner.x, corner.y + y, 0);
        }
        return word{};
    };

    lwlib_Copy(map->planes, priv.maps[priv.mapIndex].planes);
    lwlib_Copy(map->heightPlane, priv.maps[priv.mapIndex].heightPlane);
    lwlib_Copy(map->floorplane, priv.maps[priv.mapIndex].floorplane);
    lwlib_Copy(map->lightplane, priv.maps[priv.mapIndex].lightplane);

    const bool boxFormed = (yank->mode == MapTool_YankMode::TileBox && !yank->tileBoxForming);
    if (priv.tilesetMode)
    {
        const auto tileset_corner = tilesetCorner();
        const auto tileset_bounds = priv.tilesetBounds;
        const int tileset_w = tileset_bounds.p[1].v[0];
        const int tileset_h = tileset_bounds.p[1].v[1];

        for (int layer_index = 0; layer_index < MapTool_TilesetLayer::Max; ++layer_index)
        {
            const auto layer = static_cast<MapTool_TilesetLayer::e>(layer_index);
            if (!yank->tilesetTargetLayers[layer])
            {
                continue;
            }

            MapTool_Word_t *plane = (layer == MapTool_TilesetLayer::Floors)
                                        ? map->floorplane
                                        : map->planes[layer_index];
            for (int tile_y = 0; tile_y < tileset_h; ++tile_y)
            {
                const auto key_start = yank->tileset[MapTool_TilesetLayer::Walls].data() +
                                       tile_y * MapTool_Const::TilesetStride;
                const auto layer_start = yank->tileset[layer].data() +
                                         tile_y * MapTool_Const::TilesetStride;
                const int map_y = tileset_corner.v[1] + tile_y;
                if (map_y < 0 || map_y >= MapTool_Const::MapSize)
                {
                    continue;
                }

                for (int tile_x = 0; tile_x < tileset_w; ++tile_x)
                {
                    const int map_x = tileset_corner.v[0] + tile_x;
                    if (map_x < 0 || map_x >= MapTool_Const::MapSize || key_start[tile_x] == 0)
                    {
                        continue;
                    }

                    plane[map_y * MapTool_Const::MapSize + map_x] = layer_start[tile_x];
                }
            }
        }
    }
    else if (inLightMode && boxFormed)
    {
        pos = priv.tilePos;
        span = box_span(yank->tileBox);

        CA_CopyPlane(map->lightplane, lwlib_X(pos), lwlib_Y(pos), yank->lightplane, 0, 0,
                     lwlib_X(span) + 1, lwlib_Y(span) + 1);
    }
    else if (boxFormed)
    {
        pos = priv.tilePos;
        span = box_span(yank->tileBox);

        CA_CopyPlanes(map->planes, lwlib_X(pos), lwlib_Y(pos), yank->planes, 0, 0,
                      lwlib_X(span) + 1, lwlib_Y(span) + 1);
        CA_CopyPlane(map->floorplane, lwlib_X(pos), lwlib_Y(pos), yank->floorplane, 0, 0,
                     lwlib_X(span) + 1, lwlib_Y(span) + 1);
        CA_CopyPlane(map->lightplane, lwlib_X(pos), lwlib_Y(pos), yank->lightplane, 0, 0,
                     lwlib_X(span) + 1, lwlib_Y(span) + 1);
        CopyMapHeights(map, lwlib_X(pos), lwlib_Y(pos), yank, 0, 0, lwlib_X(span) + 1,
                       lwlib_Y(span) + 1);
    }

    gl = priv.gl;

    const int grid = priv.grid;

    p1 = vec2i(0, 0);
    p2 = vec2i(MAPSIZE, MAPSIZE);
    if (grid != 0)
    {
        pan = vec2f_int(vec2f(lwlib_ExpandVector2(priv.pan)));
        pan = vec_divide(pan, grid);
        pan = vec_neg(pan);

        glDims = getActiveViewDims();

        p1 = pan;
        p2 = vec_add(p1, vec_divide(glDims, grid));
        p2 = vec_add(p2, vec2i(2, 2));

        p1 = vec_clip_minmax(p1, vec2i(0, 0), vec2i(MAPSIZE, MAPSIZE));
        p2 = vec_clip_minmax(p2, vec2i(0, 0), vec2i(MAPSIZE, MAPSIZE));
    }

    bool lockeditmap[MAPSIZE][MAPSIZE];
    for (y = lwlib_Y(p1); y < lwlib_Y(p2); y++)
    {
        for (x = lwlib_X(p1); x < lwlib_X(p2); x++)
        {
            lockeditmap[x][y] = false;
            if (priv.lockEdit.active && priv.lockEdit.mode != MapTool_LockEditMode::LightLevel)
            {
                const int floorceil = disp.ceil ? ((FLOORSPOT(x, y) & 0xff00) >> 8)
                                                : (disp.floor ? (FLOORSPOT(x, y) & 0xff) : 0);
                const bool matching_wall = (priv.lockEdit.mode == MapTool_LockEditMode::Wall &&
                                            MAPSPOT(x, y, 0) == priv.lockEdit.wall);
                const bool matching_actor =
                    (priv.lockEdit.mode == MapTool_LockEditMode::Actor &&
                     MAPSPOT(x, y, 1) == priv.lockEdit.actor);
                const bool matching_floorceil =
                    (priv.lockEdit.mode == MapTool_LockEditMode::FloorCeil &&
                     floorceil == priv.lockEdit.floorceil &&
                     (!MAPSPOT_ISSOLID(x, y) || MAPSPOT_ISDOOR(x, y)));
                if (matching_wall || matching_actor || matching_floorceil)
                {
                    lockeditmap[x][y] = true;
                }
            }
        }
    }

    for (y = lwlib_Y(p1); y < lwlib_Y(p2); y++)
    {
        for (x = lwlib_X(p1); x < lwlib_X(p2); x++)
        {
            int triangle = 0;
            lwlib::Point4b drawcolor = vec4b(255, 255, 255, 255);
            lwlib::Point4b flatdrawcolor = vec4b(128, 128, 128, 255);
            lwlib::Point4b trianglecolor = vec4b(255, 255, 255, 255);
            if (inLightMode)
            {
                const auto tile = PLANESPOT(x, y, map->lightplane);
                drawcolor = flatdrawcolor =
                    getLightTileDrawColor(tile, MapTool_LightTileComponent::Ambient);

                const uint8_t litshape = tile.at(MapTool_LightTileComponent::Lit).second;
                if (litshape == 1)
                {
                    drawcolor = flatdrawcolor =
                        getLightTileDrawColor(tile, MapTool_LightTileComponent::Lit);
                }
                else if (litshape != 0)
                {
                    triangle = static_cast<int>(litshape) - 1;
                    if(triangle == 2)
                        triangle = 3;
                    else if(triangle == 3)
                        triangle = 2;
                    trianglecolor =
                        getLightTileDrawColor(tile, MapTool_LightTileComponent::Lit);
                }
            }

            maptile = MAPSPOT(x, y, 0);

#ifdef USE_DIAGWALLS
            const bool diagwall = (maptile >= 256) != 0;
            int diagarea = 0;
            int diagquadrant = 0;
            if (diagwall)
            {
                static const int a[][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
                int k = 0;
                for (k = 0; k < 4; k++)
                {
                    const int ktile = MAPSPOT(x + a[k][0], y + a[k][1], 0);
                    if (ktile > AREATILE && ktile < AREATILE + NUMAREAS)
                    {
                        diagarea = ktile - AREATILE;
                        break;
                    }
                }

                if (MAPSPOT_ISSOLID(x + 1, y) && MAPSPOT_ISSOLID(x, y + 1))
                    diagquadrant = 2;
                else if (MAPSPOT_ISSOLID(x - 1, y) && MAPSPOT_ISSOLID(x, y + 1))
                    diagquadrant = 3;
                else if (MAPSPOT_ISSOLID(x - 1, y) && MAPSPOT_ISSOLID(x, y - 1))
                    diagquadrant = 0;
                else  // MAPSPOT_ISSOLID(x+1,y) && MAPSPOT_ISSOLID(x,y-1)
                    diagquadrant = 1;
            }
#else
            const bool diagwall = false;
            const int diagarea = 0;
#endif

            if (inLightMode)
            {
                // do not draw areas in light mode
            }
            else if ((maptile > AREATILE && maptile < AREATILE + NUMAREAS) || diagwall)
            {
#ifdef USE_NBHEIGHTS
                const auto floorheight = MAPHEIGHT(x, y, disp.floor);
                const auto offsetx = -(floorheight * grid / 32);
                const auto offsety = offsetx;
#else
                const auto offsetx = 0;
                const auto offsety = 0;
#endif

                const int area = (diagwall ? diagarea : maptile - AREATILE);
                const uint32_t areacol = area * 0x1000000 / NUMAREAS;

#ifdef USE_NBFLOORS
                img = ED_ExtTextureImg(ed, maptile - AREATILE, boost::none, true, disp.ceil);
                if (img != nullptr)
                {
                    gl->setCurColor(vec4b(128, 128, 128, 255));
                    img->drawScaled(gl, x * grid + offsetx, y * grid + offsety, grid, grid,
                                    true, 0);
                    gl->resetCurColor();
                }
                else
#endif
                {
                    priv.gl->drawBox(x * grid + offsetx, y * grid + offsety, grid, grid,
                                     vec4b(areacol & 0xff, (areacol & 0xff00) >> 8,
                                           (areacol & 0xff0000) >> 16, 128),
                                     BOX_USE_LINES, 0);
                }
#ifdef USE_NBHEIGHTS
                auto edge_col = vec4b(areacol & 0xff, (areacol & 0xff00) >> 8,
                                      (areacol & 0xff0000) >> 16, 128);
                // top edge
                if (y > 0 && floorheight != MAPHEIGHT(x, y - 1, disp.floor))
                {
                    priv.gl->drawLine(x * grid + offsetx, y * grid + offsety,
                                      x * grid + offsetx + grid, y * grid + offsety, edge_col);
                }
                // left edge
                if (x > 0 && floorheight != MAPHEIGHT(x - 1, y, disp.floor))
                {
                    priv.gl->drawLine(x * grid + offsetx, y * grid + offsety,
                                      x * grid + offsetx, y * grid + offsety + grid, edge_col);
                }
                // right edge
                if (x < MAPSIZE - 1 && floorheight != MAPHEIGHT(x + 1, y, disp.floor))
                {
                    priv.gl->drawLine(x * grid + offsetx + grid, y * grid + offsety,
                                      x * grid + offsetx + grid, y * grid + offsety + grid,
                                      edge_col);
                }
                // bottom edge
                if (y < MAPSIZE - 1 && floorheight != MAPHEIGHT(x, y + 1, disp.floor))
                {
                    priv.gl->drawLine(x * grid + offsetx, y * grid + offsety + grid,
                                      x * grid + offsetx + grid, y * grid + offsety + grid,
                                      edge_col);
                }
#endif
            }

            tile = 0;
            maptile = FLOORSPOT(x, y);
            if (disp.ceil)
            {
                tile = maptile >> 8;
            }
            else if (disp.floor)
            {
                tile = maptile & 0xff;
            }

            if (tile != 0 && !MAPSPOT_ISSOLID(x, y) &&
                (img = ED_ExtTextureImg(ed, tile, std::nullopt, true, disp.ceil)))
            {
                gl->setCurColor(flatdrawcolor);
                img->drawScaled(gl, x * grid, y * grid, grid, grid, true, 0);
                gl->resetCurColor();
                if (triangle)
                {
                    gl->setCurColor(trianglecolor);
                    img->drawScaled(gl, x * grid, y * grid, grid, grid, true, triangle);
                    gl->resetCurColor();
                }
            }
            else if (tile != 0 && !MAPSPOT_ISSOLID(x, y))
            {
                gl->setCurColor(flatdrawcolor);

                img = priv.tileViewer->getTileImg(tile);
                if (img != NULL)
                {
                    img->drawScaled(gl, x * grid, y * grid, grid, grid, false, 0);
                }

                gl->resetCurColor();
                if (triangle)
                {
                    gl->setCurColor(trianglecolor);
                    if (img != NULL)
                    {
                        img->drawScaled(gl, x * grid, y * grid, grid, grid, false, triangle);
                    }
                    gl->resetCurColor();
                }
            }

            maptile = MAPSPOT(x, y, 0);
            if (maptile >= DOORTILE_FIRST && maptile <= DOORTILE_LAST)
            {
                const int lock = (maptile - DOORTILE_FIRST) / 2;
                const word doorThemeTile = MAPSPOT(MAPSIZE - 1, MAPSIZE - 1, 0);
                bool transparent = false;
                img = priv.tileViewer->getDoorImg(maptile, doorThemeTile, transparent);

                gl->setCurColor(drawcolor);

                if (img != NULL)
                {
                    img->drawScaled(gl, x * grid, y * grid, grid, grid, transparent, 0);
                }

                // display gold/silver key over door
                img = NULL;
                if (lock == 1)
                {
                    img = ED_ExtSprImg(ed, "SPR_STAT_20");
                }
                else if (lock == 2)
                {
                    img = ED_ExtSprImg(ed, "SPR_STAT_21");
                }
                if (img != NULL)
                {
                    img->drawScaled(gl, x * grid, y * grid, grid, grid, true, 0);
                }

                gl->resetCurColor();
            }
            else if (((maptile > 0 && maptile < AMBUSHTILE) || maptile >= 256) &&
                     (isTilesetMap || getNearValidAreaTile(x, y) != 0))
            {
                tile = maptile;
#ifndef USE_NOELEVATORS
                // elevator sides fix
                tile &= ~0x40;
#endif

                // TODO: use vertwall if only vertical wall would be visible on
                // this tile
                tile = horizwall[(byte)tile];

#ifndef USE_NOELEVATORS
                // elevator switch fix
                tile = (tile == 42 ? 41 : tile);
#endif
                gl->setCurColor(drawcolor);

#ifdef USE_DIAGWALLS
                maptile = MAPSPOT(x, y, 0);
                if (maptile >= 256)
                {
                    img = priv.tileViewer->getDiagWallImg(horizwall[maptile & 0xff] * 4 +
                                                          diagquadrant);
                    if (img != NULL)
                    {
                        img->drawScaled(gl, x * grid, y * grid, grid, grid, true, 0);
                    }
                }
                else
                {
                    img = priv.tileViewer->getTileImg(tile);
                    if (img != NULL)
                    {
                        img->drawScaled(gl, x * grid, y * grid, grid, grid, false, 0);
                    }
                }
#else
                std::optional<bool> vertwall = std::nullopt;
                if (maptile == 21)
                {
                    vertwall = false;
                    if (!MAPSPOT_ISSOLID(x - 1, y) || !MAPSPOT_ISSOLID(x + 1, y))
                        vertwall = true;
                }
                img = ED_ExtTextureImg(ed, maptile, vertwall);
                if (img == nullptr)
                {
                    img = priv.tileViewer->getTileImg(tile);
                }
                if (img != NULL)
                {
                    img->drawScaled(gl, x * grid, y * grid, grid, grid, true, 0);
                }
#endif

#ifdef USE_FLOORCEILINGRENDER
                maptile = MAPSPOT(x, y, 1);
                if (ED_ActorIsWallPatch(ed, maptile))
                {
                    tile = horizwall[ED_ActorToWallPatch(ed, maptile)];
                    img = priv.tileViewer->getTileImg(tile);
                    if (img != NULL)
                    {
                        img->drawScaled(gl, x * grid, y * grid, grid, grid, true, 0);
                    }
                }
#endif
                gl->resetCurColor();
            }
            else if (!inLightMode && maptile == AMBUSHTILE)
            {
                priv.gl->drawBox(x * grid, y * grid, grid, grid,
                                 GAMEPAL_RGBA(LWLIB_MAPTOOL_ORANGE, 128), BOX_USE_LINES, 0);
            }

            maptile = MAPSPOT(x, y, 1);

            type = ED_ActorStatInfo(ed, maptile);
            if (type != -1)
            {
                const auto mrkid = ED_STATINFO[type].nbMrkId;
                img = ED_ExtSprImg(ed, ED_STATINFO[type].picnum.v, mrkid);

                if (img == NULL && ED_SPR(ED_STATINFO[type].picnum) != -1)
                {
                    tile = ED_SPR(ED_STATINFO[type].picnum) + PMSpriteStart;
                    img = priv.tileViewer->getTileImg(tile);
                }
                // card #1 "For objects with no art available display text name
                // instead"
                if (img == NULL)
                {
                    img = captionImg(ED_STATINFO[type].picnum.v);
                }

                gl->setCurColor(drawcolor);

                if (img != NULL)
                {
                    img->drawScaled(gl, x * grid, y * grid, grid, grid, true, 0);
                }

                gl->resetCurColor();
            }

            spawn = ED_ActorSpawn(ed, maptile);
            if (spawn != NULL)
            {
                img = ED_ExtSprImg(ed, spawn->startState.v, spawn->nbMrkId);

                tile = ED_SPR(spawn->startState);
                if (tile != -1)
                {
                    tile += PMSpriteStart;
                }
                else
                {
                    tile = PMSpriteStart;
                }

                if (img == NULL)
                {
                    img = priv.tileViewer->getTileImg(tile);
                }

                gl->setCurColor(drawcolor);

                if (img != NULL)
                {
                    img->drawScaled(gl, x * grid, y * grid, grid, grid, true, 0);
                }

                if (!inLightMode && spawn->dir >= 0 && spawn->dir < 4)
                {
                    Point4b col = vec4b(0, 0xff, 0, 0xc0);
                    if (spawn->skill > 0 && spawn->skill < 4)
                    {
                        Point4b skillCols[4] = {
                            vec4b(0, 0xff, 0, 0xc0),     // baby
                            vec4b(0, 0xff, 0, 0xc0),     // easy
                            vec4b(0xff, 0xa5, 0, 0xc0),  // normal
                            vec4b(0xff, 0, 0, 0xc0),     // hard
                        };
                        col = skillCols[spawn->skill];
                    }

                    gl->drawBoxArrow(x * grid + (grid / 2), y * grid + (grid / 2), grid / 4,
                                     grid / 8, grid / 4, col, spawn->dir);
                }

                gl->resetCurColor();
            }

            if (!inLightMode && maptile >= ICONARROWS && maptile < ICONARROWS + NUMICONARROWS)
            {
                gl->drawBoxArrow(x * grid + (grid / 2), y * grid + (grid / 2), grid / 4,
                                 grid / 8, 0, vec4b(0xff, 0xff, 0xff, 0xc0),
                                 (maptile - ICONARROWS) * 0.5);
            }
            else if (!inLightMode && maptile == PUSHABLETILE)
            {
                priv.gl->drawBox(x * grid, y * grid, grid, grid,
                                 GAMEPAL_RGBA(LWLIB_MAPTOOL_OTHER, 128), BOX_USE_LINES, 0);
            }
            // card #1 "For objects with no art available display text name
            // instead"
            else if (!inLightMode && spawn == NULL && type == -1 && maptile != 0)
            {
                std::stringstream ss;
                ss << maptile;
                img = captionImg(ss.str());
                img->drawScaled(gl, x * grid, y * grid, grid, grid, true, 0);
            }

            if (PathFinder::travat[x][y])
            {
                priv.gl->drawBox(x * grid, y * grid, grid, grid,
                                 GAMEPAL_RGBA(LWLIB_MAPTOOL_OTHER, 128), BOX_USE_LINES, 0);
            }

            if (priv.lockEdit.active)
            {
                auto edge_col = GAMEPAL_RGBA(LWLIB_MAPTOOL_GOLD, 128);
                const auto status = lockeditmap[x][y];
                // top edge
                if (y > 0 && status != lockeditmap[x][y - 1])
                {
                    priv.gl->drawLine(x * grid, y * grid, x * grid + grid, y * grid, edge_col);
                }
                // left edge
                if (x > 0 && status != lockeditmap[x - 1][y])
                {
                    priv.gl->drawLine(x * grid, y * grid, x * grid, y * grid + grid, edge_col);
                }
                // right edge
                if (x < MAPSIZE - 1 && status != lockeditmap[x + 1][y])
                {
                    priv.gl->drawLine(x * grid + grid, y * grid, x * grid + grid,
                                      y * grid + grid, edge_col);
                }
                // bottom edge
                if (y < MAPSIZE - 1 && status != lockeditmap[x][y + 1])
                {
                    priv.gl->drawLine(x * grid, y * grid + grid, x * grid + grid,
                                      y * grid + grid, edge_col);
                }
            }
            // int b;
            // for (b = 0; b < 8; b++)
            //{
            //	if (!(PathFinder::travat [x][y] & (1 << b)))
            //		continue;
            //	const uint32_t col = (b + 1) * 0x1000000 / 9;
            //
            //	priv.gl->drawBox(x * grid, y * grid, grid, grid,
            //		vec4b(col & 0xff, (col & 0xff00) >> 8,
            //			(col & 0xff0000) >> 16, 128),
            //		BOX_USE_LINES, 0);
            // }
        }
    }

    if (priv.showGrid)
    {
        for (x = lwlib_X(p1); x < lwlib_X(p2) + 1; x++)
        {
            priv.gl->drawLine(x * grid, lwlib_Y(p1) * grid, x * grid, lwlib_Y(p2) * grid,
                              GAMEPAL_RGBA(LWLIB_MAPTOOL_WHITE, 128));
        }
        for (y = lwlib_Y(p1); y < lwlib_Y(p2) + 1; y++)
        {
            priv.gl->drawLine(lwlib_X(p1) * grid, y * grid, lwlib_X(p2) * grid, y * grid,
                              GAMEPAL_RGBA(LWLIB_MAPTOOL_WHITE, 128));
        }
    }
}

void MapTool::drawTilesLightMode()
{
    int type;
    int tile;
    word maptile;
    int x, y;
    Img_t img;
    Gl *gl;
    Point2i pos;
    Vector2i span;
    const ED_Spawn_t *spawn;
    lwlib_MapTool_Yank_t *yank;
    lwlib_MapTool_DrawCache_t *map;
    Point2i pan, p1, p2, glDims;

    map = &priv.drawCache;
    yank = &priv.yank;

    lwlib_Copy(map->planes, priv.maps[priv.mapIndex].planes);
    lwlib_Copy(map->heightPlane, priv.maps[priv.mapIndex].heightPlane);
    lwlib_Copy(map->floorplane, priv.maps[priv.mapIndex].floorplane);
    lwlib_Copy(map->lightplane, priv.maps[priv.mapIndex].lightplane);

    if (yank->mode == MapTool_YankMode::TileBox && !yank->tileBoxForming)
    {
        pos = priv.tilePos;
        span = box_span(yank->tileBox);

        CA_CopyPlane(map->lightplane, lwlib_X(pos), lwlib_Y(pos), yank->lightplane, 0, 0,
                     lwlib_X(span) + 1, lwlib_Y(span) + 1);
    }

    gl = priv.gl;

    const int grid = priv.grid;

    p1 = vec2i(0, 0);
    p2 = vec2i(MAPSIZE, MAPSIZE);
    if (grid != 0)
    {
        pan = vec2f_int(vec2f(lwlib_ExpandVector2(priv.pan)));
        pan = vec_divide(pan, grid);
        pan = vec_neg(pan);

        glDims = getActiveViewDims();

        p1 = pan;
        p2 = vec_add(p1, vec_divide(glDims, grid));
        p2 = vec_add(p2, vec2i(2, 2));

        p1 = vec_clip_minmax(p1, vec2i(0, 0), vec2i(MAPSIZE, MAPSIZE));
        p2 = vec_clip_minmax(p2, vec2i(0, 0), vec2i(MAPSIZE, MAPSIZE));
    }

    bool lockeditmap[MAPSIZE][MAPSIZE];
    for (y = lwlib_Y(p1); y < lwlib_Y(p2); y++)
    {
        for (x = lwlib_X(p1); x < lwlib_X(p2); x++)
        {
            lockeditmap[x][y] = false;
            if (priv.lockEdit.active)
            {
                const bool matching_light =
                    (priv.lockEdit.mode == MapTool_LockEditMode::LightLevel &&
                     LIGHTSPOT(x, y).at(priv.lightTileComponent) ==
                         priv.lockEdit.light.at(priv.lightTileComponent));
                if (matching_light)
                {
                    lockeditmap[x][y] = true;
                }
            }
        }
    }

    for (y = lwlib_Y(p1); y < lwlib_Y(p2); y++)
    {
        for (x = lwlib_X(p1); x < lwlib_X(p2); x++)
        {
            const auto lighttile = PLANESPOT(x, y, map->lightplane);
            int triangle = 0;
            const lwlib::Point4b basecolor =
                getLightTileDrawColor(lighttile, MapTool_LightTileComponent::Ambient);
            if (priv.lightTileComponent == MapTool_LightTileComponent::Lit)
            {
                const uint8_t litshape = lighttile.at(MapTool_LightTileComponent::Lit).second;
                if (litshape == 1)
                {
                }
                else if (litshape != 0)
                {
                    triangle = static_cast<int>(litshape) - 1;
                    if (triangle == 2)
                        triangle = 3;
                    else if (triangle == 3)
                        triangle = 2;
                }
            }

            const lwlib::Point4b drawcolor =
                getLightTileDrawColor(lighttile, priv.lightTileComponent);

            if (triangle)
            {
                priv.gl->drawBox(x * grid, y * grid, grid, grid, basecolor, BOX_USE_LINES, 0);
            }
            priv.gl->drawBox(x * grid, y * grid, grid, grid, drawcolor, BOX_USE_LINES,
                             triangle);

            maptile = MAPSPOT(x, y, 1);

            type = ED_ActorStatInfo(ed, maptile);
            if (type != -1)
            {
                const auto mrkid = ED_STATINFO[type].nbMrkId;
                img = ED_ExtSprImg(ed, ED_STATINFO[type].picnum.v, mrkid);

                if (img == NULL && ED_SPR(ED_STATINFO[type].picnum) != -1)
                {
                    tile = ED_SPR(ED_STATINFO[type].picnum) + PMSpriteStart;
                    img = priv.tileViewer->getTileImg(tile);
                }
                // card #1 "For objects with no art available display text name
                // instead"
                if (img == NULL)
                {
                    img = captionImg(ED_STATINFO[type].picnum.v);
                }
                if (img != NULL)
                {
                    img->drawScaled(gl, x * grid, y * grid, grid, grid, true, 0);
                }
            }

            spawn = ED_ActorSpawn(ed, maptile);
            if (spawn != NULL)
            {
                img = ED_ExtSprImg(ed, spawn->startState.v, spawn->nbMrkId);

                tile = ED_SPR(spawn->startState);
                if (tile != -1)
                {
                    tile += PMSpriteStart;
                }
                else
                {
                    tile = PMSpriteStart;
                }

                if (img == NULL)
                {
                    img = priv.tileViewer->getTileImg(tile);
                }

                if (img != NULL)
                {
                    img->drawScaled(gl, x * grid, y * grid, grid, grid, true, 0);
                }
            }

            if (priv.lockEdit.active)
            {
                auto edge_col = GAMEPAL_RGBA(LWLIB_MAPTOOL_GOLD, 128);
                const auto status = lockeditmap[x][y];
                // top edge
                if (y > 0 && status != lockeditmap[x][y - 1])
                {
                    priv.gl->drawLine(x * grid, y * grid, x * grid + grid, y * grid, edge_col);
                }
                // left edge
                if (x > 0 && status != lockeditmap[x - 1][y])
                {
                    priv.gl->drawLine(x * grid, y * grid, x * grid, y * grid + grid, edge_col);
                }
                // right edge
                if (x < MAPSIZE - 1 && status != lockeditmap[x + 1][y])
                {
                    priv.gl->drawLine(x * grid + grid, y * grid, x * grid + grid,
                                      y * grid + grid, edge_col);
                }
                // bottom edge
                if (y < MAPSIZE - 1 && status != lockeditmap[x][y + 1])
                {
                    priv.gl->drawLine(x * grid, y * grid + grid, x * grid + grid,
                                      y * grid + grid, edge_col);
                }
            }
        }
    }
}

void MapTool::commandSet_AddToEdit(Edit *edit)
{
    lwlib_Edit_AddGroup(edit, "yankTile", priv.commandSet.yankTile->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "pasteTile", priv.commandSet.pasteTile->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "lockEditTile", priv.commandSet.lockEditTile->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "unlockEditTile",
                        priv.commandSet.unlockEditTile->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "fillPasteTile", priv.commandSet.fillPasteTile->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "fixUpFloors", priv.commandSet.fixUpFloors->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "flipXyTileBox", priv.commandSet.flipXyTileBox->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "flipXTileBox", priv.commandSet.flipXTileBox->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "flipYTileBox", priv.commandSet.flipYTileBox->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "zoomIn", priv.commandSet.zoomIn->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "zoomOut", priv.commandSet.zoomOut->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "toggleCeilingMode",
                        priv.commandSet.toggleCeilingMode->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "toggleShadedLightMode",
                        priv.commandSet.toggleShadedLightMode->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "pushWall", priv.commandSet.pushWall->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "ambush", priv.commandSet.ambush->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "toggleGrid", priv.commandSet.toggleGrid->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "saveMaps", priv.commandSet.saveMaps->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "mapHistoryUndo",
                        priv.commandSet.mapHistoryUndo->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "mapHistoryRedo",
                        priv.commandSet.mapHistoryRedo->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "loadMaps", priv.commandSet.loadMaps->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "exportConfig", priv.commandSet.exportConfig->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "picker", priv.commandSet.picker->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "removeTile", priv.commandSet.removeTile->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "nextDir", priv.commandSet.nextDir->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "nextSkill", priv.commandSet.nextSkill->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "clearMap", priv.commandSet.clearMap->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "cutTile", priv.commandSet.cutTile->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "tileBox", priv.commandSet.tileBox->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "nextMap", priv.commandSet.nextMap->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "prevMap", priv.commandSet.prevMap->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "moveTileLeft", priv.commandSet.moveTileLeft->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "moveTileRight", priv.commandSet.moveTileRight->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "moveTileUp", priv.commandSet.moveTileUp->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "moveTileDown", priv.commandSet.moveTileDown->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "moveViewLeft", priv.commandSet.moveViewLeft->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "moveViewRight", priv.commandSet.moveViewRight->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "moveViewUp", priv.commandSet.moveViewUp->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "moveViewDown", priv.commandSet.moveViewDown->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "shiftTileLeft", priv.commandSet.shiftTileLeft->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "shiftTileRight",
                        priv.commandSet.shiftTileRight->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "shiftTileUp", priv.commandSet.shiftTileUp->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "shiftTileDown", priv.commandSet.shiftTileDown->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "setFogColor", priv.commandSet.setFogColor->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "panView", priv.commandSet.panView->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "seekActor1", priv.commandSet.seekActor1->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "seekActor2", priv.commandSet.seekActor2->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "seekActor3", priv.commandSet.seekActor3->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "pfStart", priv.commandSet.pfStart->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "pfEnd", priv.commandSet.pfEnd->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "pfAddBlockActor",
                        priv.commandSet.pfAddBlockActor->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "toggle3DView", priv.commandSet.toggle3DView->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "toggle3DViewCaptureInput",
                        priv.commandSet.toggle3DViewCaptureInput->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "nbRaiseHeight", priv.commandSet.nbRaiseHeight->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "nbLowerHeight", priv.commandSet.nbLowerHeight->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "lightMode", priv.commandSet.lightMode->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "tilesetMode", priv.commandSet.tilesetMode->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "prepareTileset", priv.commandSet.prepareTileset->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "clearTileset", priv.commandSet.clearTileset->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "regenerateTilesets",
                        priv.commandSet.regenerateTilesets->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "agentExecute", priv.commandSet.agentExecute->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "agentCommandEdit", priv.commandSet.agentCommandEdit->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "setMark", priv.commandSet.setMark->addToEdit(edit));
    lwlib_Edit_AddGroup(edit, "lightScenery", priv.commandSet.lightScenery->addToEdit(edit));
}

void MapTool::tileReplace_AddToEdit(Edit *edit)
{
    edit->addItem_int("sourceTileFirst", &priv.tileReplace.sourceTileFirst);
    edit->addItem_int("sourceTileLast", &priv.tileReplace.sourceTileLast);
    edit->addItem_int("destTileFirst", &priv.tileReplace.destTileFirst);
    edit->addItem_int("destTileLast", &priv.tileReplace.destTileLast);
    edit->addItem_int("plane", &priv.tileReplace.plane);
    edit->addItem_bool("go", &priv.tileReplace.go);
}

void MapTool::saveLoad_AddToEdit(Edit *edit)
{
    edit->addItem_enum("fileFormat", (int *)&priv.fileFormat, MapTool_FileFormat_Str, NULL,
                       lwlib_CountArray(MapTool_FileFormat_Str));
    edit->addItem_string("rawFileName", priv.rawFileName, sizeof(priv.rawFileName));
    edit->addItem_string("nbFileName", priv.nbFileName, sizeof(priv.nbFileName));
    edit->addItem_string("ceFileName", priv.ceFileName, sizeof(priv.ceFileName));
    edit->addItem_string("tsFileName", priv.tsFileName, sizeof(priv.tsFileName));
}

void MapTool::insertActorBlock_AddToEdit(Edit *edit)
{
    edit->addItem_int("first", &priv.insertActorBlock.first);
    edit->addItem_int("last", &priv.insertActorBlock.last);
    edit->addItem_int("plane", &priv.insertActorBlock.plane);
    edit->addItem_bool("go", &priv.insertActorBlock.go);
}

void MapTool::view3D_AddToEdit(Edit *edit)
{
    edit->addItem_bool("activeDisplay", &priv.view3D.activeDisplay);
    edit->addItem_bool("captureInput", &priv.view3D.captureInput);
    edit->addItem_double("scale", &priv.view3D.scale);
}

void MapTool::shiftTile(int x, int y)
{
    const auto source = priv.tilePos;
    if (MapTool_ApplyMapEdit(priv.maps[priv.mapIndex], [this, x, y] {
            yankTile();
            removeTile();
            lwlib_X(priv.tilePos) += x;
            lwlib_Y(priv.tilePos) += y;
            pasteTile();
        }))
    {
        SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "MapTool: Shifted tile map=%d from=(%d,%d) to=(%d,%d)",
                    priv.mapIndex + 1, source.v[0], source.v[1], priv.tilePos.v[0], priv.tilePos.v[1]);
    }
}

void MapTool::checkTileReplace()
{
    int tile;
    int x, y;
    MapTool_Map_t *map;
    lwlib_MapTool_TileReplace_t *tileReplace;

    tileReplace = &priv.tileReplace;
    if (!tileReplace->go)
    {
        return;
    }

    tileReplace->go = false;

    map = &priv.maps[priv.mapIndex];

    int x1 = 0, x2 = 63, y1 = 0, y2 = 63;

    {
        lwlib_MapTool_Yank_t *yank;
        yank = &priv.yank;
        if (yank->tileBoxForming && yank->mode == MapTool_YankMode::TileBox)
        {
            Box2i box = box_normalize(yank->tileBox);
            vec2_get(box.p[0], x1, y1);
            vec2_get(box.p[1], x2, y2);
        }
    }

    for (y = y1; y <= y2; y++)
    {
        for (x = x1; x <= x2; x++)
        {
            if (tileReplace->plane == 2)
            {
                tile = FLOORSPOT(x, y);
                if (tile >= tileReplace->sourceTileFirst &&
                    tile <= tileReplace->sourceTileLast &&
                    tileReplace->destTileFirst <= tileReplace->destTileLast)
                {
                    tile = (tile - tileReplace->sourceTileFirst) + tileReplace->destTileFirst;
                    // tile = US_RndT_Range(tileReplace->destTileFirst,
                    // tileReplace->destTileLast);
                }
                FLOORSPOT(x, y) = tile;
            }
            else if (tileReplace->plane != -1)
            {
                tile = MAPSPOT(x, y, tileReplace->plane);
                if (tile >= tileReplace->sourceTileFirst &&
                    tile <= tileReplace->sourceTileLast &&
                    tileReplace->destTileFirst <= tileReplace->destTileLast)
                {
                    tile = (tile - tileReplace->sourceTileFirst) + tileReplace->destTileFirst;
                    // tile = US_RndT_Range(tileReplace->destTileFirst,
                    // tileReplace->destTileLast);
                }
                MAPSPOT(x, y, tileReplace->plane) = tile;
            }
            else
            {
                tile = MAPSPOT(x, y, 0);
                if (tile >= 64 && tile < 90)
                {
                    MAPSPOT(x, y, 0) = 3;
                    MAPSPOT(x, y, 1) = 471 + (tile - 64);
                }
            }
        }
    }

    // priv.mapIndex = (priv.mapIndex + 1) % NUMMAPS;
    // if (priv.mapIndex != 0)
    //	goto next;
}

void MapTool::checkInsertActorBlock()
{
    int actor;
    int x, y;
    MapTool_Map_t *map;
    lwlib_MapTool_InsertActorBlock_t *insertActorBlock;

    insertActorBlock = &priv.insertActorBlock;
    if (!insertActorBlock->go)
    {
        return;
    }

    insertActorBlock->go = false;

    map = &priv.maps[priv.mapIndex];

    vec2_get(priv.tilePos, x, y);

    actor = insertActorBlock->first;
    while (actor != insertActorBlock->last + 1 || !TILEINMAP(x, y))
    {
        MAPSPOT(x, y, insertActorBlock->plane) = actor;

        x++;
        if (MAPSPOT(x, y, 0) < AREATILE)
        {
            x = priv.tilePos.v[0];
            y++;
        }

        actor++;
    }
}

void MapTool::setMark()
{
    priv.markPos = priv.tilePos;
    priv.markPosSet = true;

    enqueueMessage("Mark set at (%d,%d)", priv.markPos.v[0], priv.markPos.v[1]);
}

void MapTool::enqueueMessage(const char *format, ...)
{
    if (format == NULL || format[0] == '\0')
    {
        return;
    }

    MapTool_MessageQueueEntry_t entry;
    lwlib_Zero(entry);

    va_list args;
    va_start(args, format);
    vsnprintf(entry.text.v, sizeof(entry.text.v), format, args);
    va_end(args);

    if (entry.text.v[0] == '\0')
    {
        return;
    }

    for (int i = 0; (size_t)i < vec_size(priv.messageQueue);)
    {
        if (strcmp(vec_at(priv.messageQueue, i).text.v, entry.text.v) == 0)
        {
            for (int j = i + 1; (size_t)j < vec_size(priv.messageQueue); j++)
            {
                vec_at(priv.messageQueue, j - 1) = vec_at(priv.messageQueue, j);
            }
            priv.messageQueue.sz--;
            continue;
        }
        i++;
    }

    Session::message(entry.text.v);
    entry.createdAt = Timer();
    vec_push(priv.messageQueue, MapTool_MessageQueueEntry_t, entry);

    while ((int)vec_size(priv.messageQueue) > MapTool_MessageQueueMaxItems)
    {
        for (int i = 1; (size_t)i < vec_size(priv.messageQueue); i++)
        {
            vec_at(priv.messageQueue, i - 1) = vec_at(priv.messageQueue, i);
        }
        priv.messageQueue.sz--;
    }
}

void MapTool::pruneMessageQueue()
{
    for (int i = 0; (size_t)i < vec_size(priv.messageQueue);)
    {
        if (vec_at(priv.messageQueue, i).createdAt.elapsed(MapTool_MessageQueueDurationMs))
        {
            for (int j = i + 1; (size_t)j < vec_size(priv.messageQueue); j++)
            {
                vec_at(priv.messageQueue, j - 1) = vec_at(priv.messageQueue, j);
            }
            priv.messageQueue.sz--;
            continue;
        }
        i++;
    }
}

void MapTool::drawMessageQueue()
{
    pruneMessageQueue();
#ifndef USE_IMGUI
    const int queueSize = (int)vec_size(priv.messageQueue);
    if (queueSize <= 0)
    {
        return;
    }

    const int startY = lwlib_MAX(0, priv.font->maxScreenPosY() - queueSize + 1);
    priv.font->setColor(Font_Color::Grey);
    for (int i = 0; i < queueSize; i++)
    {
        priv.font->printPos(0, startY + i, vec_at(priv.messageQueue, i).text);
    }
#endif
}

void MapTool::drawStatusAndMessages()
{
#ifdef USE_IMGUI
    const int count = (int)vec_size(priv.messageQueue);
    const char *messages[MapTool_MessageQueueMaxItems];
    for (int i = 0; i < count; ++i)
        messages[i] = vec_at(priv.messageQueue, i).text.v;

    Imgui::drawMessages(messages, count, Imgui::statusBarHeight(priv.tileInfoBuffer));
    Imgui::drawStatusBar(priv.tileInfoBuffer);
#endif
}

Point2i MapTool::resolveRoomOutlineSourcePos() const
{
    if (priv.markPosSet)
    {
        return priv.markPos;
    }
    return priv.tilePos;
}

MapTool::MapTool(Gl *gl, TileViewer *tileViewer, Mouse_t mouse, lwlib_Keys_t keys, Edit *edit,
                 Font *font, Picker *picker, const std::filesystem::path &programDataPath,
                 const std::filesystem::path &promptTargetPath, TilesetPreview &tilesetPreview)
{
    lwlib_Zero(priv);

    priv.gl = gl;
    priv.tileViewer = tileViewer;
    priv.mouse = mouse;
    priv.keys = keys;
    priv.edit = edit;
    priv.font = font;
    priv.picker = picker;
    priv.loadMaps = true;

    //
    // setup callbacks for light mode
    //
    auto drawTilesCb = std::bind(&MapTool::drawTiles, this);
    auto otherDrawTilesCb = [] {};
    auto lightModeCb = std::bind(&MapTool::enterLightMode, this);
    auto toggleCeilingModeCb = std::bind(&MapTool::toggleCeilingMode, this);
    auto toggleShadedLightModeCb = [] {};
    auto yankTileCb = std::bind(&MapTool::yankTile, this);
    auto pasteTileCb = std::bind(&MapTool::pasteTile, this);
    auto numberDownCb = std::bind(&MapTool::insertBoundPickerItem, this,
                                 std::placeholders::_1);
    auto drawTileInfoCb = std::bind(&MapTool::drawTileInfo, this);
    auto tilesetModeCb = std::bind(&MapTool::enterTilesetMode, this);
    auto updateFrameTilesetCb = []{};
    auto cutTileCb = std::bind(&MapTool::cutTile, this);
    auto flipXTileBoxCb = std::bind(&MapTool::flipXTileBox, this);
    auto flipYTileBoxCb = std::bind(&MapTool::flipYTileBox, this);
    auto flipXyTileBoxCb = std::bind(&MapTool::flipXyTileBox, this);

    // place all non POD data into this struct.
    priv.nonPodData =
        new NonPodData{programDataPath, promptTargetPath,
                       std::filesystem::current_path() / "rawmaps",
                       drawTilesCb,         otherDrawTilesCb,
                       lightModeCb,     toggleCeilingModeCb, toggleShadedLightModeCb,
                       yankTileCb,      pasteTileCb,         numberDownCb,
                       drawTileInfoCb, tilesetModeCb, updateFrameTilesetCb,
                       cutTileCb, flipXTileBoxCb, flipYTileBoxCb, flipXyTileBoxCb};
    priv.nonPodData->singleMapDialogDirectory = std::filesystem::current_path();

    priv.commandSet.yankTile = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.yankTile);
    priv.commandSet.pasteTile = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.pasteTile);
    priv.commandSet.lockEditTile = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.lockEditTile);
    priv.commandSet.unlockEditTile = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.unlockEditTile);
    priv.commandSet.fillPasteTile = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.fillPasteTile);
    priv.commandSet.fixUpFloors = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.fixUpFloors);
    priv.commandSet.flipXyTileBox = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.flipXyTileBox);
    priv.commandSet.flipXTileBox = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.flipXTileBox);
    priv.commandSet.flipYTileBox = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.flipYTileBox);
    priv.commandSet.zoomIn = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.zoomIn);
    priv.commandSet.zoomOut = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.zoomOut);
    priv.commandSet.toggleCeilingMode = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.toggleCeilingMode);
    priv.commandSet.toggleShadedLightMode = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.toggleShadedLightMode);
    priv.commandSet.pushWall = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.pushWall);
    priv.commandSet.ambush = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.ambush);
    priv.commandSet.toggleGrid = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.toggleGrid);
    priv.commandSet.saveMaps = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.saveMaps);
    priv.commandSet.mapHistoryUndo = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.mapHistoryUndo);
    priv.commandSet.mapHistoryRedo = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.mapHistoryRedo);
    priv.commandSet.loadMaps = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.loadMaps);
    priv.commandSet.exportConfig = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.exportConfig);
    priv.commandSet.picker = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.picker);
    priv.commandSet.removeTile = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.removeTile);
    priv.commandSet.nextDir = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.nextDir);
    priv.commandSet.nextSkill = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.nextSkill);
    priv.commandSet.clearMap = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.clearMap);
    priv.commandSet.cutTile = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.cutTile);
    priv.commandSet.tileBox = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.tileBox);
    priv.commandSet.nextMap = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.nextMap);
    priv.commandSet.prevMap = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.prevMap);
    priv.commandSet.moveTileLeft = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.moveTileLeft);
    priv.commandSet.moveTileRight = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.moveTileRight);
    priv.commandSet.moveTileUp = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.moveTileUp);
    priv.commandSet.moveTileDown = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.moveTileDown);
    priv.commandSet.moveViewLeft = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.moveViewLeft);
    priv.commandSet.moveViewRight = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.moveViewRight);
    priv.commandSet.moveViewUp = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.moveViewUp);
    priv.commandSet.moveViewDown = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.moveViewDown);
    priv.commandSet.shiftTileLeft = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.shiftTileLeft);
    priv.commandSet.shiftTileRight = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.shiftTileRight);
    priv.commandSet.shiftTileUp = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.shiftTileUp);
    priv.commandSet.shiftTileDown = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.shiftTileDown);
    priv.commandSet.setFogColor = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.setFogColor);
    priv.commandSet.panView = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.panView);
    priv.commandSet.seekActor1 = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.seekActor1);
    priv.commandSet.seekActor2 = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.seekActor2);
    priv.commandSet.seekActor3 = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.seekActor3);
    priv.commandSet.pfStart = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.pfStart);
    priv.commandSet.pfEnd = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.pfEnd);
    priv.commandSet.pfAddBlockActor = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.pfAddBlockActor);
    priv.commandSet.toggle3DView = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.toggle3DView);
    priv.commandSet.toggle3DViewCaptureInput = new Command();
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.toggle3DViewCaptureInput);

    auto addCommand = [&](auto &p) {
        p = new Command();
        vec_push(priv.commandSet.all, CommandPtr_t, p);
    };
    addCommand(priv.commandSet.nbRaiseHeight);
    addCommand(priv.commandSet.nbLowerHeight);
    addCommand(priv.commandSet.lightMode);
    addCommand(priv.commandSet.tilesetMode);
    addCommand(priv.commandSet.prepareTileset);
    addCommand(priv.commandSet.clearTileset);
    addCommand(priv.commandSet.regenerateTilesets);
    addCommand(priv.commandSet.agentExecute);
    addCommand(priv.commandSet.agentCommandEdit);
    priv.commandSet.setMark = new Command(lwlib_String_t("ctrl-space"), lwlib_Keys_Event(Pressed));
    vec_push(priv.commandSet.all, CommandPtr_t, priv.commandSet.setMark);
    addCommand(priv.commandSet.lightScenery);

    lwlib_Zero(priv.agentCommandBuffer);
    lwlib_Zero(priv.agentStatusBuffer);

    snprintf(priv.agentCommandBuffer, sizeof(priv.agentCommandBuffer), "insert a 4x4 room on the left of this tile");

    snprintf(priv.agentModelBuffer, sizeof(priv.agentModelBuffer), "deepseek-v4-pro");

    lwlib_Zero(priv.nonPodData->enginePrompt.prompt);

    for (int i = 0; i < 10; ++i)
    {
        lwlib_String_t key;
        key.v[0] = '0' + i;
        key.v[1] = '\0';
        priv.numberDownCommands[i] = new Command(key, lwlib_Keys_Event(Down));
    }

    priv.tilesetBounds = Box2i{vec2i_zero(), vec2i(1, 1)};
    priv.tilesetDims = Point2i{3,3};
    priv.tilesetPreviewPtr = &tilesetPreview;
}

MapTool::~MapTool()
{
    if (priv.agentThread)
    {
        if (priv.agentThread->joinable())
            priv.agentThread->join();
        delete priv.agentThread;
    }

    vec_repeat(priv.commandSet.all, CommandPtr_t, delete x);
    vec_free(priv.commandSet.all, CommandPtr_t);

    for (int i = 0; i < 10; ++i)
    {
        delete priv.numberDownCommands[i];
    }
    vec_free(priv.messageQueue, MapTool_MessageQueueEntry_t);
    delete priv.nonPodData;
}

void MapTool_PfBlock_AddToEdit(void *elem, lwlib::Edit *edit)
{
    MapTool_PfBlock_t *pfBlock;

    pfBlock = (MapTool_PfBlock_t *)elem;

    edit->addItem_int("actor", &pfBlock->actor);
}

void MapTool::RawMapEntry_AddToEdit(void *elem, lwlib::Edit *edit)
{
    RawMapEntry_t *rawMapEntry;

    rawMapEntry = (RawMapEntry_t *)elem;

    edit->addItem_enum("fileFormat", (int *)&rawMapEntry->fileFormat, MapTool_FileFormat_Str,
                       NULL, lwlib_CountArray(MapTool_FileFormat_Str));
    edit->addItem_string("rawFileName", rawMapEntry->rawFileName,
                         sizeof(rawMapEntry->rawFileName));
    const bool hasTilesetPrefix = IsTilesetMapName(rawMapEntry->rawFileName.v);
    rawMapEntry->isTileset = ParseTilesetDimensions(rawMapEntry->rawFileName.v,
                                                    hasTilesetPrefix,
                                                    rawMapEntry->tilesetDims);
    edit->addItem_string("ceFileName", rawMapEntry->ceFileName,
                         sizeof(rawMapEntry->ceFileName));
    edit->addItem_string("tsFileName", rawMapEntry->tsFileName,
                         sizeof(rawMapEntry->tsFileName));
    edit->addItem_bool("loadable", &rawMapEntry->loadable);
}

void MapTool::addToEdit(Edit *edit)
{
    edit->addItem_int("mapIndex", &priv.mapIndex);
    edit->addItem_int("tilePos.x", &lwlib_X(priv.tilePos));
    edit->addItem_int("tilePos.y", &lwlib_Y(priv.tilePos));
    edit->addItem_double("tileMoveSensitivity", &priv.tileMoveSensitivity);
    edit->addItem_int("grid", &priv.gridValues[0]);
    edit->addItem_double("tileCursorSize", &priv.tileCursorSize);
    edit->addItem_int("ceilingMode", &priv.ceilingMode);
    edit->addItem_enum("lightTileComponent", (int *)&priv.lightTileComponent,
                       MapTool_LightTileComponent_Str, NULL,
                       lwlib_CountArray(MapTool_LightTileComponent_Str));
    edit->addItem_int("lightTileControlMask", &priv.lightTileControlMask);
    edit->addItem_int("planeToManip", &priv.planeToManip);
    edit->addItem_bool("fillArea", &priv.fillArea);
    edit->addItem_int("areaCode", &priv.areaCode);
    lwlib_Edit_AddGroup(edit, "commandSet", commandSet_AddToEdit(edit));
    lwlib_Edit_AddGroup(edit, "tileReplace", tileReplace_AddToEdit(edit));
    edit->addItem_bool("showGrid", &priv.showGrid);
    lwlib_Edit_AddGroup(edit, "saveLoad", saveLoad_AddToEdit(edit));
    edit->addItem_int("seekActors[0]", &priv.seekActors[0]);
    edit->addItem_int("seekActors[1]", &priv.seekActors[1]);
    edit->addItem_int("seekActors[2]", &priv.seekActors[2]);
    lwlib_Edit_AddVec(edit, "pfBlockSeq", priv.pfBlockSeq, NULL, NULL,
                      MapTool_PfBlock_AddToEdit);
    lwlib_Edit_AddGroup(edit, "insertActorBlock", insertActorBlock_AddToEdit(edit));
    lwlib_Edit_AddGroup(edit, "view3D", view3D_AddToEdit(edit));
    lwlib_Edit_AddVec(edit, "rawMapEntrySeq", priv.rawMapEntrySeq, NULL, NULL,
                      MapTool::RawMapEntry_AddToEdit);
}

void MapTool::updateEdit(Edit *edit)
{
    edit->addItem_group("agent");

    edit->addItem_string("agentCommand", priv.agentCommandBuffer,
                         sizeof(priv.agentCommandBuffer));
    edit->addItem_string("model", priv.agentModelBuffer,
                         sizeof(priv.agentModelBuffer));
    edit->addItem_string("agentStatus", priv.agentStatusBuffer,
                         sizeof(priv.agentStatusBuffer));
    edit->setItemFlag("agentStatus", Edit_ItemFlag::ReadOnly, true);

    MapAgent::RoomOutline_AddToEdit(&priv.nonPodData->roomOutline, edit);
    MapAgent::LightHalo_AddToEdit(&priv.nonPodData->lightHalo, edit);
    MapAgent::LightScenery_AddToEdit(&priv.nonPodData->lightScenery, edit);
    edit->addItem_group("sceneryBlocking");
    edit->addItem_int("statInfoId", &priv.nonPodData->sceneryBlocking.statInfoId);
    edit->addItem_enum("type", (int *)&priv.nonPodData->sceneryBlocking.type, ED_Stat_Str, NULL,
                       ED_Stat_StrCount);
    edit->addItem_bool("execute", &priv.nonPodData->sceneryBlocking.execute);
    edit->navigateBack();

    edit->addItem_group("enginePrompt");
    edit->addItem_string("prompt", priv.nonPodData->enginePrompt.prompt,
                         sizeof(priv.nonPodData->enginePrompt.prompt));
    edit->addItem_string("model", priv.nonPodData->enginePrompt.model,
                         sizeof(priv.nonPodData->enginePrompt.model));
    edit->addItem_bool("execute", &priv.nonPodData->enginePrompt.execute);
    edit->navigateBack();

    edit->navigateBack();

    edit->addItem_TPoint2i("tilesetAdjust", &priv.tilesetAdjust);
    edit->addItem_TPoint2i("tilesetDims", &priv.tilesetDims);

    edit->addItem_group("map");
    map_UpdateEdit(edit);
    edit->navigateBack();

    auto grid = lwlib_CLIP(priv.gridValues[0], 16, 128);
    grid = (grid / 16) * 16;
    priv.gridValues[1] = priv.grid = grid;
}

void MapTool::seekActor(int actor)
{
    int x, y;
    MapTool_Map_t *map;

    map = &priv.maps[priv.mapIndex];

    for (x = 0; x < MAPSIZE; x++)
    {
        for (y = 0; y < MAPSIZE; y++)
        {
            if (MAPSPOT(x, y, 1) == actor)
            {
                priv.tilePos = lwlib::vec2i(x, y);
                break;
            }
        }
    }
}

void MapTool::updatePfMap()
{
    int x, y;
    MapTool_Map_t *map;

    map = &priv.maps[priv.mapIndex];

    memset(PathFinder::actorat, 1, sizeof(PathFinder::actorat));

    {
        pfBlockActorMap.clear();
        int i;
        for (i = 0; (size_t)i < vec_size(priv.pfBlockSeq); i++)
            pfBlockActorMap[vec_at(priv.pfBlockSeq, i).actor] = true;
    }

    for (x = 0; x < MAPSIZE; x++)
    {
        for (y = 0; y < MAPSIZE; y++)
        {
            if (pfBlockActorMap.find(MAPSPOT(x, y, 1)) != pfBlockActorMap.end()) continue;

            word maptile = MAPSPOT(x, y, 0);
            if (maptile == 0 || maptile == AMBUSHTILE ||
                (maptile >= AREATILE &&
                 maptile < AREATILE + NUMAREAS) /* || MAPSPOT(x, y, 1) == PUSHABLETILE*/)
            {
                PathFinder::actorat[x][y] = 0;
            }
            else if (maptile >= DOORTILE_FIRST && maptile <= DOORTILE_LAST)
            {
                PathFinder::actorat[x][y] = 0x80;

                const int lock = ((maptile - DOORTILE_FIRST) / 2);
                PathFinder::actorat[x][y] |= lock;
            }
        }
    }

    PathFinder::Clear();

    for (x = 0; x < MAPSIZE; x++)
    {
        for (y = 0; y < MAPSIZE; y++)
        {
            if (MAPSPOT(x, y, 1) == priv.seekActors[0])
            {
                PathFinder::AddKeyLoc(x, y, 0);
            }
            else if (MAPSPOT(x, y, 1) == priv.seekActors[1])
            {
                PathFinder::AddKeyLoc(x, y, 1);
            }
            else if (MAPSPOT(x, y, 1) == priv.seekActors[2])
            {
                PathFinder::AddKeyLoc(x, y, 2);
            }
        }
    }
}

void MapTool::prepare3DView()
{
    if (activeView3DWindow.renderSurf != NULL)
    {
        SDL_FreeSurface(activeView3DWindow.renderSurf);
        activeView3DWindow.renderSurf = 0;
    }
    if (screenBuffer != NULL)
    {
        SDL_FreeSurface(screenBuffer);
        screenBuffer = 0;
    }

    // The software 3D renderer uses buffers allocated at the startup resolution.
    const int mapViewWidth = std::max(32, std::min((int)screenWidth,
        priv.gl->getWidth() - (int)Imgui::reservedToolPanelWidth()));
    const int mapViewHeight = std::max(2, std::min((int)screenHeight,
        priv.gl->getHeight()));
    if (priv.view3D.scale > 0.1 && (int)(priv.view3D.scale * mapViewWidth) >= 320 &&
        priv.view3D.scale < 0.75)
        SetViewSize((int)(mapViewWidth * priv.view3D.scale),
                    (int)(mapViewHeight * priv.view3D.scale));
    else
        SetViewSize(mapViewWidth / 2, mapViewHeight);
    viewscreenx = viewscreeny = screenofs = 0;

    activeView3DWindow.renderSurf = VL_CreateScreenSurfaceRGBA(viewwidth, viewheight);

    screenBuffer = SDL_CreateRGBSurface(0, viewwidth, viewheight, 8, 0, 0, 0, 0);
    if (!screenBuffer)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not create map view surface: %s",
                     SDL_GetError());
        exit(1);
    }
    SDL_SetPaletteColors(screenBuffer->format->palette, gamepal, 0, 256);

    bufferPitch = screenBuffer->pitch;

    curSurface = screenBuffer;
    curPitch = bufferPitch;
}

void MapTool::updateView3D()
{
    PollControls();
    ControlMovement(player);

    player->tilex = (short)(OB_GetX(player) >> TILESHIFT);
    player->tiley = (short)(OB_GetY(player) >> TILESHIFT);

    priv.tilePos.v[0] = player->tilex;
    priv.tilePos.v[1] = player->tiley;
    priv.tileMove.v[0] = fixedpt_toconst(player->x & (TILEGLOBAL - 1));
    priv.tileMove.v[1] = fixedpt_toconst(player->y & (TILEGLOBAL - 1));

    activeView3DWindow.playerPos =
        vec2f(fixedpt_toconst(player->x), fixedpt_toconst(player->y));
    activeView3DWindow.playerFineAngle = player->fineangle;
}

bool MapTool::view3DHasFocus() const
{
    return (activeView3DWindow.activeDisplay && priv.view3D.captureInput);
}

void MapTool::ignoreScansView3D(std::vector<SDLKey> &v) const
{
    int i;
    for (i = 0; i < NUMBUTTONS; i++)
    {
        if (buttonscan[i][0] != sc_None) v.push_back(SDL_GetKeyFromScancode((SDL_Scancode)buttonscan[i][0]));
        if (buttonscan[i][1] != sc_None) v.push_back(SDL_GetKeyFromScancode((SDL_Scancode)buttonscan[i][1]));
    }
}

void MapTool::ignoreMButtonsView3D(std::vector<Mouse_Button::e> &v) const
{
    if (buttonmouse[0] != bt_nobutton) v.push_back(Mouse_Button::Left);
    if (buttonmouse[1] != bt_nobutton) v.push_back(Mouse_Button::Right);
    if (buttonmouse[2] != bt_nobutton) v.push_back(Mouse_Button::Middle);
}

static constexpr char MapTool_HistoryMagic[] = "LWMHIST1";
static constexpr uint32_t MapTool_HistoryVersion = 2;
static constexpr std::size_t MapTool_HistoryDebounceMs = 500;

bool MapTool::mapHistoryCurrentTarget(std::filesystem::path &target) const
{
    if (priv.mapIndex < 0 || priv.mapIndex >= MapTool_Const::NumMaps)
    {
        return false;
    }

    const auto &source = priv.nonPodData->singleMapSources[priv.mapIndex];
    if (source.loaded && !source.path.empty())
    {
        target = source.path;
    }
    else if (priv.fileFormat == MapTool_FileFormat::Game)
    {
        target = std::filesystem::current_path() / (std::string("gamemaps.") + extension);
    }
    else if (priv.mapIndex < vec_size(priv.rawMapEntrySeq) &&
             vec_at(priv.rawMapEntrySeq, priv.mapIndex).rawFileName.v[0] != '\0')
    {
        target = priv.nonPodData->rawmapsPath /
                 vec_at(priv.rawMapEntrySeq, priv.mapIndex).rawFileName.v;
    }
    else if (priv.rawFileName[0] != '\0')
    {
        target = priv.nonPodData->rawmapsPath / priv.rawFileName.v;
    }
    else
    {
        return false;
    }

    std::error_code error;
    return std::filesystem::is_regular_file(target, error) && !error;
}

void MapTool::mapHistoryOpen(const std::filesystem::path &target)
{
    auto &history = *priv.nonPodData;
    std::error_code error;
    const auto absoluteTarget = std::filesystem::absolute(target, error).lexically_normal();
    const std::string targetKey = (error ? target : absoluteTarget).generic_string() +
        (priv.fileFormat == MapTool_FileFormat::Game &&
         !history.singleMapSources[priv.mapIndex].loaded
             ? "#map=" + std::to_string(priv.mapIndex)
             : "");

    if (history.mapHistoryKey == targetKey && history.mapHistoryLoaded)
    {
        return;
    }

    uint64_t hash = UINT64_C(14695981039346656037);
    for (unsigned char character : targetKey)
    {
        hash ^= character;
        hash *= UINT64_C(1099511628211);
    }

    std::string stem = target.filename().stem().string();
    for (char &character : stem)
    {
        if (!((character >= 'a' && character <= 'z') ||
              (character >= 'A' && character <= 'Z') ||
              (character >= '0' && character <= '9') || character == '-' || character == '_'))
        {
            character = '_';
        }
    }
    std::ostringstream filename;
    filename << (stem.empty() ? "map" : stem) << '_' << std::hex << hash << ".history";
    history.mapHistoryFile = std::filesystem::current_path() / ".map_history" / filename.str();
    history.mapHistoryKey = targetKey;
    history.mapHistoryEntries.clear();
    history.mapHistoryCursor = 0;
    history.mapHistorySelected = 0;
    history.mapHistoryPending = false;
    history.mapHistoryHasObserved = false;
    history.mapHistoryEnabled = false;
    history.mapHistoryLoaded = false;
    history.mapHistoryMaxSizeMb = 64;

    std::ifstream file(history.mapHistoryFile, std::ios::binary);
    char magic[sizeof(MapTool_HistoryMagic) - 1] = {};
    uint32_t version = 0;
    uint32_t mapBytes = 0;
    uint32_t maxSizeMb = 0;
    uint32_t entryCount = 0;
    int32_t cursor = 0;
    uint8_t enabled = 0;
    if (file)
    {
        file.read(magic, sizeof(magic));
        file.read(reinterpret_cast<char *>(&version), sizeof(version));
        file.read(reinterpret_cast<char *>(&mapBytes), sizeof(mapBytes));
        file.read(reinterpret_cast<char *>(&maxSizeMb), sizeof(maxSizeMb));
        file.read(reinterpret_cast<char *>(&entryCount), sizeof(entryCount));
        file.read(reinterpret_cast<char *>(&cursor), sizeof(cursor));
        const bool supportedVersion = version == 1 || version == MapTool_HistoryVersion;
        if (file && std::memcmp(magic, MapTool_HistoryMagic, sizeof(magic)) == 0 &&
            supportedVersion && mapBytes == sizeof(MapTool_Map_t) && entryCount > 0 &&
            entryCount < 100000 && cursor >= 0 && static_cast<uint32_t>(cursor) < entryCount)
        {
            if (version == 1)
            {
                // Version 1 history files were only created while history was enabled.
                enabled = 1;
            }
            else
            {
                file.read(reinterpret_cast<char *>(&enabled), sizeof(enabled));
            }
            if (file)
            {
                history.mapHistoryEntries.resize(entryCount);
                bool valid = true;
                for (auto &entry : history.mapHistoryEntries)
                {
                    file.read(reinterpret_cast<char *>(&entry.timestamp), sizeof(entry.timestamp));
                    file.read(reinterpret_cast<char *>(&entry.map), sizeof(entry.map));
                    if (!file)
                    {
                        valid = false;
                        break;
                    }
                }
                if (valid)
                {
                    history.mapHistoryCursor = static_cast<std::size_t>(cursor);
                    history.mapHistorySelected = history.mapHistoryCursor;
                    history.mapHistoryMaxSizeMb = static_cast<int>(std::clamp<uint32_t>(
                        maxSizeMb, 1, 1024));
                    history.mapHistoryEnabled = enabled != 0;
                }
                else
                {
                    history.mapHistoryEntries.clear();
                }
            }
        }
    }

    history.mapHistoryLoaded = true;
    if (history.mapHistoryEnabled)
    {
        mapHistoryApplyCurrentPosition();
    }
    else
    {
        std::memcpy(&history.mapHistoryObserved, &priv.maps[priv.mapIndex],
                    sizeof(MapTool_Map_t));
        history.mapHistoryHasObserved = true;
    }
}

void MapTool::mapHistorySetEnabled(bool enabled)
{
    auto &history = *priv.nonPodData;
    if (enabled)
    {
        std::filesystem::path target;
        if (!mapHistoryCurrentTarget(target))
        {
            return;
        }
        mapHistoryOpen(target);
        history.mapHistoryEnabled = true;
        mapHistoryReconcileCurrent();
        return;
    }

    if (history.mapHistoryPending)
    {
        mapHistoryCommitCurrent();
    }
    history.mapHistoryEnabled = false;
    history.mapHistoryPending = false;
    mapHistorySave();
}

void MapTool::mapHistoryReconcileCurrent()
{
    auto &history = *priv.nonPodData;
    const auto &currentMap = priv.maps[priv.mapIndex];
    if (history.mapHistoryEntries.empty())
    {
        NonPodData::MapHistoryEntry entry;
        std::memcpy(&entry.map, &currentMap, sizeof(currentMap));
        entry.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        history.mapHistoryEntries.push_back(entry);
        history.mapHistoryCursor = 0;
        history.mapHistorySelected = 0;
    }
    else
    {
        std::size_t matchingEntry = history.mapHistoryEntries.size();
        for (std::size_t i = history.mapHistoryEntries.size(); i > 0; --i)
        {
            if (std::memcmp(&history.mapHistoryEntries[i - 1].map, &currentMap,
                            sizeof(currentMap)) == 0)
            {
                matchingEntry = i - 1;
                break;
            }
        }
        if (matchingEntry != history.mapHistoryEntries.size())
        {
            history.mapHistoryCursor = matchingEntry;
            history.mapHistorySelected = matchingEntry;
        }
        else
        {
            history.mapHistoryCursor = std::min(history.mapHistoryCursor,
                                                history.mapHistoryEntries.size() - 1);
            mapHistoryCommitCurrent();
        }
    }

    std::memcpy(&history.mapHistoryObserved, &currentMap, sizeof(currentMap));
    history.mapHistoryHasObserved = true;
    history.mapHistoryPending = false;
    mapHistorySave();
}

void MapTool::mapHistoryApplyCurrentPosition()
{
    auto &history = *priv.nonPodData;
    if (history.mapHistoryEntries.empty() ||
        history.mapHistoryCursor >= history.mapHistoryEntries.size())
    {
        return;
    }

    std::memcpy(&priv.maps[priv.mapIndex],
                &history.mapHistoryEntries[history.mapHistoryCursor].map,
                sizeof(MapTool_Map_t));
    std::memcpy(&history.mapHistoryObserved, &priv.maps[priv.mapIndex],
                sizeof(MapTool_Map_t));
    history.mapHistoryHasObserved = true;
    history.mapHistoryPending = false;
    history.mapHistorySelected = history.mapHistoryCursor;
    updatePfMap();
}

void MapTool::mapHistorySave()
{
    auto &history = *priv.nonPodData;
    if (history.mapHistoryFile.empty() || history.mapHistoryEntries.empty())
    {
        return;
    }

    const uint64_t maxBytes = static_cast<uint64_t>(history.mapHistoryMaxSizeMb) * 1024 * 1024;
    const uint64_t entryBytes = sizeof(int64_t) + sizeof(MapTool_Map_t);
    const uint64_t fixedBytes = sizeof(MapTool_HistoryMagic) - 1 + sizeof(uint32_t) * 4 +
                                sizeof(int32_t) + sizeof(uint8_t);
    while (history.mapHistoryEntries.size() > 1 &&
           fixedBytes + entryBytes * history.mapHistoryEntries.size() > maxBytes)
    {
        if (history.mapHistoryCursor > 0)
        {
            history.mapHistoryEntries.erase(history.mapHistoryEntries.begin());
            --history.mapHistoryCursor;
            if (history.mapHistorySelected > 0) --history.mapHistorySelected;
        }
        else
        {
            history.mapHistoryEntries.pop_back();
            history.mapHistorySelected = std::min(history.mapHistorySelected,
                                                  history.mapHistoryEntries.size() - 1);
        }
    }
    history.mapHistoryCursor = std::min(history.mapHistoryCursor,
                                        history.mapHistoryEntries.size() - 1);
    history.mapHistorySelected = std::min(history.mapHistorySelected,
                                          history.mapHistoryEntries.size() - 1);

    std::error_code error;
    std::filesystem::create_directories(history.mapHistoryFile.parent_path(), error);
    if (error)
    {
        enqueueMessage("Could not create map history directory");
        return;
    }
    std::ofstream file(history.mapHistoryFile, std::ios::binary | std::ios::trunc);
    const uint32_t version = MapTool_HistoryVersion;
    const uint32_t mapBytes = sizeof(MapTool_Map_t);
    const uint32_t maxSizeMb = history.mapHistoryMaxSizeMb;
    const uint32_t entryCount = static_cast<uint32_t>(history.mapHistoryEntries.size());
    const int32_t cursor = static_cast<int32_t>(history.mapHistoryCursor);
    const uint8_t enabled = history.mapHistoryEnabled ? 1 : 0;
    file.write(MapTool_HistoryMagic, sizeof(MapTool_HistoryMagic) - 1);
    file.write(reinterpret_cast<const char *>(&version), sizeof(version));
    file.write(reinterpret_cast<const char *>(&mapBytes), sizeof(mapBytes));
    file.write(reinterpret_cast<const char *>(&maxSizeMb), sizeof(maxSizeMb));
    file.write(reinterpret_cast<const char *>(&entryCount), sizeof(entryCount));
    file.write(reinterpret_cast<const char *>(&cursor), sizeof(cursor));
    file.write(reinterpret_cast<const char *>(&enabled), sizeof(enabled));
    for (const auto &entry : history.mapHistoryEntries)
    {
        file.write(reinterpret_cast<const char *>(&entry.timestamp), sizeof(entry.timestamp));
        file.write(reinterpret_cast<const char *>(&entry.map), sizeof(entry.map));
    }
    if (!file)
    {
        enqueueMessage("Could not write map history file");
    }
}

void MapTool::mapHistoryCommitCurrent()
{
    auto &history = *priv.nonPodData;
    if (history.mapHistoryEntries.empty() || priv.mapIndex < 0 ||
        priv.mapIndex >= MapTool_Const::NumMaps)
    {
        return;
    }

    const auto &currentMap = priv.maps[priv.mapIndex];
    if (history.mapHistoryCursor < history.mapHistoryEntries.size() &&
        std::memcmp(&history.mapHistoryEntries[history.mapHistoryCursor].map, &currentMap,
                    sizeof(currentMap)) == 0)
    {
        return;
    }
    history.mapHistoryEntries.erase(
        history.mapHistoryEntries.begin() + history.mapHistoryCursor + 1,
        history.mapHistoryEntries.end());
    NonPodData::MapHistoryEntry entry;
    std::memcpy(&entry.map, &currentMap, sizeof(currentMap));
    entry.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    history.mapHistoryEntries.push_back(entry);
    history.mapHistoryCursor = history.mapHistoryEntries.size() - 1;
    history.mapHistorySelected = history.mapHistoryCursor;
    std::memcpy(&history.mapHistoryObserved, &currentMap, sizeof(currentMap));
    history.mapHistoryHasObserved = true;
    history.mapHistoryPending = false;
    mapHistorySave();
}

void MapTool::mapHistoryUpdate()
{
    auto &history = *priv.nonPodData;
    std::filesystem::path target;
    if (!mapHistoryCurrentTarget(target))
    {
        history.mapHistoryKey.clear();
        history.mapHistoryFile.clear();
        history.mapHistoryEntries.clear();
        history.mapHistoryEnabled = false;
        history.mapHistoryLoaded = false;
        history.mapHistoryHasObserved = false;
        history.mapHistoryPending = false;
        history.mapHistoryMapLoaded = false;
        return;
    }
    mapHistoryOpen(target);
    if (history.mapHistoryMapLoaded)
    {
        if (history.mapHistoryEnabled) mapHistoryApplyCurrentPosition();
        history.mapHistoryMapLoaded = false;
    }
    if (!history.mapHistoryEnabled)
    {
        return;
    }

    const auto &currentMap = priv.maps[priv.mapIndex];
    const auto now = std::chrono::steady_clock::now();
    if (!history.mapHistoryHasObserved)
    {
        std::memcpy(&history.mapHistoryObserved, &currentMap, sizeof(currentMap));
        history.mapHistoryHasObserved = true;
    }
    if (std::memcmp(&history.mapHistoryObserved, &currentMap, sizeof(currentMap)) != 0)
    {
        std::memcpy(&history.mapHistoryObserved, &currentMap, sizeof(currentMap));
        history.mapHistoryPending = true;
        history.mapHistoryLastEdit = now;
    }
    else if (history.mapHistoryPending &&
             std::chrono::duration_cast<std::chrono::milliseconds>(
                 now - history.mapHistoryLastEdit).count() >= MapTool_HistoryDebounceMs)
    {
        mapHistoryCommitCurrent();
    }
}

bool MapTool::mapHistoryUndo()
{
    auto &history = *priv.nonPodData;
    if (!history.mapHistoryEnabled || history.mapHistoryEntries.empty())
    {
        return false;
    }
    mapHistoryCommitCurrent();
    if (history.mapHistoryCursor == 0)
    {
        return false;
    }
    --history.mapHistoryCursor;
    history.mapHistorySelected = history.mapHistoryCursor;
    std::memcpy(&priv.maps[priv.mapIndex],
                &history.mapHistoryEntries[history.mapHistoryCursor].map,
                sizeof(MapTool_Map_t));
    std::memcpy(&history.mapHistoryObserved, &priv.maps[priv.mapIndex], sizeof(MapTool_Map_t));
    history.mapHistoryPending = false;
    updatePfMap();
    mapHistorySave();
    SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "MapTool: Undid map edit map=%d history_entry=%zu",
                priv.mapIndex + 1, history.mapHistoryCursor + 1);
    return true;
}

bool MapTool::mapHistoryRedo()
{
    auto &history = *priv.nonPodData;
    if (!history.mapHistoryEnabled || history.mapHistoryEntries.empty())
    {
        return false;
    }
    mapHistoryCommitCurrent();
    if (history.mapHistoryCursor + 1 >= history.mapHistoryEntries.size())
    {
        return false;
    }
    ++history.mapHistoryCursor;
    history.mapHistorySelected = history.mapHistoryCursor;
    std::memcpy(&priv.maps[priv.mapIndex],
                &history.mapHistoryEntries[history.mapHistoryCursor].map,
                sizeof(MapTool_Map_t));
    std::memcpy(&history.mapHistoryObserved, &priv.maps[priv.mapIndex], sizeof(MapTool_Map_t));
    history.mapHistoryPending = false;
    updatePfMap();
    mapHistorySave();
    SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "MapTool: Redid map edit map=%d history_entry=%zu",
                priv.mapIndex + 1, history.mapHistoryCursor + 1);
    return true;
}

bool MapTool::mapHistoryRollback(std::size_t entry)
{
    auto &history = *priv.nonPodData;
    if (!history.mapHistoryEnabled || entry >= history.mapHistoryEntries.size())
    {
        return false;
    }
    history.mapHistoryCursor = entry;
    history.mapHistorySelected = entry;
    std::memcpy(&priv.maps[priv.mapIndex], &history.mapHistoryEntries[entry].map,
                sizeof(MapTool_Map_t));
    std::memcpy(&history.mapHistoryObserved, &priv.maps[priv.mapIndex], sizeof(MapTool_Map_t));
    history.mapHistoryHasObserved = true;
    history.mapHistoryPending = false;
    updatePfMap();
    mapHistorySave();
    SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "MapTool: Restored map history map=%d history_entry=%zu",
                priv.mapIndex + 1, history.mapHistoryCursor + 1);
    return true;
}

void MapTool::mapHistoryReset()
{
    auto &history = *priv.nonPodData;
    if (!history.mapHistoryEnabled || history.mapHistoryFile.empty())
    {
        return;
    }
    history.mapHistoryEntries.clear();
    history.mapHistoryCursor = 0;
    history.mapHistorySelected = 0;
    history.mapHistoryPending = false;
    NonPodData::MapHistoryEntry entry;
    std::memcpy(&entry.map, &priv.maps[priv.mapIndex], sizeof(entry.map));
    entry.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    history.mapHistoryEntries.push_back(entry);
    std::memcpy(&history.mapHistoryObserved, &priv.maps[priv.mapIndex], sizeof(MapTool_Map_t));
    history.mapHistoryHasObserved = true;
    mapHistorySave();
}

void MapTool::drawImguiMapHistory()
{
#ifdef USE_IMGUI
    auto &history = *priv.nonPodData;
    std::filesystem::path target;
    const bool hasTarget = mapHistoryCurrentTarget(target);
    if (hasTarget) mapHistoryOpen(target);
    ImGui::BeginDisabled(!hasTarget);
    bool enabled = history.mapHistoryEnabled;
    if (ImGui::Checkbox("Map history", &enabled))
    {
        mapHistorySetEnabled(enabled);
    }
    ImGui::EndDisabled();

    if (!hasTarget || !history.mapHistoryEnabled || history.mapHistoryEntries.empty())
    {
        return;
    }

    char preview[96];
    snprintf(preview, sizeof(preview), "%zu entries, %d MB max",
             history.mapHistoryEntries.size(), history.mapHistoryMaxSizeMb);
    if (ImGui::BeginCombo("History file", preview))
    {
        ImGui::TextWrapped("%s", history.mapHistoryFile.string().c_str());
        if (ImGui::Button("Reset history"))
        {
            mapHistoryReset();
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(130.0f);
        if (ImGui::InputInt("Maximum size (MB)", &history.mapHistoryMaxSizeMb))
        {
            history.mapHistoryMaxSizeMb = std::clamp(history.mapHistoryMaxSizeMb, 1, 1024);
            mapHistorySave();
        }
        ImGui::BeginDisabled(history.mapHistoryCursor == 0);
        if (ImGui::Button("Undo"))
        {
            mapHistoryUndo();
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(history.mapHistoryCursor + 1 >= history.mapHistoryEntries.size());
        if (ImGui::Button("Redo"))
        {
            mapHistoryRedo();
        }
        ImGui::EndDisabled();

        ImGui::Text("Current entry: %zu / %zu", history.mapHistoryCursor + 1,
                    history.mapHistoryEntries.size());
        if (ImGui::BeginChild("mapHistoryEntries", ImVec2(0.0f, 150.0f), true))
        {
            for (std::size_t i = 0; i < history.mapHistoryEntries.size(); ++i)
            {
                char label[80];
                snprintf(label, sizeof(label), "%c Entry %zu",
                         i == history.mapHistoryCursor ? '*' : ' ', i + 1);
                if (ImGui::Selectable(label, history.mapHistorySelected == i))
                {
                    history.mapHistorySelected = i;
                }
            }
        }
        ImGui::EndChild();
        ImGui::BeginDisabled(history.mapHistorySelected == history.mapHistoryCursor);
        if (ImGui::Button("Roll back to selected entry"))
        {
            mapHistoryRollback(history.mapHistorySelected);
        }
        ImGui::EndDisabled();
        ImGui::EndCombo();
    }
#endif
}

void MapTool::updateFrame()
{
    int tile;
    ED_Spawn_t *spawn;
    MapTool_Map_t *map;
    lwlib_MapTool_Yank_t *yank;
    MapTool_FileFormat::e loadFormat;

    const bool inLightMode = (priv.planeEditMode == MapTool_PlaneEditMode::Light);
    const bool altKeyDown = MapTool_AltKeyDown(priv.keys);

    map = &priv.maps[priv.mapIndex];
    yank = &priv.yank;

    if (priv.loadMaps)
    {
        if (priv.nonPodData->mapHistoryEnabled) mapHistoryCommitCurrent();
        priv.loadMaps = false;
        loadFormat = priv.fileFormat;
        // still load once from game files to start with
        if ((loadFormat == MapTool_FileFormat::Raw || loadFormat == MapTool_FileFormat::Nb ||
             loadFormat == MapTool_FileFormat::CE || loadFormat == MapTool_FileFormat::TileShooter) &&
            priv.initialLoadFormat == MapTool_FileFormat::Game)
        {
            priv.initialLoadFormat = loadFormat;  // Raw is okay for logic to work
            loadFormat = MapTool_FileFormat::Game;
            priv.loadMaps = true;  // do it again for single Raw map in next iteration!
        }

        for (auto &source : priv.nonPodData->singleMapSources)
        {
            source.path.clear();
            source.loaded = false;
        }
        loadMaps(loadFormat);
        updatePfMap();
        priv.nonPodData->mapHistoryMapLoaded = true;
    }

    if (priv.saveMaps)
    {
        priv.saveMaps = false;
        saveMaps();
    }

    if (priv.fillArea)
    {
        priv.fillArea = false;
        lwlib_Zero(priv.areaTileVisit);

        Picker_ObjType::e pickerObjType;
        pickerObjType = priv.picker->getObjType();
        if (priv.areaCode == 0 && (pickerObjType == Picker_ObjType::Floor ||
                                   pickerObjType == Picker_ObjType::Ceiling))
        {
            setFloorTile(priv.tilePos);
        }
        else
        {
            setAreaTile(priv.tilePos);
        }
    }

    if (priv.commandSet.mapHistoryUndo->pending())
    {
        mapHistoryUndo();
    }
    if (priv.commandSet.mapHistoryRedo->pending())
    {
        mapHistoryRedo();
    }

    pruneMessageQueue();

    {
        std::vector<SDLKey> ignoreScans;
        std::vector<Mouse_Button::e> ignoreMButtons;
        if (view3DHasFocus())
        {
            ignoreScansView3D(ignoreScans);
        }
        if (!ignoreScans.empty())
            lwlib_Keys_SetIgnoreScans(priv.keys, &ignoreScans);
        if (Imgui::wantsCaptureMouse() || altKeyDown)
        {
            ignoreMButtons = {Mouse_Button::Left, Mouse_Button::Middle, Mouse_Button::Right};
        }
        else
        {
            if (view3DHasFocus()) ignoreMButtonsView3D(ignoreMButtons);
            if (priv.leftMapClickCommand != NULL) ignoreMButtons.push_back(Mouse_Button::Left);
            if (priv.rightMapClickCommand != NULL) ignoreMButtons.push_back(Mouse_Button::Right);
        }
        if (!ignoreMButtons.empty())
        {
            priv.mouse->setIgnoreMButtons(&ignoreMButtons);
        }

        vec_repeat(priv.commandSet.all, CommandPtr_t, x->processEvents(priv.keys, priv.mouse));

#ifdef USE_IMGUI
        if (inLightMode)
#else
        if (inLightMode || (!priv.picker->imguiOpen() &&
                            !Imgui::wantsCaptureKeyboard()))
#endif
        {
            std::for_each(&priv.numberDownCommands[0], &priv.numberDownCommands[10],
                          [&](auto p_cmd) { p_cmd->processEvents(priv.keys, priv.mouse); });
        }

        lwlib_Keys_SetIgnoreScans(priv.keys, NULL);
        priv.mouse->setIgnoreMButtons(NULL);
    }

    if (!view3DHasFocus()) tilePosMotion();
    panMotion();

    if (!view3DHasFocus() && !Imgui::wantsCaptureMouse() && !altKeyDown)
    {
        const Mouse_Event::e leftClickEvent =
            priv.leftMapClickCommand == priv.commandSet.cutTile ? Mouse_Event::Pressed :
                                                                   Mouse_Event::Down;
        const Mouse_Event::e rightClickEvent =
            priv.rightMapClickCommand == priv.commandSet.cutTile ? Mouse_Event::Pressed :
                                                                    Mouse_Event::Down;
        if (priv.leftMapClickCommand != NULL &&
            priv.mouse->checkButtonStatus(Mouse_Button::Left, leftClickEvent))
        {
            priv.leftMapClickCommand->trigger();
        }
        if (priv.rightMapClickCommand != NULL &&
            priv.mouse->checkButtonStatus(Mouse_Button::Right, rightClickEvent))
        {
            priv.rightMapClickCommand->trigger();
        }
    }

    tileManip();

    if (priv.commandSet.toggleCeilingMode->pending())
    {
        priv.nonPodData->toggleCeilingModeCb();
    }
    if (priv.commandSet.toggleShadedLightMode->pending())
    {
        priv.nonPodData->toggleShadedLightModeCb();
    }
    if (priv.commandSet.saveMaps->pending())
    {
        priv.saveMaps = true;
    }
    if (priv.commandSet.exportConfig->pending())
    {
        exportTileShooterConfig();
    }
    if (priv.commandSet.loadMaps->pending())
    {
        priv.loadMaps = true;
    }
    if (priv.commandSet.picker->pending())
    {
#ifdef USE_IMGUI
        const ImGuiIO &io = ImGui::GetIO();
        if (!io.WantTextInput && !io.KeyMods)
        {
            priv.picker->toggleImgui();
        }
#else
        priv.pickerPending = true;
        setYankMode(MapTool_YankMode::Picker);
#endif
    }

    if (priv.commandSet.removeTile->pending() &&
        MapTool_ApplyMapEdit(*map, [this] { removeTile(); }))
        logTileOperation("Removed tile", priv.tilePos);

    if (priv.commandSet.nextDir->pending())
    {
        if (!CURMAPSPOT_ISSOLID())
        {
            spawn = ED_ActorSpawn(ed, CURMAPSPOT(1));
            if (spawn != NULL && spawn->dir >= 0 && spawn->dir < 4 &&
                !(spawn->actor >= PLAYERSPAWNTILE && spawn->actor < PLAYERSPAWNTILE + 4))
            {
                if (spawn->dir == 3)
                {
                    assert(spawn - &vec_at(ED_Spawns(ed), 0) >= 3);
                    spawn -= 3;
                    assert(spawn->dir == 0);
                }
                else
                {
                    spawn++;
                }

                CURMAPSPOT(1) = spawn->actor;
            }
            else
            {
                tile = CURMAPSPOT(1);
                if (tile >= PLAYERSPAWNTILE && tile < PLAYERSPAWNTILE + 4)
                {
                    CURMAPSPOT(1) = (((tile - PLAYERSPAWNTILE) + 1) % 4) + PLAYERSPAWNTILE;
                }
                else if (tile >= ICONARROWS && tile < ICONARROWS + NUMICONARROWS)
                {
                    CURMAPSPOT(1) = (((tile - ICONARROWS) + 1) % NUMICONARROWS) + ICONARROWS;
                }
            }
        }
    }

    if (priv.commandSet.nextSkill->pending())
    {
        if (!CURMAPSPOT_ISSOLID())
        {
            spawn = ED_ActorSpawn(ed, CURMAPSPOT(1));
            if (spawn != NULL && spawn->skill > 0 && spawn->skill <= 4)
            {
                const int skillsPerDir = 8;
                if (spawn->skill == 3)
                {
                    assert(spawn - &vec_at(ED_Spawns(ed), 0) >= 2 * skillsPerDir);
                    spawn -= 2 * skillsPerDir;
                    assert(spawn->skill == 1);
                }
                else
                {
                    const int prevSkill = spawn->skill;
                    spawn += skillsPerDir;
                    assert(spawn->skill == prevSkill + 1);
                }

                CURMAPSPOT(1) = spawn->actor;
            }
        }
    }

    if (priv.commandSet.clearMap->pending() && MapTool_ApplyMapEdit(*map, [map] {
            lwlib_Zero(map->planes);
            lwlib_Zero(map->floorplane);
            lwlib_Zero(map->lightplane);
        }))
        logTileOperation("Cleared map", vec2i(0, 0), map->width, map->height);

    if (priv.commandSet.cutTile->pending() && !inLightMode)
    {
        priv.nonPodData->cutTileCb();
    }
    if (priv.commandSet.tileBox->pending())
    {
        setYankMode(MapTool_YankMode::TileBox);
        lwlib_box_lower(yank->tileBox) = lwlib_box_upper(yank->tileBox) = priv.tilePos;
        yank->tileBoxForming = true;
    }

    if (yank->tileBoxForming)
    {
        lwlib_box_upper(yank->tileBox) = priv.tilePos;
    }

    if (priv.commandSet.nextMap->pending())
    {
        if (priv.nonPodData->mapHistoryEnabled) mapHistoryCommitCurrent();
        priv.mapIndex = (priv.mapIndex + 1) % NUMMAPS;
        updatePfMap();
    }
    if (priv.commandSet.prevMap->pending())
    {
        if (priv.nonPodData->mapHistoryEnabled) mapHistoryCommitCurrent();
        priv.mapIndex = (priv.mapIndex + NUMMAPS - 1) % NUMMAPS;
        updatePfMap();
    }

    if (priv.commandSet.moveTileLeft->pending())
    {
        lwlib_X(priv.tilePos)--;
    }
    if (priv.commandSet.moveTileRight->pending())
    {
        lwlib_X(priv.tilePos)++;
    }
    if (priv.commandSet.moveTileUp->pending())
    {
        lwlib_Y(priv.tilePos)--;
    }
    if (priv.commandSet.moveTileDown->pending())
    {
        lwlib_Y(priv.tilePos)++;
    }

    if (priv.commandSet.moveViewLeft->pending())
    {
        lwlib_X(priv.pan) += priv.grid;
        lwlib_X(priv.tilePos)--;
    }
    if (priv.commandSet.moveViewRight->pending())
    {
        lwlib_X(priv.pan) -= priv.grid;
        lwlib_X(priv.tilePos)++;
    }
    if (priv.commandSet.moveViewUp->pending())
    {
        lwlib_Y(priv.pan) += priv.grid;
        lwlib_Y(priv.tilePos)--;
    }
    if (priv.commandSet.moveViewDown->pending())
    {
        lwlib_Y(priv.pan) -= priv.grid;
        lwlib_Y(priv.tilePos)++;
    }

    if (priv.commandSet.shiftTileLeft->pending())
    {
        shiftTile(-1, 0);
    }
    if (priv.commandSet.shiftTileRight->pending())
    {
        shiftTile(1, 0);
    }
    if (priv.commandSet.shiftTileUp->pending())
    {
        shiftTile(0, -1);
    }
    if (priv.commandSet.shiftTileDown->pending())
    {
        shiftTile(0, 1);
    }

    if (priv.commandSet.setFogColor->pending())
    {
        tile = priv.picker->tileSelector();
        MAPSPOT(0, 0, 0) = (MAPSPOT(0, 0, 0) & 0xff00) | (tile & 0xff);
    }

    if (priv.commandSet.toggleGrid->pending())
    {
        priv.showGrid = !priv.showGrid;
    }

    if (priv.commandSet.seekActor1->pending()) seekActor(priv.seekActors[0]);
    if (priv.commandSet.seekActor2->pending()) seekActor(priv.seekActors[1]);
    if (priv.commandSet.seekActor3->pending()) seekActor(priv.seekActors[2]);

    if (priv.commandSet.pfStart->pending())
    {
        priv.pfStart = priv.tilePos;
        PathFinder::Traverse(priv.pfStart.v[0], priv.pfStart.v[1], priv.pfEnd.v[0],
                             priv.pfEnd.v[1]);
    }

    if (priv.commandSet.pfEnd->pending())
    {
        priv.pfEnd = priv.tilePos;
        PathFinder::Traverse(priv.pfStart.v[0], priv.pfStart.v[1], priv.pfEnd.v[0],
                             priv.pfEnd.v[1]);
    }

    if (priv.commandSet.pfAddBlockActor->pending())
    {
        MapTool_PfBlock_t pfBlock;
        memset(&pfBlock, 0, sizeof(pfBlock));
        pfBlock.actor = CURMAPSPOT(1);
        vec_push(priv.pfBlockSeq, MapTool_PfBlock_t, pfBlock);
        updatePfMap();
    }

    if (priv.commandSet.toggle3DView->pending())
    {
        priv.view3D.activeDisplay = !priv.view3D.activeDisplay;
        priv.view3D.captureInput = false;
    }

    bool toggle3DViewCaptureInput = priv.commandSet.toggle3DViewCaptureInput->pending();
    if (toggle3DViewCaptureInput)
    {
        priv.view3D.activeDisplay = !priv.view3D.activeDisplay;
        priv.view3D.captureInput = (priv.view3D.activeDisplay ? true : false);
    }

#ifdef USE_NBHEIGHTS
    if (priv.commandSet.nbRaiseHeight->pending())
    {
        CURMAPHEIGHT(disp.floor)++;
    }
    if (priv.commandSet.nbLowerHeight->pending())
    {
        CURMAPHEIGHT(disp.floor)--;
    }
#endif
    if (priv.commandSet.lightMode->pending())
    {
        priv.nonPodData->lightModeCb();
    }

    if (priv.commandSet.tilesetMode->pending())
    {
        if (!priv.tilesetMode)
        {
            tilesetMapDimensions(priv.mapIndex, priv.tilesetDims);
        }
        priv.nonPodData->tilesetModeCb();
    }

    Point2i tilesetDims;
    if (priv.commandSet.prepareTileset->pending())
    {
        prepareTilesets();
    }

    if (priv.commandSet.clearTileset->pending() &&
        (priv.tilesetMode || tilesetMapDimensions(priv.mapIndex, tilesetDims)))
    {
        clearTilesets();
    }
    if (priv.commandSet.regenerateTilesets->pending())
    {
        clearTilesets();
        prepareTilesetsFromEntries();
    }

    priv.nonPodData->updateFrameTilesetCb();

    if (priv.commandSet.lightScenery->pending())
    {
        lightScenery();
    }

    if (priv.nonPodData->lightScenery.execute)
    {
        lightScenery();
    }

    if (priv.commandSet.agentExecute->pending())
    {
        agentExecute();
    }

    if (priv.commandSet.agentCommandEdit->pending())
    {
        const char *groupPath[] = {"mapTool", "agent"};
        priv.edit->setActive(true);
        priv.edit->beginStringEdit(groupPath, 2, "agentCommand");
    }

    if (priv.commandSet.setMark->pending())
    {
        setMark();
    }

    auto& roomOutline = priv.nonPodData->roomOutline;
    if (roomOutline.execute)
    {
        roomOutline.execute = false;
        roomOutline.sourceRoomPos = resolveRoomOutlineSourcePos();

        MapAgent agent(&priv.maps[priv.mapIndex], priv.tilePos);
        agent.applyRoomOutline(roomOutline);

        snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                 "roomOutline applied: side=%s w=%d h=%d", AgentSide_Str[roomOutline.side],
                 roomOutline.w, roomOutline.h);
    }

    auto& lightHalo = priv.nonPodData->lightHalo;
    if (lightHalo.execute)
    {
        lightHalo.execute = false;

        MapAgent agent(&priv.maps[priv.mapIndex], priv.tilePos);
        agent.applyLightHalo(lightHalo);

        snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                 "lightHalo applied: tileRadius=%d", lightHalo.tileRadius);
    }

    if (priv.nonPodData->sceneryBlocking.execute)
    {
        agentRunSceneryBlocking();
    }

    if (priv.nonPodData->enginePrompt.execute)
    {
        agentRunEnginePrompt();
    }

    if (priv.agentThreadDone)
    {
        agentFinish();
    }

    int key_id = 0;
    std::for_each(&priv.numberDownCommands[0], &priv.numberDownCommands[10],
                  [&](auto p_cmd) {
                      if (p_cmd->pending())
                      {
                          priv.nonPodData->numberDownCb(key_id);
                      }
                      ++key_id;
                  });

    checkTileReplace();
    checkInsertActorBlock();

#ifdef USE_IMGUI
    if (view3DHasFocus() && !Imgui::wantsCaptureKeyboard()) updateView3D();
#else
    if (view3DHasFocus() && !priv.edit->isActive()) updateView3D();
#endif

    mapHistoryUpdate();

    if (priv.view3D.activeDisplay != activeView3DWindow.activeDisplay ||
        priv.view3D.scale != activeView3DWindow.scale)
    {
        // update player position only when activating 3d view
        if (priv.view3D.activeDisplay != activeView3DWindow.activeDisplay &&
            priv.view3D.activeDisplay)
        {
            int i;
            Point2f pos;
            for (i = 0; i < 2; i++)
            {
                lwlib_C(pos, i) = (lwlib_C(priv.tilePos, i) + lwlib_C(priv.tileMove, i));
            }
            activeView3DWindow.playerPos = pos;

            anglefrac = 0;
            memset(buttonstate, 0, sizeof(buttonstate));
        }

        activeView3DWindow.activeDisplay = priv.view3D.activeDisplay;
        activeView3DWindow.scale = priv.view3D.scale;
        prepare3DView();
    }
}

void MapTool::drawView3D(Gl *gl)
{
    int i;
    MapTool_Map_t *map;

    map = &priv.maps[priv.mapIndex];

    gamestate.mapon = priv.mapIndex;
    CA_CacheMap(gamestate.mapon);
    for (i = 0; i < MAPPLANES; i++)
    {
        memcpy(mapsegs[i], map->planes[i], maparea * 2);
    }
    memcpy(mapsegs[2], map->floorplane, maparea * 2);
    // TODO: copy map->lightplane into a mapsegs[3]?
    SetupGameLevel();

    player->x = fixedpt_rconst(activeView3DWindow.playerPos.v[0]);
    player->y = fixedpt_rconst(activeView3DWindow.playerPos.v[1]);
    player->tilex = (player->x >> TILESHIFT);
    player->tiley = (player->y >> TILESHIFT);
    player->fineangle = (int)activeView3DWindow.playerFineAngle;
    player->angle = player->fineangle * ANGLES / FINEANGLES;

    // show hands in capture input mode
    invisiblemode = (priv.view3D.captureInput ? 0 : 1);

    ThreeDRefresh();

    SDL_BlitSurface(screenBuffer, NULL, activeView3DWindow.renderSurf, NULL);

    const int windowWidth = gl->getWidth();
    const int windowHeight = gl->getHeight();
    const int mapViewRight = windowWidth -
        (Imgui::toolLayout() == Imgui::ToolLayout::RightSidebar ?
         (int)Imgui::reservedToolPanelWidth() : 0);
    gl->transferSurfPixels(activeView3DWindow.renderSurf, mapViewRight - viewwidth,
                           (windowHeight - viewheight) / 2);
    // glRasterPos2i(screenWidth-viewwidth,(screenHeight-viewheight)/2);
    // glPixelZoom(1.0,-1.0);
    // glDrawPixels(activeView3DWindow.renderSurf->w, activeView3DWindow.renderSurf->h,
    // GL_RGBA, GL_UNSIGNED_BYTE, (GLbyte*)activeView3DWindow.renderSurf->pixels);
}

void MapTool::agentFinish()
{
    using json = nlohmann::ordered_json;
    
    if (!priv.agentThread)
        return;

    printf("Joining thread\n");
    priv.agentThread->join();
    delete priv.agentThread;
    priv.agentThread = nullptr;
    priv.agentThreadDone = false;
    printf("Joined thread\n");

    if (priv.agentPromptTargetActive)
    {
        priv.agentPromptTargetActive = false;
        if (priv.agentExitCode == 0)
        {
            snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer), "Pi idle (session saved)");
        }
        else
        {
            snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                     "Error: Pi exited with status %d", priv.agentExitCode.load());
        }
        return;
    }

    auto agentDir =
        priv.nonPodData->programDataPath / "agent_data";
    auto opsPath = agentDir / "agent_ops.json";
    auto ctxPath = agentDir / "agent_context.json";
    auto promptPath = agentDir / "agent_prompt.txt";

    MapAgent agent(&priv.maps[priv.mapIndex], priv.tilePos);

    if (std::filesystem::exists(opsPath))
    {
        // Read raw JSON to detect room_outline operations
        std::ifstream opsFile(opsPath.string());
        json opsJson;
        bool hasRoomOutline = false;
        bool hasLightHalo = false;
        bool hasLightScenery = false;
        bool hasSceneryBlocking = false;
        bool hasEnginePrompt = false;
        enum class AgentEditGroup
        {
            None,
            RoomOutline,
            LightHalo,
            LightScenery,
            SceneryBlocking,
            EnginePrompt,
        };
        AgentEditGroup focusGroup = AgentEditGroup::None;
        
        if (opsFile.is_open())
        {
            try
            {
                opsFile >> opsJson;
                auto updateSceneryBlocking = [&](const json &sceneryBlockingJson) {
                    const int type = std::stoi(sceneryBlockingJson["type"].get<std::string>());
                    if ((type != none && type != block) ||
                        !TILEINMAP(lwlib_X(priv.tilePos), lwlib_Y(priv.tilePos)))
                    {
                        return;
                    }

                    MapTool_Map_t *map = &priv.maps[priv.mapIndex];
                    const int statInfoId = ED_ActorStatInfo(ed, CURMAPSPOT(1));
                    if (statInfoId < 0)
                    {
                        return;
                    }

                    auto &sceneryBlocking = priv.nonPodData->sceneryBlocking;
                    sceneryBlocking.statInfoId = statInfoId;
                    sceneryBlocking.type = static_cast<ED_Stat_t>(type);
                    sceneryBlocking.execute = false;
                    hasSceneryBlocking = true;
                    if (focusGroup == AgentEditGroup::None)
                        focusGroup = AgentEditGroup::SceneryBlocking;
                    printf("AGENT: scenery_blocking op loaded, Edit pane activated\n");
                };
                
                // Check if ops file contains a room_outline operation
                // Try array format first: {"ops":[{...},{...}]}
                json opsArray = opsJson["ops"];
                if (opsArray.dump() != "null" && opsArray.size() > 0)
                {
                    for (size_t i = 0; i < opsArray.size(); i++)
                    {
                        const json &opItem = opsArray[i];
                        json roomOutlineField = opItem["room_outline"];
                        
                        if (roomOutlineField.dump() != "null")
                        {
                            hasRoomOutline = true;
                            const json &roomOutlineJson = roomOutlineField;
                            
                            // Update the room outline struct with only specified fields
                            MapAgent::RoomOutline_UpdateFromJson(
                                &priv.nonPodData->roomOutline,
                                &roomOutlineJson,
                                &priv.tilePos);
                            if (focusGroup == AgentEditGroup::None)
                                focusGroup = AgentEditGroup::RoomOutline;
                            printf("AGENT: room_outline op loaded, Edit pane activated\n");
                        }

                        json lightHaloField = opItem["light_halo"];
                        if (lightHaloField.dump() != "null")
                        {
                            hasLightHalo = true;
                            const json &lightHaloJson = lightHaloField;

                            MapAgent::LightHalo_UpdateFromJson(
                                &priv.nonPodData->lightHalo,
                                &lightHaloJson);
                            if (focusGroup == AgentEditGroup::None)
                                focusGroup = AgentEditGroup::LightHalo;
                            printf("AGENT: light_halo op loaded, Edit pane activated\n");
                        }

                        json lightSceneryField = opItem["light_scenery"];
                        if (lightSceneryField.dump() != "null")
                        {
                            hasLightScenery = true;
                            MapAgent::LightScenery_UpdateFromJson(
                                &priv.nonPodData->lightScenery,
                                &lightSceneryField);
                            if (focusGroup == AgentEditGroup::None)
                                focusGroup = AgentEditGroup::LightScenery;
                            printf("AGENT: light_scenery op loaded, Edit pane activated\n");
                        }

                        json sceneryBlockingField = opItem["scenery_blocking"];
                        if (sceneryBlockingField.dump() != "null")
                        {
                            updateSceneryBlocking(sceneryBlockingField);
                        }

                        json enginePromptField = opItem["engine_prompt"];
                        if (enginePromptField.dump() != "null")
                        {
                            hasEnginePrompt = true;
                            if (focusGroup == AgentEditGroup::None)
                                focusGroup = AgentEditGroup::EnginePrompt;
                            printf("AGENT: engine_prompt op loaded, Edit pane activated\n");
                        }
                    }
                }
                // Try single operation format: {"room_outline":{...}} or {"light_halo":{...}}
                if (!hasRoomOutline)
                {
                    json roomOutlineField = opsJson["room_outline"];
                    if (roomOutlineField.dump() != "null")
                    {
                        hasRoomOutline = true;
                        const json &roomOutlineJson = roomOutlineField;
                        MapAgent::RoomOutline_UpdateFromJson(&priv.nonPodData->roomOutline,
                                                             &roomOutlineJson, &priv.tilePos);
                        if (focusGroup == AgentEditGroup::None)
                            focusGroup = AgentEditGroup::RoomOutline;
                        printf("AGENT: room_outline op loaded, Edit pane activated\n");
                    }
                }

                if (!hasLightHalo)
                {
                    json lightHaloField = opsJson["light_halo"];
                    if (lightHaloField.dump() != "null")
                    {
                        hasLightHalo = true;
                        const json &lightHaloJson = lightHaloField;
                        MapAgent::LightHalo_UpdateFromJson(&priv.nonPodData->lightHalo,
                                                           &lightHaloJson);
                        if (focusGroup == AgentEditGroup::None)
                            focusGroup = AgentEditGroup::LightHalo;
                        printf("AGENT: light_halo op loaded, Edit pane activated\n");
                    }
                }

                if (!hasLightScenery)
                {
                    json lightSceneryField = opsJson["light_scenery"];
                    if (lightSceneryField.dump() != "null")
                    {
                        hasLightScenery = true;
                        MapAgent::LightScenery_UpdateFromJson(
                            &priv.nonPodData->lightScenery, &lightSceneryField);
                        if (focusGroup == AgentEditGroup::None)
                            focusGroup = AgentEditGroup::LightScenery;
                        printf("AGENT: light_scenery op loaded, Edit pane activated\n");
                    }
                }

                if (!hasSceneryBlocking)
                {
                    json sceneryBlockingField = opsJson["scenery_blocking"];
                    if (sceneryBlockingField.dump() != "null")
                    {
                        updateSceneryBlocking(sceneryBlockingField);
                    }
                }

                if (!hasEnginePrompt)
                {
                    json enginePromptField = opsJson["engine_prompt"];
                    if (enginePromptField.dump() != "null")
                    {
                        hasEnginePrompt = true;
                        if (focusGroup == AgentEditGroup::None)
                            focusGroup = AgentEditGroup::EnginePrompt;
                        printf("AGENT: engine_prompt op loaded, Edit pane activated\n");
                    }
                }
            } catch (const std::exception &e)
            {
                SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not parse editor agent operations: %s",
                             e.what());
            }
        }
        
        // Now parse and apply operations (skips room_outline in applyOps)
        auto ops = MapAgent::parseOpsFile(opsPath.string());
        agent.applyOps(ops);
        
        if (hasRoomOutline || hasLightHalo || hasSceneryBlocking || hasEnginePrompt)
        {
            // Activate Edit pane and navigate to the configured deferred op group.
            priv.edit->setActive(true);

            if (focusGroup == AgentEditGroup::RoomOutline)
            {
                const char *navigationPath[] = {"mapTool", "agent", "roomOutline"};
                priv.edit->navigateGroupItem(navigationPath, 3);
            }
            else if (focusGroup == AgentEditGroup::LightHalo)
            {
                const char *navigationPath[] = {"mapTool", "agent", "lightHalo"};
                priv.edit->navigateGroupItem(navigationPath, 3);
            }
            else if (focusGroup == AgentEditGroup::LightScenery)
            {
                const char *navigationPath[] = {"mapTool", "agent", "lightScenery"};
                priv.edit->navigateGroupItem(navigationPath, 3);
            }
            else if (focusGroup == AgentEditGroup::SceneryBlocking)
            {
                const char *navigationPath[] = {"mapTool", "agent", "sceneryBlocking"};
                priv.edit->navigateGroupItem(navigationPath, 3);
            }
            else if (focusGroup == AgentEditGroup::EnginePrompt)
            {
                const char *groupPath[] = {"mapTool", "agent", "enginePrompt"};
                priv.edit->setActive(true);
                priv.edit->beginStringEdit(groupPath, 3, "prompt");
            }

            if (hasRoomOutline && hasLightHalo)
            {
                snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                         "Room outline + light halo configured - review and execute in Edit pane");
            }
            else if (hasRoomOutline)
            {
                snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                         "Room outline configured - review and execute in Edit pane");
            }
            else if (hasLightScenery)
            {
                snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                         "Scenery lighting configured - review and execute in Edit pane");
            }
            else if (hasSceneryBlocking)
            {
                snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                         "Scenery blocking configured - review and execute in Edit pane");
            }
            else if (hasEnginePrompt)
            {
                snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                         "Engine prompt - enter your request and execute");
            }
            else
            {
                snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                         "Light halo configured - review and execute in Edit pane");
            }
        }
        else
        {
            snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                     "OK (%zu ops applied)", ops.ops.size());
        }
    }
    else
    {
        snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                 "Error: no ops file produced");
    }

    //std::filesystem::remove(ctxPath);
    //std::filesystem::remove(promptPath);
}



void MapTool::agentExecute()
{
    // Don't start a new agent if one is already running.
    if (priv.agentThread && priv.agentThread->joinable())
        return;

    const char *historyPath[] = {"mapTool", "agent"};
    priv.edit->addStringHistoryEntry(historyPath, 2, "agentCommand", priv.agentCommandBuffer);

    priv.agentPromptTargetActive = false;
    MapAgent agent(&priv.maps[priv.mapIndex], priv.tilePos);

    auto agentDir =
        priv.nonPodData->programDataPath / "agent_data";
    std::filesystem::create_directories(agentDir);

    // 1. Export context
    auto ctxPath = agentDir / "agent_context.json";
    if (!agent.exportContext(ctxPath.string()))
    {
        snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                 "Error: failed to export context");
        return;
    }

    // 2. Build the pi command line.
    //    Write the prompt to a temp file so we don't have to shell-escape it.
    auto opsPath = agentDir / "agent_ops.json";
    std::string promptSuffix =
        MapAgent::buildPromptSuffix(priv.agentCommandBuffer, opsPath.string());

    auto promptPath = agentDir / "agent_prompt.txt";
    {
        std::ofstream ofs(promptPath.string());
        if (!ofs.is_open())
        {
            snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                     "Error: failed to write prompt file");
            std::filesystem::remove(ctxPath);
            return;
        }
        ofs << promptSuffix;
    }

    // 3. Run Pi subprocess in a background thread so we don't block the UI.
    snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
             "Running agent...");

    std::string cmd = "pi -p --no-session";
    if (priv.agentModelBuffer[0] != '\0')
        cmd += " --model " + ShellQuote(priv.agentModelBuffer);
    cmd += " -a @" + ctxPath.string() + " @" + promptPath.string();
    std::string opsPathStr = opsPath.string();

    priv.agentThreadDone = false;
    priv.agentThread = new std::thread([cmd, opsPathStr, this]() {
        printf("Issuing system cmd: %s\n", cmd.c_str());
        system(cmd.c_str());

        // Prettify the ops JSON so it's human-readable.
        if (0 && std::filesystem::exists(opsPathStr))
        {
            try
            {
                std::ifstream ifs(opsPathStr);
                if (ifs.is_open())
                {
                    nlohmann::json j;
                    ifs >> j;
                    ifs.close();
                    std::ofstream ofs(opsPathStr);
                    ofs << j.dump(2);
                }
            }
            catch (...)
            {
                // If prettification fails, leave the file as-is.
            }
        }

        priv.agentThreadDone = true;
    });
}

void MapTool::agentRunSceneryBlocking()
{
    auto &sceneryBlocking = priv.nonPodData->sceneryBlocking;
    sceneryBlocking.execute = false;

    if (priv.agentThread && priv.agentThread->joinable())
    {
        snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                 "Error: another Pi session is already running");
        return;
    }

    if (priv.nonPodData->promptTargetPath.empty())
    {
        snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                 "Error: start with --prompt-target-path");
        return;
    }

    if (!std::filesystem::is_directory(priv.nonPodData->promptTargetPath))
    {
        snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                 "Error: prompt target path is not a directory");
        return;
    }

    if (sceneryBlocking.statInfoId < 0 ||
        (sceneryBlocking.type != none && sceneryBlocking.type != block))
    {
        snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                 "Error: scenery blocking must use type none or block");
        return;
    }

    const int type = sceneryBlocking.type;
    const char *typeName = ED_Stat_Str[type];
    std::ostringstream prompt;
    prompt << "change the type of statInfo " << sceneryBlocking.statInfoId << " to " << type << " (" << typeName
           << ")\n\nModify games/legacy_newedition/editstate.wle to affect the statInfo type.\n";

    const auto agentDir = priv.nonPodData->programDataPath / "agent_data";
    const auto sessionDir = agentDir / "pi_sessions";
    const auto promptPath = agentDir / "scenery_blocking_prompt.txt";
    std::error_code ec;
    std::filesystem::create_directories(sessionDir, ec);
    if (ec)
    {
        snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                 "Error: failed to create Pi session directory");
        return;
    }

    std::ofstream promptFile(promptPath);
    if (!promptFile.is_open())
    {
        snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                 "Error: failed to write Pi prompt");
        return;
    }
    promptFile << prompt.str();
    promptFile.close();

    constexpr const char *sessionId = "editor-scenery-statinfo";
    const std::string targetPath = priv.nonPodData->promptTargetPath.string();
    const std::string sessionPath = sessionDir.string();
    printf("cd %s && pi --session-dir %s --session-id %s\n", ShellQuote(targetPath).c_str(),
           ShellQuote(sessionPath).c_str(), sessionId);

    const std::string piCommand =
        "cd " + ShellQuote(targetPath) + " && pi -p -a --session-dir " + ShellQuote(sessionPath) +
        " --session-id " + sessionId + " @" + ShellQuote(promptPath.string());
    priv.agentPromptTargetActive = true;
    priv.agentThreadDone = false;
    priv.agentExitCode = -1;
    snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer), "Pi thinking...");
    priv.agentThread = new std::thread([piCommand, this]() {
        priv.agentExitCode = system(piCommand.c_str());
        priv.agentThreadDone = true;
    });
}

void MapTool::agentRunEnginePrompt()
{
    auto &enginePrompt = priv.nonPodData->enginePrompt;
    enginePrompt.execute = false;
    MapTool_Map_t *map = &priv.maps[priv.mapIndex];

    if (priv.agentThread && priv.agentThread->joinable())
    {
        snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                 "Error: another Pi session is already running");
        return;
    }

    if (priv.nonPodData->promptTargetPath.empty())
    {
        snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                 "Error: start with --prompt-target-path");
        return;
    }

    if (!std::filesystem::is_directory(priv.nonPodData->promptTargetPath))
    {
        snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                 "Error: prompt target path is not a directory");
        return;
    }

    // Collect affected actor IDs from cursor or selection box.
    std::vector<int> actorIds;
    const int cx = lwlib_X(priv.tilePos);
    const int cy = lwlib_Y(priv.tilePos);

    // Collect from active tile box selection (forming or formed).
    if (priv.yank.mode == MapTool_YankMode::TileBox)
    {
        const Box2i box = box_normalize(priv.yank.tileBox);
        const Point2i lower = box.p[0];
        const Point2i span = box_span(box);
        std::set<int> seen;
        for (int y = lower.v[1]; y <= lower.v[1] + span.v[1]; y++)
        {
            for (int x = lower.v[0]; x <= lower.v[0] + span.v[0]; x++)
            {
                if (!TILEINMAP(x, y))
                    continue;
                int actor = MAPSPOT(x, y, 1);
                if (actor != 0 && seen.find(actor) == seen.end())
                {
                    seen.insert(actor);
                    actorIds.push_back(actor);
                }
            }
        }
    }
    else
    {
        // Single actor at cursor.
        if (TILEINMAP(cx, cy))
        {
            int actor = MAPSPOT(cx, cy, 1);
            if (actor != 0)
                actorIds.push_back(actor);
        }
    }

    // Build preamble + user prompt.
    std::string preamble = MapAgent::buildEnginePromptPreamble(actorIds);
    std::string fullPrompt = preamble + "\n" + priv.nonPodData->enginePrompt.prompt;

    const auto agentDir = priv.nonPodData->programDataPath / "agent_data";
    const auto sessionDir = agentDir / "pi_sessions";
    const auto promptPath = agentDir / "engine_prompt.txt";
    std::error_code ec;
    std::filesystem::create_directories(sessionDir, ec);
    if (ec)
    {
        snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                 "Error: failed to create Pi session directory");
        return;
    }

    std::ofstream promptFile(promptPath);
    if (!promptFile.is_open())
    {
        snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer),
                 "Error: failed to write Pi prompt");
        return;
    }
    promptFile << fullPrompt;
    promptFile.close();

    // Use a unique session ID so each execute starts a fresh session.
    char sessionId[64];
    snprintf(sessionId, sizeof(sessionId), "editor-engine-prompt-%lld",
             (long long)time(nullptr));
    const std::string targetPath = priv.nonPodData->promptTargetPath.string();
    const std::string sessionPath = sessionDir.string();
    printf("cd %s && pi --session-dir %s --session-id %s\n", ShellQuote(targetPath).c_str(),
           ShellQuote(sessionPath).c_str(), sessionId);

    std::string piCommand =
        "cd " + ShellQuote(targetPath) + " && pi -p -a --session-dir " + ShellQuote(sessionPath) +
        " --session-id " + sessionId;
    if (enginePrompt.model[0] != '\0')
        piCommand += " --model " + ShellQuote(enginePrompt.model);
    piCommand += " @" + ShellQuote(promptPath.string());
    priv.agentPromptTargetActive = true;
    priv.agentThreadDone = false;
    priv.agentExitCode = -1;
    snprintf(priv.agentStatusBuffer, sizeof(priv.agentStatusBuffer), "Pi thinking...");
    priv.agentThread = new std::thread([piCommand, this]() {
        priv.agentExitCode = system(piCommand.c_str());
        priv.agentThreadDone = true;
    });
}

lwlib::Point2i MapTool::tilesetCorner() const
{
    const auto& tileset_bounds = priv.tilesetBounds;
    return vec2i(lwlib_X(priv.tilePos) * tileset_bounds.p[1].v[0] + tileset_bounds.p[0].v[0],
                 lwlib_Y(priv.tilePos) * tileset_bounds.p[1].v[1] + tileset_bounds.p[0].v[1]);
}

lwlib::Point2i MapTool::tilesetPos() const
{
    const auto &tileset_bounds = priv.tilesetBounds;
    const int tileset_w = tileset_bounds.p[1].v[0];
    const int tileset_h = tileset_bounds.p[1].v[1];
    return vec2i((priv.tilePos.v[0] - tileset_bounds.p[0].v[0]) / tileset_w,
                 (priv.tilePos.v[1] - tileset_bounds.p[0].v[1]) / tileset_h);
}

void MapTool::draw(Gl *gl)
{
    gl->pushMatrix();

    gl->translateMatrix(lwlib_ExpandVector(priv.pan));
    gl->translateMatrix((int)Imgui::mapViewOriginX(), 0, 0);

    const int grid = priv.grid;

    for (int half = 0; half < 2; half++)
    {
        if (half == 0)
        {
            glEnable(GL_SCISSOR_TEST);
            glScissor((int)Imgui::mapViewOriginX(), 0,
                      getActiveViewDims().v[0], getActiveViewDims().v[1]);
            gl->pushMatrix();
            priv.nonPodData->drawTilesCb();
        }
        else if (!activeView3DWindow.activeDisplay &&
                 priv.planeEditMode == MapTool_PlaneEditMode::Light)
        {
            glEnable(GL_SCISSOR_TEST);
            glScissor((int)Imgui::mapViewOriginX() + getActiveViewDims().v[0], 0,
                      getActiveViewDims().v[0], getActiveViewDims().v[1]);
            gl->pushMatrix();
            gl->translateMatrix(getActiveViewDims().v[0], 0, 0);
            priv.nonPodData->otherDrawTilesCb();
        }
        else // half == 1
        {
            break;
        }

        priv.gl->drawBox(0, 0, MAPSIZE * grid, MAPSIZE * grid,
                         GAMEPAL_RGBA(LWLIB_MAPTOOL_WHITE, 0), true, 0);

        if (grid > 0)
        {
            Point2i tileset_dims = priv.tilesetDims;
            bool tileset_map = false;
            if (priv.mapIndex >= 0 && priv.mapIndex < vec_size(priv.rawMapEntrySeq))
            {
                const auto &entry = vec_at(priv.rawMapEntrySeq, priv.mapIndex);
                tileset_map = entry.isTileset;
                if (entry.isTileset)
                {
                    tileset_dims = entry.tilesetDims;
                }
            }

            if (tileset_map || priv.tilesetMode)
            {
                const auto guide_color = GAMEPAL_RGBA(LWLIB_MAPTOOL_RED, 128);
                const int adjx = priv.tilesetAdjust.v[0] % tileset_dims.v[0];
                const int adjy = priv.tilesetAdjust.v[1] % tileset_dims.v[1];
                for (int x = adjx; x < MAPSIZE; x += tileset_dims.v[0])
                {
                    priv.gl->drawLine(x * grid, 0, x * grid, MAPSIZE * grid, guide_color);
                }
                for (int y = adjy; y < MAPSIZE; y += tileset_dims.v[1])
                {
                    priv.gl->drawLine(0, y * grid, MAPSIZE * grid, y * grid, guide_color);
                }
            }
        }

        const auto tileset_corner = tilesetCorner();
        const auto tileset_bounds = priv.tilesetBounds;
        priv.gl->drawBox(
            tileset_corner.v[0] * grid,
            tileset_corner.v[1] * grid,
            tileset_bounds.p[1].v[0] * grid, tileset_bounds.p[1].v[1] * grid,
            GAMEPAL_RGBA(LWLIB_MAPTOOL_RED, 192), BOX_USE_LINES, 0);

        drawTileCursor();
        drawTileBox();

        gl->popMatrix();
        glDisable(GL_SCISSOR_TEST);
    }

    gl->popMatrix();

    if (activeView3DWindow.activeDisplay) drawView3D(gl);

    priv.nonPodData->drawTileInfoCb();
#ifndef USE_IMGUI
    if (priv.tileInfoBuffer[0] != '\0')
    {
        priv.font->printPosFit(vec2i_zero(), priv.tileInfoBuffer);
    }
#endif
    drawMessageQueue();
}

void MapTool::drawImgui()
{
    static int previousToolPanelWidth = 0;
    static int previousWindowWidth = 0;
    static int previousWindowHeight = 0;
    const int toolPanelWidth = (int)Imgui::reservedToolPanelWidth();
    const int windowWidth = priv.gl->getWidth();
    const int windowHeight = priv.gl->getHeight();
    if ((toolPanelWidth != previousToolPanelWidth ||
         windowWidth != previousWindowWidth ||
         windowHeight != previousWindowHeight) && activeView3DWindow.activeDisplay)
        prepare3DView();
    previousToolPanelWidth = toolPanelWidth;
    previousWindowWidth = windowWidth;
    previousWindowHeight = windowHeight;

    if (priv.picker->imgui())
    {
        pickerReturned();
    }

    const ImGuiIO &io = ImGui::GetIO();
    if (priv.planeEditMode != MapTool_PlaneEditMode::Light && !view3DHasFocus() &&
        !priv.picker->imguiHovered() && !Imgui::wantsCaptureKeyboard() && !io.KeyMods)
    {
        for (int slot = 0; slot < 9; ++slot)
        {
            if (ImGui::IsKeyPressed((ImGuiKey)(ImGuiKey_1 + slot)))
                priv.numberDownCommands[slot + 1]->trigger();
        }
    }

    if (Imgui::toolPanelsDocked() &&
        !Imgui::toolPanelFloating(Imgui::ToolPanel::MapTools))
        Imgui::setNextToolPanelGeometry(Imgui::ToolPanel::MapTools);
    else
        Imgui::setNextFloatingToolPanelGeometry(Imgui::ToolPanel::MapTools);
    Imgui::pushToolPanelContentInset(Imgui::ToolPanel::MapTools);
    if (ImGui::Begin("Map tools##maptool", nullptr,
                     Imgui::toolPanelWindowFlags(Imgui::ToolPanel::MapTools)))
    {
        drawImguiMapTools();
    }
    ImGui::End();
    Imgui::popToolPanelContentInset();
    drawImguiTilesetTools();
    drawStatusAndMessages();
    Imgui::drawToolPanelDivider();
}

void MapTool::drawImguiMapTools()
{
#ifdef USE_IMGUI
    Imgui::drawToolPanelFloatingControl(Imgui::ToolPanel::MapTools);
    ImGui::Text("Map %d   Cursor %d, %d", priv.mapIndex + 1, priv.tilePos.v[0],
                priv.tilePos.v[1]);
    ImGui::Text("Map clicks: Left: %s   Right: %s",
                priv.leftMapClickCommandName != NULL ? priv.leftMapClickCommandName : "Unbound",
                priv.rightMapClickCommandName != NULL ? priv.rightMapClickCommandName : "Unbound");
    Imgui::drawSessionButton();
    const std::string pickerButtonLabel = priv.commandSet.picker->labelWithHotkey("Picker");
    const float paneButtonWidth = (ImGui::GetContentRegionAvail().x -
                                   ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    if (ImGui::Button(pickerButtonLabel.c_str(), ImVec2(paneButtonWidth, 0.0f)))
    {
        priv.picker->toggleImgui();
    }
    Imgui::commandTooltip(*priv.commandSet.picker);
    ImGui::SameLine();
    if (ImGui::Button("Edit pane (;)", ImVec2(paneButtonWidth, 0.0f)))
    {
        priv.edit->setActive(!priv.edit->isActive());
    }
    const bool inLightMode = priv.planeEditMode == MapTool_PlaneEditMode::Light;
    MapTool_ImguiCommandGroup("Common", {
        {"Save maps", priv.commandSet.saveMaps}, {"Load maps", priv.commandSet.loadMaps},
    }, true);
    drawImguiMapHistory();
    if (ImGui::Button("Load single map", ImVec2(-1.0f, 0.0f)))
    {
        priv.nonPodData->selectedSingleMapPath.clear();
        ImGui::OpenPopup("Load single map##fileDialog");
    }
    ImGui::SetNextWindowSize(ImVec2(760.0f, 500.0f), ImGuiCond_Appearing);
    bool fileDialogOpen = true;
    if (ImGui::BeginPopupModal("Load single map##fileDialog", &fileDialogOpen,
                               ImGuiWindowFlags_NoSavedSettings))
    {
        Imgui::drawSessionWindow(false);
        auto &directory = priv.nonPodData->singleMapDialogDirectory;
        auto &selectedPath = priv.nonPodData->selectedSingleMapPath;
        if (ImGui::Button("Parent folder"))
        {
            const auto parent = directory.parent_path();
            if (!parent.empty())
            {
                directory = parent;
                selectedPath.clear();
            }
        }
        ImGui::SameLine();
        ImGui::TextWrapped("%s", directory.string().c_str());

        std::vector<std::pair<std::filesystem::path, bool>> entries;
        std::error_code error;
        for (std::filesystem::directory_iterator it(
                 directory, std::filesystem::directory_options::skip_permission_denied, error),
             end;
             !error && it != end; it.increment(error))
        {
            std::error_code typeError;
            const bool isDirectory = it->is_directory(typeError);
            entries.emplace_back(it->path(), !typeError && isDirectory);
        }
        std::sort(entries.begin(), entries.end(), [](const auto &left, const auto &right) {
            if (left.second != right.second)
            {
                return left.second;
            }
            return left.first.filename().string() < right.first.filename().string();
        });

        auto &previewPath = priv.nonPodData->singleMapPreviewPath;
        auto &previewMap = priv.nonPodData->singleMapPreview;
        bool &previewValid = priv.nonPodData->singleMapPreviewValid;
        if (selectedPath.empty())
        {
            previewPath.clear();
            previewValid = false;
        }
        else if (selectedPath != previewPath)
        {
            previewPath = selectedPath;
            previewValid = MapTool_ReadSingleMapFile(selectedPath, previewMap) ==
                           MapTool_SingleMapReadResult::Success;
        }

        if (ImGui::BeginTable("singleMapBrowser", 2, ImGuiTableFlags_SizingStretchProp))
        {
            ImGui::TableSetupColumn("Files", ImGuiTableColumnFlags_WidthStretch, 1.6f);
            ImGui::TableSetupColumn("Preview", ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableNextColumn();
            if (ImGui::BeginChild("singleMapFiles", ImVec2(0.0f, 320.0f), true))
            {
                if (entries.empty())
                {
                    ImGui::TextDisabled(error ? "Could not read this folder" : "Folder is empty");
                }
                for (const auto &entry : entries)
                {
                    const std::string name = entry.first.filename().string() +
                                             (entry.second ? "/" : "");
                    const bool isSelected = !entry.second && entry.first == selectedPath;
                    if (ImGui::Selectable(name.c_str(), isSelected))
                    {
                        if (entry.second)
                        {
                            directory = entry.first;
                            selectedPath.clear();
                            break;
                        }
                        selectedPath = entry.first;
                    }
                }
            }
            ImGui::EndChild();

            ImGui::TableNextColumn();
            ImGui::TextUnformatted("Map preview");
            if (previewValid)
            {
                ImGui::Text("%d x %d", previewMap.width, previewMap.height);
                char *nameEnd = std::find(
                    previewMap.name, previewMap.name + sizeof(previewMap.name), '\0');
                std::string previewName(previewMap.name, nameEnd);
                for (char &character : previewName)
                {
                    const unsigned char value = static_cast<unsigned char>(character);
                    if (value < 32 || value > 126)
                    {
                        character = '?';
                    }
                }
                ImGui::TextUnformatted(previewName.empty() ? "(unnamed)" : previewName.c_str());
                const ImVec2 available = ImGui::GetContentRegionAvail();
                const float previewSide = std::min(available.x, available.y);
                ImGui::Dummy(ImVec2(available.x, previewSide));

                const float mapAspect = static_cast<float>(previewMap.width) /
                                        static_cast<float>(previewMap.height);
                float imageWidth = previewSide;
                float imageHeight = previewSide;
                if (mapAspect > 1.0f)
                {
                    imageHeight /= mapAspect;
                }
                else
                {
                    imageWidth *= mapAspect;
                }
                const ImVec2 squareStart = ImGui::GetItemRectMin();
                const ImVec2 imageStart(squareStart.x + (available.x - imageWidth) * 0.5f,
                                        squareStart.y + (previewSide - imageHeight) * 0.5f);
                const ImVec2 imageEnd(imageStart.x + imageWidth, imageStart.y + imageHeight);
                ImDrawList *drawList = ImGui::GetWindowDrawList();
                drawList->AddRectFilled(imageStart, imageEnd, IM_COL32(224, 222, 208, 255));

                const float tileWidth = imageWidth / previewMap.width;
                const float tileHeight = imageHeight / previewMap.height;
                const auto colorForTile = [&previewMap](int tileX, int tileY) {
                    const auto tile = previewMap.planes[0][tileY * MapTool_Const::MapSize + tileX];
                    if (tile >= DOORTILE_FIRST && tile <= DOORTILE_LAST)
                    {
                        return IM_COL32(187, 132, 62, 255);
                    }
                    if (tile > 0 && tile < AMBUSHTILE)
                    {
                        return IM_COL32(48, 55, 66, 255);
                    }
                    return ImU32{};
                };
                for (int y = 0; y < previewMap.height; ++y)
                {
                    int x = 0;
                    while (x < previewMap.width)
                    {
                        const ImU32 color = colorForTile(x, y);
                        if (color == 0)
                        {
                            ++x;
                            continue;
                        }
                        const int runStart = x++;
                        while (x < previewMap.width && colorForTile(x, y) == color)
                        {
                            ++x;
                        }
                        drawList->AddRectFilled(
                            ImVec2(imageStart.x + runStart * tileWidth, imageStart.y + y * tileHeight),
                            ImVec2(imageStart.x + x * tileWidth, imageStart.y + (y + 1) * tileHeight),
                            color);
                    }
                }
                drawList->AddRect(imageStart, imageEnd, IM_COL32(40, 40, 40, 255));
            }
            else
            {
                ImGui::TextDisabled("Select a loadable map file to preview it.");
            }
            ImGui::EndTable();
        }

        ImGui::TextWrapped("Selected: %s", selectedPath.empty()
                                                ? "None"
                                                : selectedPath.filename().string().c_str());
        ImGui::BeginDisabled(selectedPath.empty());
        if (ImGui::Button("Load selected map"))
        {
            if (loadSingleMapFile(selectedPath))
            {
                updatePfMap();
            }
            selectedPath.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Cancel") || !fileDialogOpen)
        {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    if (ImGui::Button("Save single map", ImVec2(-1.0f, 0.0f)))
    {
        priv.nonPodData->selectedSingleMapPath.clear();
        ImGui::OpenPopup("Save single map##fileDialog");
    }
    ImGui::SetNextWindowSize(ImVec2(600.0f, 470.0f), ImGuiCond_Appearing);
    bool saveDialogOpen = true;
    if (ImGui::BeginPopupModal("Save single map##fileDialog", &saveDialogOpen,
                               ImGuiWindowFlags_NoSavedSettings))
    {
        Imgui::drawSessionWindow(false);
        auto &directory = priv.nonPodData->singleMapDialogDirectory;
        auto &selectedPath = priv.nonPodData->selectedSingleMapPath;
        if (ImGui::Button("Parent folder"))
        {
            const auto parent = directory.parent_path();
            if (!parent.empty())
            {
                directory = parent;
                selectedPath.clear();
            }
        }
        ImGui::SameLine();
        ImGui::TextWrapped("%s", directory.string().c_str());

        std::vector<std::pair<std::filesystem::path, bool>> entries;
        std::error_code error;
        for (std::filesystem::directory_iterator it(
                 directory, std::filesystem::directory_options::skip_permission_denied, error),
             end;
             !error && it != end; it.increment(error))
        {
            std::error_code typeError;
            const bool isDirectory = it->is_directory(typeError);
            entries.emplace_back(it->path(), !typeError && isDirectory);
        }
        std::sort(entries.begin(), entries.end(), [](const auto &left, const auto &right) {
            if (left.second != right.second)
            {
                return left.second;
            }
            return left.first.filename().string() < right.first.filename().string();
        });

        if (ImGui::BeginChild("singleMapSaveFiles", ImVec2(0.0f, 270.0f), true))
        {
            if (entries.empty())
            {
                ImGui::TextDisabled(error ? "Could not read this folder" : "Folder is empty");
            }
            for (const auto &entry : entries)
            {
                const std::string name = entry.first.filename().string() +
                                         (entry.second ? "/" : "");
                const bool isSelected = !entry.second && entry.first == selectedPath;
                if (ImGui::Selectable(name.c_str(), isSelected))
                {
                    if (entry.second)
                    {
                        directory = entry.first;
                        selectedPath.clear();
                        break;
                    }
                    selectedPath = entry.first;
                    snprintf(priv.nonPodData->singleMapSaveFilename,
                             sizeof(priv.nonPodData->singleMapSaveFilename), "%s",
                             entry.first.filename().string().c_str());
                }
            }
        }
        ImGui::EndChild();

        ImGui::InputText("File name", priv.nonPodData->singleMapSaveFilename,
                         sizeof(priv.nonPodData->singleMapSaveFilename));
        const char *saveFormats[] = {"Raw map", "ChaosEdit"};
        ImGui::Combo("Format", &priv.nonPodData->singleMapSaveFormat, saveFormats,
                     lwlib_CountArray(saveFormats));

        ImGui::BeginDisabled(priv.nonPodData->singleMapSaveFilename[0] == '\0');
        if (ImGui::Button("Save map"))
        {
            const auto savePath = directory / priv.nonPodData->singleMapSaveFilename;
            const std::string savePathString = savePath.string();
            const bool saved = priv.nonPodData->singleMapSaveFormat == 0
                                   ? saveMaps_FileFormatRaw(savePathString.c_str())
                                   : saveMaps_FileFormatCE(savePathString.c_str());
            if (saved)
            {
                auto &source = priv.nonPodData->singleMapSources[priv.mapIndex];
                source.path = savePath;
                source.fileFormat = priv.nonPodData->singleMapSaveFormat == 0
                                        ? MapTool_FileFormat::Raw
                                        : MapTool_FileFormat::CE;
                source.loaded = true;
                enqueueMessage("Saved map to %s", savePath.filename().string().c_str());
            }
            else
            {
                enqueueMessage("Could not save map to %s", savePath.filename().string().c_str());
            }
            selectedPath.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Cancel") || !saveDialogOpen)
        {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    if (ImGui::CollapsingHeader("Lighting", ImGuiTreeNodeFlags_DefaultOpen))
    {
        MapTool_ImguiCommandButton(
            inLightMode ? "Exit light mode" : "Enter light mode", priv.commandSet.lightMode);
        if (inLightMode)
        {
            MapTool_ImguiCommandButton("Change light component",
                                       priv.commandSet.toggleCeilingMode);
        }
        MapTool_ImguiCommandButton("Light scenery", priv.commandSet.lightScenery);
        if (inLightMode)
        {
            MapTool_ImguiCommandButton("Toggle shaded light",
                                       priv.commandSet.toggleShadedLightMode);
            ImGui::TextUnformatted("Light levels");
            if (ImGui::BeginTable("lightLevels", 5, ImGuiTableFlags_SizingStretchSame))
            {
                for (int level = 0; level < 10; ++level)
                {
                    char label[2] = {(char)('0' + level), '\0'};
                    ImGui::TableNextColumn();
                    if (ImGui::Button(label, ImVec2(-1.0f, 0.0f)))
                    {
                        priv.numberDownCommands[level]->trigger();
                    }
                    Imgui::commandTooltip(*priv.numberDownCommands[level]);
                }
                ImGui::EndTable();
            }
        }
    }
    std::vector<std::pair<const char *, Command *>> mapCommands = {
        {"Previous map", priv.commandSet.prevMap}, {"Next map", priv.commandSet.nextMap},
        {"Clear map", priv.commandSet.clearMap}, {"Export config", priv.commandSet.exportConfig},
        {"Next direction", priv.commandSet.nextDir}, {"Next skill", priv.commandSet.nextSkill},
        {"Set fog color", priv.commandSet.setFogColor}, {"Set mark", priv.commandSet.setMark},
        {"Toggle grid", priv.commandSet.toggleGrid},
        {"Cut tile", priv.commandSet.cutTile}, {"Tile box", priv.commandSet.tileBox},
        {"Remove tile", priv.commandSet.removeTile}, {"Yank", priv.commandSet.yankTile},
        {"Paste (spc)", priv.commandSet.pasteTile},
    };
    if (!inLightMode)
    {
        mapCommands.emplace_back("Ceiling mode", priv.commandSet.toggleCeilingMode);
    }
    if (ImGui::CollapsingHeader("Map", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::PushID("Map");
        if (ImGui::BeginTable("commands", 2, ImGuiTableFlags_SizingStretchSame))
        {
            for (const auto &entry : mapCommands)
            {
                ImGui::TableNextColumn();
                if (entry.second == priv.commandSet.cutTile ||
                    entry.second == priv.commandSet.removeTile ||
                    entry.second == priv.commandSet.yankTile ||
                    entry.second == priv.commandSet.pasteTile)
                {
                    MapTool_ImguiCommandBindingButton(
                        entry.first, entry.second, priv.leftMapClickCommand,
                        priv.leftMapClickCommandName, priv.rightMapClickCommand,
                        priv.rightMapClickCommandName);
                }
                else
                {
                    MapTool_ImguiCommandButton(entry.first, entry.second);
                }
            }
            ImGui::EndTable();
        }
        ImGui::PopID();
    }
    MapTool_ImguiCommandGroup("Tile editing", {
        {"Lock tile", priv.commandSet.lockEditTile}, {"Unlock tile", priv.commandSet.unlockEditTile},
        {"Fill paste", priv.commandSet.fillPasteTile}, {"Fix floors", priv.commandSet.fixUpFloors},
        {"Flip X", priv.commandSet.flipXTileBox}, {"Flip Y", priv.commandSet.flipYTileBox},
        {"Flip X and Y", priv.commandSet.flipXyTileBox},
        {"Shift left", priv.commandSet.shiftTileLeft}, {"Shift right", priv.commandSet.shiftTileRight},
        {"Shift up", priv.commandSet.shiftTileUp}, {"Shift down", priv.commandSet.shiftTileDown},
        {"Push wall", priv.commandSet.pushWall}, {"Toggle ambush", priv.commandSet.ambush},
    });
    MapTool_ImguiCommandGroup("Navigation", {
        {"Move cursor left", priv.commandSet.moveTileLeft},
        {"Move cursor right", priv.commandSet.moveTileRight},
        {"Move cursor up", priv.commandSet.moveTileUp},
        {"Move cursor down", priv.commandSet.moveTileDown},
        {"Move view left", priv.commandSet.moveViewLeft},
        {"Move view right", priv.commandSet.moveViewRight},
        {"Move view up", priv.commandSet.moveViewUp},
        {"Move view down", priv.commandSet.moveViewDown},
        {"Zoom in", priv.commandSet.zoomIn}, {"Zoom out", priv.commandSet.zoomOut},
        {"Pan view", priv.commandSet.panView},
    });
    MapTool_ImguiCommandGroup("Actors and pathfinding", {
        {"Seek actor 1", priv.commandSet.seekActor1},
        {"Seek actor 2", priv.commandSet.seekActor2},
        {"Seek actor 3", priv.commandSet.seekActor3},
        {"Path start", priv.commandSet.pfStart}, {"Path end", priv.commandSet.pfEnd},
        {"Block actor", priv.commandSet.pfAddBlockActor},
    });
    MapTool_ImguiCommandGroup("Views and tools", {
        {"Toggle 3D view", priv.commandSet.toggle3DView},
        {"3D view captures input", priv.commandSet.toggle3DViewCaptureInput},
#ifdef USE_NBHEIGHTS
        {"Raise height", priv.commandSet.nbRaiseHeight},
        {"Lower height", priv.commandSet.nbLowerHeight},
#endif
    });
#endif
}

void MapTool::drawImguiTilesetTools()
{
#ifdef USE_IMGUI
    auto &data = *priv.nonPodData;
    Point2i dims;
    if (!tilesetMapDimensions(priv.mapIndex, dims))
    {
        data.tilesetToolsMapIndex = -1;
        return;
    }

    if (data.tilesetToolsMapIndex != priv.mapIndex)
    {
        data.tilesetToolsMapIndex = priv.mapIndex;
        data.tilesetToolsOpen = true;
        ImGui::SetNextWindowCollapsed(false);
    }
    if (!data.tilesetToolsOpen)
    {
        return;
    }

    const std::pair<const char *, Command *> commands[] = {
        {priv.tilesetMode ? "Exit tileset mode" : "Enter tileset mode", priv.commandSet.tilesetMode},
        {"Prepare tilesets", priv.commandSet.prepareTileset},
        {"Clear tilesets", priv.commandSet.clearTileset},
        {"Regenerate tilesets", priv.commandSet.regenerateTilesets},
    };
    float labelWidth = 0.0f;
    for (const auto &entry : commands)
    {
        const auto label = entry.second->labelWithHotkey(entry.first);
        labelWidth = std::max(labelWidth, ImGui::CalcTextSize(label.c_str()).x);
    }
    const auto &style = ImGui::GetStyle();
    const float minimumWidth = labelWidth + 2.0f * (style.WindowPadding.x + style.FramePadding.x)
                               + style.ScrollbarSize;
    const float initialWidth = std::max(320.0f, minimumWidth);
    const float mapRight = ImGui::GetIO().DisplaySize.x - Imgui::reservedToolPanelWidth();
    Imgui::setNextToolWindowGeometry(ImVec2(std::max(0.0f, mapRight - 12.0f - initialWidth), 12.0f),
                                     ImVec2(initialWidth, 0.0f),
                                     ImVec2(minimumWidth, style.WindowMinSize.y),
                                     ImVec2(initialWidth, style.WindowMinSize.y));
    if (ImGui::Begin("Tileset operations", &data.tilesetToolsOpen,
                     ImGuiWindowFlags_NoFocusOnAppearing))
    {
        ImGui::Text("Tileset size %d x %d", dims.v[0], dims.v[1]);
        for (const auto &entry : commands)
        {
            MapTool_ImguiCommandButton(entry.first, entry.second);
        }
    }
    ImGui::End();
#endif
}

bool MapTool::pickerPending()
{
    bool pending;

    pending = priv.pickerPending;
    if (pending)
    {
        priv.pickerPending = false;
    }

    return pending;
}

void MapTool::pickerReturned()
{
    pickerReturned(priv.picker->getObjType(), priv.picker->tileSelector());
}

void MapTool::pickerReturned(Picker_ObjType::e pickerObjType, int pickerTile)
{
    setYankMode(MapTool_YankMode::Picker);

    if (pickerObjType == Picker_ObjType::Tileset)
    {
        matchTilesetDims(pickerObjType, pickerTile);
        enterTilesetMode();
    }
    else if (priv.tilesetMode)
    {
        leaveTilesetMode();
    }

    if (priv.yank.mode != MapTool_YankMode::Picker ||
        pickerObjType != Picker_ObjType::Tileset)
    {
        return;
    }

    const auto &tilesets = priv.nonPodData->tilesets;
    const auto tilesetIt = tilesets.find(pickerTile);
    const auto &dims = priv.nonPodData->tilesetDimsByIdRange;
    const auto tileset_bounds = priv.tilesetBounds;
    const auto it = std::find_if(std::begin(dims), std::end(dims),
                                 [pickerTile, tileset_dims = tileset_bounds.p[1]](auto value) {
                                     const auto id = static_cast<std::size_t>(pickerTile);
                                     const auto range = value.first;
                                     return id >= range.first && id < range.second &&
                                         vec_equal(tileset_dims, value.second, {});
                                 });
    if (tilesetIt != std::end(tilesets) && it != std::end(dims))
    {
        priv.yank.tileset = tilesetIt->second;
        priv.yank.tilesetTargetLayers.fill(true);
    }
    else
    {
        enqueueMessage("Cannot use tileset %d from picker", pickerTile);
    }
}

int MapTool::getPickerDoorThemeTile()
{
    return priv.maps[priv.mapIndex].planes[0][MapTool_Const::MapArea - 1];
}

void MapTool::enterLightMode()
{
    auto data = priv.nonPodData;
    data->drawTilesCb = std::bind(&MapTool::drawTilesLightMode, this);
    data->otherDrawTilesCb = std::bind(&MapTool::drawTiles, this);
    data->lightModeCb = std::bind(&MapTool::leaveLightMode, this);
    data->toggleCeilingModeCb = std::bind(&MapTool::toggleLightTileComponent, this);
    data->toggleShadedLightModeCb = std::bind(&MapTool::enterShadedLightMode, this);
    data->yankTileCb = std::bind(&MapTool::yankTileLightMode, this);
    data->pasteTileCb = std::bind(&MapTool::pasteTileLightMode, this);
    data->numberDownCb =
        std::bind(&MapTool::setTileLightLevel, this, std::placeholders::_1);
    data->drawTileInfoCb = std::bind(&MapTool::drawTileInfoLightMode, this);
    priv.planeEditMode = MapTool_PlaneEditMode::Light;
    priv.mouse->setHalfVidWidthMode(true);
    disp.floor = true;
    disp.ceil = false;
    if (priv.isShadedLightMode)
    {
        enterShadedLightMode();
    }
}

void MapTool::leaveLightMode()
{
    auto data = priv.nonPodData;
    data->drawTilesCb = std::bind(&MapTool::drawTiles, this);
    data->otherDrawTilesCb = [] {};
    data->lightModeCb = std::bind(&MapTool::enterLightMode, this);
    data->toggleCeilingModeCb = std::bind(&MapTool::toggleCeilingMode, this);
    data->toggleShadedLightModeCb = []{};
    data->yankTileCb = std::bind(&MapTool::yankTile, this);
    data->pasteTileCb = std::bind(&MapTool::pasteTile, this);
    data->numberDownCb = std::bind(&MapTool::insertBoundPickerItem, this,
                                   std::placeholders::_1);
    data->drawTileInfoCb = std::bind(&MapTool::drawTileInfo, this);
    priv.planeEditMode = MapTool_PlaneEditMode::Normal;
    priv.mouse->setHalfVidWidthMode(false);
}

void MapTool::insertBoundPickerItem(int numberDown)
{
    Picker_ObjType::e type;
    int tile;
    if (numberDown < 1 || numberDown > 9 ||
        !TILEINMAP(lwlib_X(priv.tilePos), lwlib_Y(priv.tilePos)) ||
        !priv.picker->getBoundItem(numberDown - 1, type, tile))
    {
        return;
    }

    pickerReturned(type, tile);
    if (type != Picker_ObjType::Tileset &&
        MapTool_ApplyMapEdit(priv.maps[priv.mapIndex], [this, type, tile] { insertPicked(type, tile); }))
        logPickerInsert(type, tile);
}

void MapTool::toggleCeilingMode()
{
    priv.ceilingMode = (priv.ceilingMode + 1) % 3;
    if (priv.ceilingMode == 2)
    {
        disp.ceil = true;
        disp.floor = false;
    }
    else if (priv.ceilingMode == 1)
    {
        disp.ceil = false;
        disp.floor = true;
    }
    else
    {
        disp.ceil = disp.floor = false;
    }
}

void MapTool::toggleLightTileComponent()
{
    priv.lightTileComponent =
        lwlib::IncrementConstant(priv.lightTileComponent, MapTool_LightTileComponent::Last);
}

void MapTool::enterShadedLightMode()
{
    // when entering shaded mode use the standard drawTiles function
    auto data = priv.nonPodData;
    data->drawTilesCb = std::bind(&MapTool::drawTiles, this);
    data->otherDrawTilesCb = std::bind(&MapTool::drawTilesLightMode, this);
    data->toggleShadedLightModeCb = std::bind(&MapTool::leaveShadedLightMode, this);
    priv.isShadedLightMode = true;
}

void MapTool::leaveShadedLightMode()
{
    auto data = priv.nonPodData;
    data->drawTilesCb = std::bind(&MapTool::drawTilesLightMode, this);
    data->otherDrawTilesCb = std::bind(&MapTool::drawTiles, this);
    data->toggleShadedLightModeCb = std::bind(&MapTool::enterShadedLightMode, this);
    priv.isShadedLightMode = false;
}

void MapTool::setTileLightLevel(int numberDown)
{
    MapTool_Map_t *map;

    map = &priv.maps[priv.mapIndex];

    uint8_t value = 0;
    // 1-9 gives 15-0
    if (numberDown >= 0 && numberDown <= 9)
    {
        if (numberDown == 0)
            numberDown = 10;
        value = (9-(numberDown-1)) * 15 / 9;
    }
    MapTool_LightLevel_t level = CURLIGHTSPOT();
    if(priv.lightTileComponent == MapTool_LightTileComponent::Ambient) {
        // 3 bits to the control mask
        const auto controlMaskValue = std::min(std::max(priv.lightTileControlMask, 0), 7);
        const auto controlMask = static_cast<uint8_t>((1 << 4) * controlMaskValue);
        level.at(priv.lightTileComponent) = std::make_pair(value, controlMask);
    }
    else if (priv.lightTileComponent == MapTool_LightTileComponent::Lit) {
        const uint8_t shapeid = 1;
        level.at(priv.lightTileComponent) = std::make_pair(value, shapeid);
    }
    if (CURLIGHTSPOT() != level)
    {
        CURLIGHTSPOT() = level;
        SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION,
                    "MapTool: Set %s light level=%d map=%d x=%d y=%d",
                    MapTool_LightTileComponent_Str[priv.lightTileComponent], value,
                    priv.mapIndex + 1, priv.tilePos.v[0], priv.tilePos.v[1]);
    }
}

lwlib::Point4b MapTool::getLightTileDrawColor(MapTool_LightLevel_t tile, MapTool_LightTileComponent::e component)
{
    constexpr auto MINDRAWSHADE = 32;
    lwlib::Point4b drawcolor = vec4b(MINDRAWSHADE, MINDRAWSHADE, MINDRAWSHADE, 255);
    const uint8_t tileshade = tile.at(component).first;
    const int lowval = tileshade & 15; // 4 bits for shade
    if (lowval != 0 && lowval < 16)
    {
        const int lowval2 = lowval * 255 / 15;
        const int lowval3 = ((255 - lowval2) * MINDRAWSHADE + lowval2 * 255) / 255;
        drawcolor = vec4b(lowval3, lowval3, lowval3, 255);
    }
    return drawcolor;
}

lwlib::Point2i MapTool::getActiveViewDims()
{
    auto glDims = priv.gl->getDims();
    glDims.v[0] -= (int)Imgui::reservedToolPanelWidth();
    if (activeView3DWindow.activeDisplay)
        glDims.v[0] -= activeView3DWindow.renderSurf->w;
    else if (priv.planeEditMode == MapTool_PlaneEditMode::Light)
    {
        glDims.v[0] /= 2;
    }
    return glDims;
}

bool MapTool::tilesetMapDimensions(int mapIndex, Point2i &dims) const
{
    if (mapIndex < 0 || mapIndex >= MapTool_Const::NumMaps)
    {
        return false;
    }
    const auto &source = priv.nonPodData->singleMapSources[mapIndex];
    if (source.loaded)
    {
        const std::string name = source.path.filename().string();
        return ParseTilesetDimensions(name, IsTilesetMapName(name), dims);
    }
    if (mapIndex < vec_size(priv.rawMapEntrySeq))
    {
        const auto &entry = vec_at(priv.rawMapEntrySeq, mapIndex);
        if (entry.isTileset)
        {
            dims = entry.tilesetDims;
            return true;
        }
    }
    return false;
}

void MapTool::prepareTilesets()
{
    Point2i dims = priv.tilesetBounds.p[1];
    if (tilesetMapDimensions(priv.mapIndex, dims) || priv.tilesetMode)
    {
        prepareTilesetsForMap(&priv.maps[priv.mapIndex], dims);
    }
}

void MapTool::prepareTilesetsFromEntries()
{
    for (int i = 0; i < MapTool_Const::NumMaps; ++i)
    {
        const auto &source = priv.nonPodData->singleMapSources[i];
        if (!source.loaded && (i >= vec_size(priv.rawMapEntrySeq) ||
                               !vec_at(priv.rawMapEntrySeq, i).loadable))
        {
            continue;
        }

        Point2i dims;
        if (tilesetMapDimensions(i, dims))
        {
            prepareTilesetsForMap(&priv.maps[i], dims);
        }
    }
}

void MapTool::prepareTilesetsForMap(MapTool_Map_t *map, Point2i dims)
{

    const int tileset_w = dims.v[0];
    const int tileset_h = dims.v[1];

    auto has_area_neighbour = [=](const auto& tileset, int tx, int ty) {
        constexpr std::array<Point2i, 8> NEIGHPOS{{-1, 0, 1, 0, 0, -1, 0, 1, 1, 1, -1, -1, 1, -1, -1, 1}};
        for (auto neighpos : NEIGHPOS)
        {
            const auto pos = vec_add(vec2i(tx, ty), neighpos);
            if (pos.v[0] < 0 || pos.v[0] >= tileset_w || pos.v[1] < 0 ||
                pos.v[1] >= tileset_h)
            {
                continue;
            }
            const auto tile = tileset[pos.v[1] * MapTool_Const::TilesetStride + pos.v[0]];
            if (tile >= AREATILE && tile < AREATILE + NUMAREAS)
                return true;
        }
        return false;
    };

    auto filter = [=](const auto &tileset_in, auto &tileset_out) {
        std::size_t total_filtered = 0;
        for(int ty = 0; ty < tileset_h; ++ty)
        {
            for(int tx = 0; tx < tileset_w; ++tx)
            {
                const auto tile_offset = ty * MapTool_Const::TilesetStride + tx;
                const auto tile = tileset_in[tile_offset];
                auto& out_tile = tileset_out[tile_offset];
                out_tile = tile;
                if((tile >= AREATILE && tile < AREATILE + NUMAREAS) || has_area_neighbour(tileset_in, tx, ty))
                    continue;
                out_tile = 0;
                ++total_filtered;
            }
        }
        if (total_filtered == tileset_w * tileset_h)
        {
            tileset_out = tileset_in;
        }
    };

    auto prepare = [=](auto tileset_corner) {
        MapTool_LayeredTileset tileset = {};
        for (int i = 0; i < MapTool_TilesetLayer::Max; ++i)
        {
            MapTool_Word_t *plane = nullptr;
            if (i < MapTool_Const::MapPlanes)
            {
                plane = map->planes[i];
            }
            else
            {
                plane = map->floorplane;
            }
            const int tileset_off =
                tileset_corner.v[1] * MapTool_Const::MapSize + tileset_corner.v[0];
            const auto start = plane + tileset_off;
            std::copy(start, start + (tileset_h - 1) * MapTool_Const::MapSize + tileset_w,
                      tileset[i].data());
        }
        auto& key_tiles = tileset[MapTool_TilesetLayer::Walls];
        auto out = key_tiles;
        filter(key_tiles, out);
        key_tiles = out;
        return tileset;
    };

    auto identical_tilesets = [=](const auto &a, const auto &b) {
        for (int layer = 0; layer < MapTool_TilesetLayer::Max; ++layer)
        {
            for (int ty = 0; ty < tileset_h; ++ty)
            {
                for (int tx = 0; tx < tileset_w; ++tx)
                {
                    const auto tile_offset = ty * MapTool_Const::TilesetStride + tx;
                    if (a[layer][tile_offset] != b[layer][tile_offset])
                        return false;
                }
            }
        }
        return true;
    };

    auto& id = priv.lastTilesetId;
    const auto rangeId = id;
    MapTool_LayeredTileset previous_tileset = {};
    bool has_previous_tileset = false;
    for (int y = 0; y < MapTool_Const::MapSize / tileset_h; ++y)
    {
        if (y * tileset_h + tileset_h > MapTool_Const::MapSize)
            break;
        for (int x = 0; x < MapTool_Const::MapSize / tileset_w; ++x)
        {
            if (x * tileset_w + tileset_w > MapTool_Const::MapSize)
                break;
            const Point2i tileset_corner{{x * tileset_w, y * tileset_h}};
            const auto tileset = prepare(tileset_corner);
            const bool duplicate = has_previous_tileset &&
                                   identical_tilesets(tileset, previous_tileset);
            previous_tileset = tileset;
            has_previous_tileset = true;
            if (duplicate)
                continue;

            priv.nonPodData->tilesets[id] = tileset;

            TilesetPreview &previews = *(priv.tilesetPreviewPtr);
            auto& img = previews[id];
            if (img != nullptr)
            {
                if (img->texId() != 0)
                {
                    priv.gl->deleteTex(img->texId());
                }
                delete img;
            }
            const auto doorThemeTile = map->planes[0][MapTool_Const::MapArea - 1];
            img = tilesetImage(tileset, dims, doorThemeTile);
            ++id;
        }
    }

    priv.nonPodData->tilesetDimsByIdRange[std::make_pair(rangeId, id)] = dims;

    enqueueMessage("Added %d tilesets", static_cast<int>(id - rangeId));
}

void MapTool::clearTilesets()
{
    priv.nonPodData->tilesets.clear();
    for (auto preview : *(priv.tilesetPreviewPtr))
    {
        auto img = preview.second;
        if (img->texId() != 0)
        {
            priv.gl->deleteTex(img->texId());
        }
        delete img;
    }
    priv.tilesetPreviewPtr->clear();
    priv.nonPodData->tilesetDimsByIdRange.clear();
    priv.lastTilesetId = 0;

    enqueueMessage("Cleared tilesets");
}

void MapTool::matchTilesetDims(Picker_ObjType::e pickerObjType, int pickerTile)
{
    if (pickerObjType == Picker_ObjType::Tileset)
    {
        const auto &dims = priv.nonPodData->tilesetDimsByIdRange;
        auto it = std::find_if(std::begin(dims), std::end(dims), [pickerTile](auto value) {
            const auto id = static_cast<std::size_t>(pickerTile);
            const auto range = value.first;
            return id >= range.first && id < range.second;
        });
        if (it != std::end(dims) && !vec_equal(it->second, priv.tilesetDims, {}))
        {
            priv.tilesetDims = it->second;
            enqueueMessage("Changed tileset dims to (%d,%d)", priv.tilesetDims.v[0],
                           priv.tilesetDims.v[1]);
        }
    }
}

void MapTool::updateFrameTileset()
{
    if (!vec_equal(priv.tilesetAdjust, priv.tilesetBounds.p[0], {}))
    {
        auto& tileset_bounds = priv.tilesetBounds;
        auto& corner = tileset_bounds.p[0];
        const int tileset_w = tileset_bounds.p[1].v[0];
        const int tileset_h = tileset_bounds.p[1].v[1];

        corner.v[0] = priv.tilesetAdjust.v[0] % tileset_w;
        corner.v[1] = priv.tilesetAdjust.v[1] % tileset_h;
    }

    if (!vec_equal(priv.tilesetDims, priv.tilesetBounds.p[1], {}))
    {
        priv.tilesetBounds = {};
        priv.tilesetBounds.p[1] = priv.tilesetDims;
    }
}

Img_t MapTool::tilesetImage(const MapTool_LayeredTileset &tileset, Point2i dims,
                            int doorThemeTile)
{
    auto sampleTileImg = priv.tileViewer->getTileImg(0);
    const int tileset_w = dims.v[0];
    const int tileset_h = dims.v[1];
    const auto bpp = sampleTileImg->getBpp();
    const auto sample_w = sampleTileImg->getWidth();
    const auto sample_h = sampleTileImg->getHeight();
    const auto bitmap_w = sample_w * tileset_w;
    const auto bitmap_h = sample_h * tileset_h;
    const auto bitmap_pitch = bitmap_w * bpp;
    std::vector<uint8_t> bitmap(bitmap_pitch * bitmap_h, 0);

    auto blendPixel = [](uint8_t *dest, const uint8_t *src) {
        const auto alpha = src[3];
        if (alpha == 0)
            return;
        if (alpha == 255)
        {
            memcpy(dest, src, 4);
            return;
        }

        const auto dest_alpha = dest[3];
        const auto out_alpha = alpha + (dest_alpha * (255 - alpha) + 127) / 255;
        for (int channel = 0; channel < 3; ++channel)
        {
            const auto source_value = src[channel];
            const auto dest_value = dest[channel];
            dest[channel] = static_cast<uint8_t>(
                (source_value * alpha +
                 (dest_value * dest_alpha * (255 - alpha) + 127) / 255 +
                 out_alpha / 2) /
                out_alpha);
        }
        dest[3] = static_cast<uint8_t>(out_alpha);
    };

    auto drawTile = [&](Img_t img, int tx, int ty, bool transparent,
                        uint8_t intensity = 255) {
        if (!img || sample_w != img->getWidth() || sample_h != img->getHeight() ||
            bpp != img->getBpp())
        {
            return;
        }

        for (int y = 0; y < sample_h; ++y)
        {
            const auto src = img->getData() + img->getPitch() * y;
            auto dest = bitmap.data() + (tx * sample_w * bpp) +
                        ((ty * sample_h + y) * bitmap_pitch);
            if (bpp == 4)
            {
                for (int x = 0; x < sample_w; ++x)
                {
                    const auto source = src + x * bpp;
                    if (intensity == 255)
                    {
                        blendPixel(dest + x * bpp, source);
                    }
                    else
                    {
                        uint8_t shaded[4] = {
                            static_cast<uint8_t>(source[0] * intensity / 255),
                            static_cast<uint8_t>(source[1] * intensity / 255),
                            static_cast<uint8_t>(source[2] * intensity / 255), source[3]};
                        blendPixel(dest + x * bpp, shaded);
                    }
                }
            }
            else if (bpp == 3 && intensity != 255)
            {
                for (int x = 0; x < sample_w; ++x)
                {
                    for (int channel = 0; channel < 3; ++channel)
                    {
                        dest[x * bpp + channel] =
                            static_cast<uint8_t>(src[x * bpp + channel] * intensity / 255);
                    }
                }
            }
            else if (bpp == 1 && transparent)
            {
                for (int x = 0; x < sample_w; ++x)
                {
                    if (src[x] != 255)
                        dest[x] = src[x];
                }
            }
            else
            {
                memcpy(dest, src, sample_w * bpp);
            }
        }
    };

    // Floors sit behind walls and actors. Solid wall tiles do not have a floor
    // texture in the preview, matching the map view's wall test.
    const auto &walls = tileset[MapTool_TilesetLayer::Walls];
    const auto &floors = tileset[MapTool_TilesetLayer::Floors];
    for (int ty = 0; ty < tileset_h; ++ty)
    {
        for (int tx = 0; tx < tileset_w; ++tx)
        {
            const auto offset = ty * MapTool_Const::TilesetStride + tx;
            const auto wall = walls[offset];
            if (wall > 0 && wall < AMBUSHTILE)
                continue;

            const auto floor = floors[offset] & 0xff;
            if (floor == 0)
                continue;

            auto img = ED_ExtTextureImg(ed, floor, std::nullopt, true);
            if (!img)
                img = priv.tileViewer->getTileImg(floor);
            drawTile(img, tx, ty, false, 128);
        }
    }

    for (int ty = 0; ty < tileset_h; ++ty)
    {
        for (int tx = 0; tx < tileset_w; ++tx)
        {
            const auto tile = walls[ty * MapTool_Const::TilesetStride + tx];
            if (tile == 0)
                continue;

            Img_t img = nullptr;
            bool transparent = false;
            if (tile >= DOORTILE_FIRST && tile <= DOORTILE_LAST)
            {
                img = priv.tileViewer->getDoorImg(tile, doorThemeTile, transparent);
            }
            else if (tile >= AREATILE && tile < AREATILE + NUMAREAS)
            {
                continue;
            }
            else
            {
                auto walltile = static_cast<byte>(tile);
#ifndef USE_NOELEVATORS
                walltile &= ~0x40;
#endif
                auto horiztile = horizwall[walltile];
#ifndef USE_NOELEVATORS
                horiztile = (horiztile == 42 ? 41 : horiztile);
#endif
                img = ED_ExtTextureImg(ed, tile, std::nullopt);
                if (!img)
                    img = priv.tileViewer->getTileImg(horiztile);
            }
            drawTile(img, tx, ty, transparent);
        }
    }

    const auto &actors = tileset[MapTool_TilesetLayer::Actors];
    auto drawActor = [&](Img_t img, int tx, int ty) {
        drawTile(img, tx, ty, true);
    };
    for (int ty = 0; ty < tileset_h; ++ty)
    {
        for (int tx = 0; tx < tileset_w; ++tx)
        {
            const auto actor = actors[ty * MapTool_Const::TilesetStride + tx];
            if (const auto type = ED_ActorStatInfo(ed, actor); type != -1)
            {
                const auto &statInfo = ED_STATINFO[type];
                auto img = ED_ExtSprImg(ed, statInfo.picnum.v, statInfo.nbMrkId);
                if (!img && ED_SPR(statInfo.picnum) != -1)
                    img = priv.tileViewer->getTileImg(ED_SPR(statInfo.picnum) + PMSpriteStart);
                drawActor(img, tx, ty);
            }

            if (const auto spawn = ED_ActorSpawn(ed, actor))
            {
                auto img = ED_ExtSprImg(ed, spawn->startState.v, spawn->nbMrkId);
                const auto sprite = ED_SPR(spawn->startState);
                if (!img)
                    img = priv.tileViewer->getTileImg((sprite == -1 ? 0 : sprite) + PMSpriteStart);
                drawActor(img, tx, ty);
            }
        }
    }

    auto bitmap_data_dup = new uint8_t[bitmap.size()];
    memcpy(bitmap_data_dup, bitmap.data(), bitmap.size());

    auto img = std::make_unique<Img>();
    img->fromSource(bitmap_data_dup, bitmap_w, bitmap_h, bpp, bitmap_w * bpp, true,
                    nullptr /*assuming true color!*/);
    return img.release();
}

void MapTool::enterTilesetMode()
{
    auto data = priv.nonPodData;
    data->tilesetModeCb = std::bind(&MapTool::leaveTilesetMode, this);
    data->updateFrameTilesetCb = std::bind(&MapTool::updateFrameTileset, this);
    data->yankTileCb = std::bind(&MapTool::yankTileset, this);
    data->pasteTileCb = std::bind(&MapTool::pasteTileset, this);
    data->cutTileCb = [] {};
    data->flipXTileBoxCb = std::bind(&MapTool::flipXTileset, this);
    data->flipYTileBoxCb = std::bind(&MapTool::flipYTileset, this);
    data->flipXyTileBoxCb = std::bind(&MapTool::flipXyTileset, this);
    priv.tilesetMode = true;
    priv.tilesetBounds = Box2i{priv.tilesetAdjust, priv.tilesetDims};
    priv.tilePos = tilesetPos();
}

void MapTool::leaveTilesetMode()
{
    auto data = priv.nonPodData;
    data->tilesetModeCb = std::bind(&MapTool::enterTilesetMode, this);
    data->updateFrameTilesetCb = []{};
    data->yankTileCb = std::bind(&MapTool::yankTile, this);
    data->pasteTileCb = std::bind(&MapTool::pasteTile, this);
    data->cutTileCb = std::bind(&MapTool::cutTile, this);
    data->flipXTileBoxCb = std::bind(&MapTool::flipXTileBox, this);
    data->flipYTileBoxCb = std::bind(&MapTool::flipYTileBox, this);
    data->flipXyTileBoxCb = std::bind(&MapTool::flipXyTileBox, this);
    priv.tilesetMode = false;
    priv.tilePos = tilesetCorner();
    priv.tilesetBounds = Box2i{vec2i_zero(), vec2i(1, 1)};
}

bool MapTool::yankTileset()
{
    MapTool_Map_t *map;
    lwlib_MapTool_Yank_t *yank;

    map = &priv.maps[priv.mapIndex];
    yank = &priv.yank;

    const auto tileset_corner = tilesetCorner();
    const auto tileset_bounds = priv.tilesetBounds;
    const int tileset_w = tileset_bounds.p[1].v[0];
    const int tileset_h = tileset_bounds.p[1].v[1];
    if (tileset_corner.v[0] + tileset_w > MapTool_Const::MapSize ||
        tileset_corner.v[1] + tileset_h > MapTool_Const::MapSize)
        return false;
    for (int i = 0; i < MapTool_TilesetLayer::Max; ++i)
    {
        MapTool_Word_t *plane = nullptr;
        if (i < MapTool_Const::MapPlanes)
        {
            plane = map->planes[i];
        }
        else
        {
            plane = map->floorplane;
        }
        const int tileset_off =
            tileset_corner.v[1] * MapTool_Const::MapSize + tileset_corner.v[0];
        const auto start = plane + tileset_off;
        std::copy(start, start + (tileset_h - 1) * MapTool_Const::MapSize + tileset_w,
                  yank->tileset[i].data());
    }

    yank->tilesetTargetLayers.fill(true);
    return true;
}

void MapTool::flipXTileset()
{
    const int tileset_w = priv.tilesetBounds.p[1].v[0];
    const int tileset_h = priv.tilesetBounds.p[1].v[1];

    for (auto &layer : priv.yank.tileset)
    {
        for (int y = 0; y < tileset_h; ++y)
        {
            for (int x = 0; x < tileset_w / 2; ++x)
            {
                std::swap(layer[y * MapTool_Const::TilesetStride + x],
                          layer[y * MapTool_Const::TilesetStride + tileset_w - 1 - x]);
            }
        }
    }
    logClipboardOperation("Flipped clipboard horizontally", false);
}

void MapTool::flipYTileset()
{
    const int tileset_w = priv.tilesetBounds.p[1].v[0];
    const int tileset_h = priv.tilesetBounds.p[1].v[1];

    for (auto &layer : priv.yank.tileset)
    {
        for (int y = 0; y < tileset_h / 2; ++y)
        {
            for (int x = 0; x < tileset_w; ++x)
            {
                std::swap(layer[y * MapTool_Const::TilesetStride + x],
                          layer[(tileset_h - 1 - y) * MapTool_Const::TilesetStride + x]);
            }
        }
    }
    logClipboardOperation("Flipped clipboard vertically", false);
}

void MapTool::flipXyTileset()
{
    const int tileset_w = priv.tilesetBounds.p[1].v[0];
    const int tileset_h = priv.tilesetBounds.p[1].v[1];
    if (tileset_w != tileset_h)
    {
        enqueueMessage("Unsupported operation: cannot transpose a non-square tileset");
        return;
    }

    for (auto &layer : priv.yank.tileset)
    {
        for (int y = 0; y < tileset_h; ++y)
        {
            for (int x = y + 1; x < tileset_w; ++x)
            {
                std::swap(layer[y * MapTool_Const::TilesetStride + x],
                          layer[x * MapTool_Const::TilesetStride + y]);
            }
        }
    }
    logClipboardOperation("Transposed clipboard", false);
}

bool MapTool::pasteTileset()
{
    MapTool_Map_t *map;
    lwlib_MapTool_Yank_t *yank;

    const auto tileset_corner = tilesetCorner();
    const auto tileset_bounds = priv.tilesetBounds;
    const int tileset_w = tileset_bounds.p[1].v[0];
    const int tileset_h = tileset_bounds.p[1].v[1];

    map = &priv.maps[priv.mapIndex];
    yank = &priv.yank;

    for(int i = 0; i < MapTool_TilesetLayer::Max; ++i)
    {
        auto layer = static_cast<MapTool_TilesetLayer::e>(i);

        // only write into layer if in target array
        if(!yank->tilesetTargetLayers[layer])
            continue;

        MapTool_Word_t *plane = nullptr;
        if(layer == MapTool_TilesetLayer::Floors)
            plane = map->floorplane;
        else
            plane = map->planes[layer];

        for (int y = 0; y < tileset_h; ++y)
        {
            const auto start = yank->tileset[layer].data() + y * MapTool_Const::TilesetStride;

            const int tileset_off =
                (tileset_corner.v[1] + y) * MapTool_Const::MapSize + tileset_corner.v[0];
            const auto key_start = yank->tileset[0].data() + y * MapTool_Const::TilesetStride;
            for (int x = 0; x < tileset_w; ++x)
            {
                if (key_start[x] != 0)
                {
                    plane[tileset_off + x] = start[x];
                }
            }
        }
    }

    return false;
}
