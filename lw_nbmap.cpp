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
using namespace lwlib;
namespace nbenums = lwlib::NbInfoEnums;

CNbMap::CNbMap()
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
