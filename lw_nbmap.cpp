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

#include "lw_nbmap.h"
#include <cstring>
#include <fstream>
#include <iostream>
using namespace lwlib;
namespace nbenums = lwlib::NbInfoEnums;

CNbMap::CNbMap(lwlib::Point2i originTilePos)
    : m_originTilePos(originTilePos)
{
    auto map = &m_map;
    memset(map, 0, sizeof(m_map));

    map->markerCount = 1;
    map->marker[0] = {6.5f, 6.5f, 0};

    int x, y;
    for (x = 0; x < MAP_WIDTH; x++)
        for (y = 0; y < MAP_HEIGHT; y++)
            map->tile[y * MAP_WIDTH + x] = nbenums::til_FloorTile1C;
    for (int i = 0; i < 256; i++)
    {
        x = i;
        y = 0;
        map->tile[y * MAP_WIDTH + x] = nbenums::til_WallTile1;

        x = i;
        y = MAP_HEIGHT - 1;
        map->tile[y * MAP_WIDTH + x] = nbenums::til_WallTile1;

        x = 0;
        y = i;
        map->tile[y * MAP_WIDTH + x] = nbenums::til_WallTile1;

        x = MAP_WIDTH - 1;
        y = i;
        map->tile[y * MAP_WIDTH + x] = nbenums::til_WallTile1;
    }

    map->exitName1[0] = '\0';
    map->exitName2[0] = '\0';
}

void CNbMap::StoreTileInfo(TTileInfo til, int x, int y)
{
    x += m_originTilePos.v[0];
    y += m_originTilePos.v[1];

    auto map = &m_map;
    map->tile[y*MAP_WIDTH + x] = til;
}

CNbMap::Marker& CNbMap::StoreMarker(int entry, float x, float y, NbInfoEnums::MarkerInfoId infoId)
{
    // FIXME: why is this swap required to get player spawned on the correct location?
    //std::swap(x,y);

    x += m_originTilePos.v[0];
    y += m_originTilePos.v[1];

    auto map = &m_map;
	auto &marker = map->marker[entry];
    marker = {x, y, static_cast<char>(infoId)};
	return marker;
}

CNbMap::Marker &CNbMap::AddMarker(float x, float y, NbInfoEnums::MarkerInfoId infoId)
{
    x += m_originTilePos.v[0];
    y += m_originTilePos.v[1];

    auto map = &m_map;
    if (map->markerCount >= MAX_MARKER)
    {
		static CNbMap::Marker nullMarker;
        std::cerr << "Not enough markers allocated to format" << std::endl;
        return nullMarker;
    }
	auto &marker = map->marker[map->markerCount++];
    marker = {x, y, static_cast<char>(infoId)};
	return marker;
}

constexpr auto MAP_WIDTH = CNbMap::MAP_WIDTH;
constexpr auto MAP_HEIGHT = CNbMap::MAP_HEIGHT;
using Map = CNbMap::Map;
using Marker = CNbMap::Marker;

constexpr char kMapFileMagicNumber[] = {'N', 'B', 'M', 'A', 'P', '2', '4'};
constexpr size_t kMapFileMagicNumberSize = sizeof(kMapFileMagicNumber);
constexpr char kMapFileVersion = 1;
constexpr size_t kMapFileVersionSize = sizeof(kMapFileVersion);

constexpr size_t kChunkTypeSize = 4 * sizeof(char);
constexpr size_t kChunkSizeSize = sizeof(int64_t);

constexpr char kTileChunkType[] = {'T', 'I', 'L', 'E'};
constexpr size_t kTileChunkWidthSize = sizeof(int32_t);
constexpr size_t kTileChunkHeightSize = sizeof(int32_t);

constexpr char kMarkerChunkType[] = {'M', 'A', 'R', 'K'};
constexpr size_t kMarkerCountSize = sizeof(int32_t);
constexpr size_t kMarkerXSize = sizeof(float);
constexpr size_t kMarkerYSize = sizeof(float);
constexpr size_t kMarkerInfoIdSize = sizeof(char);
constexpr size_t kMarkerSpawnFlagsSize = sizeof(uint32_t);
constexpr size_t kMarkerSpawnDirSize = sizeof(char);
constexpr size_t kMarkerSize = kMarkerXSize + kMarkerYSize + kMarkerInfoIdSize +
                               kMarkerSpawnFlagsSize + kMarkerSpawnDirSize;

constexpr char kExitChunkType[] = {'E', 'X', 'I', 'T'};
constexpr size_t kExitName1Size = 128 * sizeof(char);
constexpr size_t kExitName2Size = 128 * sizeof(char);

constexpr char kMoptChunkType[] = {'M', 'O', 'P', 'T'};
constexpr size_t kGlobalFogColorSize = sizeof(uint32_t);
constexpr size_t kGlobalFogStrengthSize = sizeof(float);
constexpr size_t kSkyboxTexIdSize = sizeof(NbInfoEnums::TextureInfoId);

/*
HEADER:
    0..6: Magic
    7:    Version

CHUNK:
    0..3: Size
    4..7: Type
    8...: <chunk data>

CHUNK->TILE:
    8..11 : Width
    12..15: Height
    16... : <tile data>

CHUNK->MARK:
    N..N+3 : Count
    N+4... : <marker data>

MARK:
    float x
    float y
    char infoId
    uint32_t spawnFlags
    char spawnDir

CHUNK->EXIT:
    N..N+127:     Exit Name 1
    N+128..N+255: Exit Name 2

CHUNK->MOPT:
    N..N+3   : Global fog color
    N+4..N+7 : Global fog strength
    N+8..N+11: Skybox tex id
*/

bool WriteMapFileNb(const Map& map, const std::string& outPath) {
  std::ofstream fs(outPath,
                   std::ostream::binary);  // | std::ios::out | std::ios::app |
                                           // std::ios::trunc);
  if (!fs.is_open()) {
    std::cout << "Failed to open file for writing: '" << outPath
              << "'." << std::endl;
    return false;
  }

  // Write header
  fs.write(kMapFileMagicNumber, kMapFileMagicNumberSize);
  fs.write(&kMapFileVersion, kMapFileVersionSize);

  // Write the TILE chunk
  int32_t width = MAP_WIDTH;
  int32_t height = MAP_HEIGHT;
  size_t tileDataSize = sizeof(char) * width * height;
  int64_t tileChunkSize =
      /*Size     */ kChunkSizeSize +
      /*Type     */ kChunkTypeSize +
      /*Width    */ kTileChunkWidthSize +
      /*Height   */ kTileChunkHeightSize +
      /*Tile data*/ tileDataSize;
  fs.write(reinterpret_cast<char*>(&tileChunkSize), kChunkSizeSize);
  fs.write(kTileChunkType, kChunkTypeSize);
  fs.write(reinterpret_cast<char*>(&width), kTileChunkWidthSize);
  fs.write(reinterpret_cast<char*>(&height), kTileChunkHeightSize);
  fs.write(map.tile, tileDataSize);

  // Write the MARK chunk
  size_t markerCount = map.markerCount;
  size_t markerDataSize = kMarkerSize * markerCount;
  int64_t markerChunkSize =
      /*Size        */ kChunkSizeSize +
      /*Type        */ kChunkTypeSize +
      /*Marker count*/ kMarkerCountSize +
      /*Marker data */ markerDataSize;
  fs.write(reinterpret_cast<char*>(&markerChunkSize), kChunkSizeSize);
  fs.write(kMarkerChunkType, kChunkTypeSize);
  fs.write(reinterpret_cast<char*>(&markerCount), kMarkerCountSize);
  for (int i = 0; i < markerCount; i++) {
    auto marker = map.marker[i];
    fs.write(reinterpret_cast<char*>(&marker.x), kMarkerXSize);
    fs.write(reinterpret_cast<char*>(&marker.y), kMarkerYSize);
    fs.write(reinterpret_cast<char*>(&marker.infoId), kMarkerInfoIdSize);
    fs.write(reinterpret_cast<char*>(&marker.spawnFlags), kMarkerSpawnFlagsSize);
    fs.write(reinterpret_cast<char*>(&marker.spawnDir), kMarkerSpawnDirSize);
  }

  // Write the EXIT chunk
  int64_t exitChunkSize =
      /*Size        */ kChunkSizeSize +
      /*Type        */ kChunkTypeSize +
      /*Exit name 1 */ kExitName1Size +
      /*Exit name 2 */ kExitName2Size;
  fs.write(reinterpret_cast<char*>(&exitChunkSize), kChunkSizeSize);
  fs.write(kExitChunkType, kChunkTypeSize);
  fs.write(map.exitName1, 128);
  fs.write(map.exitName2, 128);

  // Write the MOPT chunk
  int64_t moptChunkSize =
      /*Size     */ kChunkSizeSize +
      /*Type     */ kChunkTypeSize +
      /*Color    */ kGlobalFogColorSize +
      /*Strength */ kGlobalFogStrengthSize +
      /*Skybox   */ kSkyboxTexIdSize;
  fs.write(reinterpret_cast<const char*>(&moptChunkSize), kChunkSizeSize);
  fs.write(kMoptChunkType, kChunkTypeSize);
  fs.write(reinterpret_cast<const char*>(&map.options.globalFog.color),
           kGlobalFogColorSize);
  fs.write(reinterpret_cast<const char*>(&map.options.globalFog.strength),
           kGlobalFogStrengthSize);
  fs.write(reinterpret_cast<const char*>(&map.options.skyboxTexId),
           kSkyboxTexIdSize);

  fs.close();

  return true;
}

Map* ReadMapFileNb(const std::string& path) {
  std::ifstream fs(path, std::ios::binary | std::ios::in);
  if (!fs.is_open()) {
    std::cout << "Failed to open file for reading: " << path << "\n";
    return nullptr;
  }

  // Read header
  char fileMagicNumber[kMapFileMagicNumberSize];
  fs.read(fileMagicNumber, kMapFileMagicNumberSize);
  for (int i = 0; i < kMapFileMagicNumberSize; i++) {
    if (fileMagicNumber[i] != kMapFileMagicNumber[i]) {
      std::cout << "File is not a map: " << path << "\n";
      return nullptr;
    }
  }
  char mapFileVersion;
  fs.read(&mapFileVersion, kMapFileVersionSize);

  // Read the TILE chunk
  int64_t tileChunkSize;
  fs.read(reinterpret_cast<char*>(&tileChunkSize), kChunkSizeSize);
  char chunkType[kChunkTypeSize];
  fs.read(chunkType, kChunkTypeSize);
  int32_t width, height;
  fs.read(reinterpret_cast<char*>(&width), kTileChunkWidthSize);
  fs.read(reinterpret_cast<char*>(&height), kTileChunkHeightSize);
  // TODO: could assert that total size is as expected?
  Map* map = new Map();
  fs.read(map->tile, sizeof(char) * width * height);

  // Read MARK chunk
  int64_t markerChunkSize;
  fs.read(reinterpret_cast<char*>(&markerChunkSize), kChunkSizeSize);
  fs.read(chunkType, kChunkTypeSize);
  int32_t markerCount;
  fs.read(reinterpret_cast<char*>(&markerCount), kMarkerCountSize);
  map->markerCount = markerCount;
  for (int i = 0; i < markerCount; i++) {
    Marker& marker = map->marker[i];
    fs.read(reinterpret_cast<char*>(&marker.x), kMarkerXSize);
    fs.read(reinterpret_cast<char*>(&marker.y), kMarkerYSize);
    fs.read(reinterpret_cast<char*>(&marker.infoId), kMarkerInfoIdSize);
    fs.read(reinterpret_cast<char*>(&marker.spawnFlags), kMarkerSpawnFlagsSize);
    fs.read(reinterpret_cast<char*>(&marker.spawnDir), kMarkerSpawnDirSize);
  }

  // Read EXIT chunk
  int64_t exitChunkSize;
  fs.read(reinterpret_cast<char*>(&exitChunkSize), kChunkSizeSize);
  fs.read(chunkType, kChunkTypeSize);
  fs.read(map->exitName1, sizeof(char) * 128);
  fs.read(map->exitName2, sizeof(char) * 128);

  // Read MOPT chunk
  int64_t moptChunkSize;
  fs.read(reinterpret_cast<char*>(&moptChunkSize), kChunkSizeSize);
  fs.read(chunkType, kChunkTypeSize);
  fs.read(reinterpret_cast<char*>(&map->options.globalFog.color), kGlobalFogColorSize);
  fs.read(reinterpret_cast<char*>(&map->options.globalFog.strength), kGlobalFogStrengthSize);
  fs.read(reinterpret_cast<char*>(&map->options.skyboxTexId), kSkyboxTexIdSize);

  fs.close();

  return map;
}

bool CNbMap::WriteMapFile(const std::string &outPath) const
{
    auto &map = m_map;
    return WriteMapFileNb(map, outPath);
}

bool CNbMap::ReadMapFile(const std::string &path)
{
    auto p_map = ReadMapFileNb(path);
    if (p_map) {
		auto &map = m_map;
		map = *p_map;
		delete p_map;
		return true;
	}
	return false;
}
