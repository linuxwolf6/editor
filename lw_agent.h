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

#ifndef LWLIB_AGENT_H
#define LWLIB_AGENT_H

#include <cstdint>
#include <optional>
#include <string>
#include <tuple>
#include <variant>
#include <vector>

#include "lw_vec.h"
#include "lw_maptool.h"

namespace lwlib
{

// --- Operation types (mirrors JSON schema in agent_ops.json) ---

struct AgentOpSet
{
    Point2i pos;
    int plane; // 0, 1, or 2
    uint16_t val;
};

struct AgentOpFillRect
{
    Point2i pos;
    int w, h;
    int plane;
    uint16_t val;
};

struct AgentOpRoomOutline
{
    Point2i pos; // top-left of the room interior
    int w, h;    // interior dimensions
    uint16_t wall_tile;
    uint16_t area_tile;    // tile value for interior floor (AREATILE..AREATILE+NUMAREAS-1, i.e. 107..145)
    uint16_t floor_texture; // combined floor+ceiling (low byte = floor, high byte = ceiling)
    struct Door
    {
        std::string side;    // "left", "right", "top", "bottom"
        int offset;          // tiles from top-left of that wall (0-based)
        uint16_t tile;       // door tile value (e.g. 90 = vertical, 91 = horizontal)
    };
    std::optional<Door> door;
};

struct AgentOpFloodFill
{
    Point2i seed;
    int plane;
    uint16_t val;
};

struct AgentOpDoor
{
    Point2i pos;
    uint16_t tile;
};

struct AgentOpFloorCeil
{
    Point2i pos;
    int w, h;
    uint8_t floor_tex;
    uint8_t ceil_tex;
};

using AgentOp = std::variant<AgentOpSet, AgentOpFillRect, AgentOpRoomOutline,
                              AgentOpFloodFill, AgentOpDoor, AgentOpFloorCeil>;

struct AgentOpsFile
{
    int version;
    std::vector<AgentOp> ops;
};

// --- Context types ---

struct RoomInfo
{
    int id;
    std::vector<Point2i> tiles;    // all tile positions in the room
    std::vector<Point2i> perimeter; // solid tiles bordering this room
    Box2i bounds;
    struct DoorInfo
    {
        Point2i pos;
        uint16_t tile;
        int connects_to_room_id; // -1 if unknown
    };
    std::vector<DoorInfo> doors; // doors on perimeter
};

struct AgentContext
{
    int map_size;
    Point2i cursor;
    RoomInfo current_room;
    std::vector<RoomInfo> adjacent_rooms;
    // surrounding_shell: tiles in bounds.expand(1) not in current_room
    // tuple: (x, y, plane0, plane1, floor_texture, ceiling_texture)
    std::vector<std::tuple<Point2i, uint16_t, uint16_t, uint16_t, uint16_t>> shell;
};

/**
 * MapAgent - exports map context for an LLM agent and applies the
 * resulting tile operations back to the map.
 */
class MapAgent
{
public:
    MapAgent(MapTool_Map_t *map, Point2i cursor_pos);

    // --- Context export ---
    AgentContext buildContext();
    bool exportContext(const std::string &path); // writes JSON

    // --- Operations import & apply ---
    static AgentOpsFile parseOpsFile(const std::string &path);
    bool applyOps(const AgentOpsFile &ops);

    // --- Prompt construction ---
    static std::string buildPromptSuffix(const std::string &userCommand,
                                         const std::string &opsFilePath);

private:
    MapTool_Map_t *m_map;
    Point2i m_cursor;

    // Flood-fill to find room boundaries
    RoomInfo extractRoom(Point2i seed);
    std::vector<RoomInfo> findAdjacentRooms(const RoomInfo &room);

    // Per-op applicators
    void applySet(const AgentOpSet &op);
    void applyFillRect(const AgentOpFillRect &op);
    void applyRoomOutline(const AgentOpRoomOutline &op);
    void applyFloodFill(const AgentOpFloodFill &op);
    void applyDoor(const AgentOpDoor &op);
    void applyFloorCeil(const AgentOpFloorCeil &op);
};

} // namespace lwlib

#endif
