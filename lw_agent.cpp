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

#include <fstream>
#include <queue>
#include <set>
#include <cstdio>
#include <sstream>

#include <nlohmann/json.hpp>

#include "lw_agent.h"
#include "wl_def.h"

using namespace lwlib;
using json = nlohmann::json;

// Local macros matching those in lw_maptool.cpp for accessing the map.
// Undefine the wl_def.h version first.
#ifdef MAPSPOT
#undef MAPSPOT
#endif
#define MAPSPOT(x, y, plane) m_map->planes[plane][(y)*MAPSIZE + (x)]
#define FLOORSPOT(x, y) m_map->floorplane[(y)*MAPSIZE + (x)]
#define MAPSPOT_ISDOOR(x, y)                                  \
    (TILEINMAP(x, y) && MAPSPOT(x, y, 0) >= DOORTILE_FIRST && \
     MAPSPOT(x, y, 0) <= DOORTILE_LAST)

// Uncomment to enable dry-run mode: apply functions print inputs and skip execution
//#define AGENT_DRY_RUN

// ---------------------------------------------------------------------------
// JSON helpers for this minimal ordered_json (numbers stored as strings)
// ---------------------------------------------------------------------------

// The ordered_json class only supports null, bool, string, object, array.
// All numeric values are stored as strings (matching existing usage in the codebase).

static std::string numStr(int v)
{
    return std::to_string(v);
}

static int intFromJson(const json &j)
{
    // j.get<std::string>() returns "" for non-string kinds
    std::string s = j.get<std::string>();
    if (s.empty()) return 0;
    return std::stoi(s);
}

static uint16_t u16FromJson(const json &j)
{
    std::string s = j.get<std::string>();
    if (s.empty()) return 0;
    return static_cast<uint16_t>(std::stoul(s));
}

static uint8_t u8FromJson(const json &j)
{
    std::string s = j.get<std::string>();
    if (s.empty()) return 0;
    return static_cast<uint8_t>(std::stoul(s));
}

// Check if a json value is null (dump() is the only way to inspect kind)
static bool isNull(const json &j)
{
    return j.dump() == "null";
}

// Check if a key exists in a json object (const, non-mutating access)
static bool hasKey(const json &j, const std::string &key)
{
    const json &child = std::as_const(j)[key];
    return !isNull(child);
}

// ---------------------------------------------------------------------------
// Context export: build JSON for agent_context.json
// ---------------------------------------------------------------------------

static json pointToJson(const Point2i &p)
{
    json arr = json::array();
    arr.push_back(json(numStr(p.v[0])));
    arr.push_back(json(numStr(p.v[1])));
    return arr;
}

static json tileToJson(int x, int y, uint16_t plane0, uint16_t plane1,
                        uint16_t floortex, uint16_t ceiltex)
{
    json arr = json::array();
    arr.push_back(json(numStr(x)));
    arr.push_back(json(numStr(y)));
    arr.push_back(json(numStr(plane0)));
    arr.push_back(json(numStr(plane1)));
    arr.push_back(json(numStr(floortex)));
    arr.push_back(json(numStr(ceiltex)));
    return arr;
}

static json boxToJson(const Box2i &b)
{
    json obj = json::object();
    obj["x_min"] = json(numStr(lwlib_X(b.p[0])));
    obj["y_min"] = json(numStr(lwlib_Y(b.p[0])));
    obj["x_max"] = json(numStr(lwlib_X(b.p[1])));
    obj["y_max"] = json(numStr(lwlib_Y(b.p[1])));
    return obj;
}

static json doorToJson(const RoomInfo::DoorInfo &d)
{
    json obj = json::object();
    obj["x"] = json(numStr(d.pos.v[0]));
    obj["y"] = json(numStr(d.pos.v[1]));
    obj["tile"] = json(numStr(d.tile));
    obj["connects_to_room_id"] = json(numStr(d.connects_to_room_id));
    return obj;
}

static json roomToJson(const RoomInfo &room)
{
    json tilesArray = json::array();
    for (const auto &t : room.tiles)
    {
        tilesArray.push_back(pointToJson(t));
    }

    json doorsArray = json::array();
    for (const auto &d : room.doors)
    {
        doorsArray.push_back(doorToJson(d));
    }

    json obj = json::object();
    obj["id"] = json(numStr(room.id));
    obj["tiles"] = tilesArray;
    obj["bounds"] = boxToJson(room.bounds);
    obj["doors"] = doorsArray;
    return obj;
}

static json contextToJson(const AgentContext &ctx)
{
    json roomsArray = json::array();
    for (const auto &r : ctx.adjacent_rooms)
    {
        roomsArray.push_back(roomToJson(r));
    }

    json shellArr = json::array();
    for (const auto &t : ctx.shell)
    {
        shellArr.push_back(tileToJson(
            lwlib_X(std::get<0>(t)), lwlib_Y(std::get<0>(t)),
            std::get<1>(t), std::get<2>(t), std::get<3>(t), std::get<4>(t)));
    }

    json obj = json::object();
    obj["version"] = json(numStr(1));
    obj["map_size"] = json(numStr(ctx.map_size));
    obj["cursor"] = pointToJson(ctx.cursor);
    obj["current_room"] = roomToJson(ctx.current_room);
    obj["adjacent_rooms"] = roomsArray;
    obj["surrounding_shell"] = shellArr;
    return obj;
}

// ---------------------------------------------------------------------------
// Operation parsing: from agent_ops.json
// ---------------------------------------------------------------------------

static Point2i parsePoint(const json &j)
{
    // j is an array of string-encoded numbers: ["32", "30"]
    int x = 0, y = 0;
    if (j.size() >= 2)
    {
        x = intFromJson(j[0]);
        y = intFromJson(j[1]);
    }
    return vec2i(x, y);
}

static Point2i parsePointFromObj(const json &obj)
{
    // Try "pos" array first, then "x"/"y" fields
    if (hasKey(obj, "pos"))
    {
        const json &pos = std::as_const(obj)["pos"];
        if (!isNull(pos) && pos.size() >= 2)
            return parsePoint(pos);
    }
    int x = 0, y = 0;
    if (hasKey(obj, "x")) x = intFromJson(std::as_const(obj)["x"]);
    if (hasKey(obj, "y")) y = intFromJson(std::as_const(obj)["y"]);
    return vec2i(x, y);
}

static AgentOp parseOp(const json &opJson)
{
    if (hasKey(opJson, "set"))
    {
        const json &s = std::as_const(opJson)["set"];
        return AgentOpSet{parsePointFromObj(s),
                          intFromJson(std::as_const(s)["plane"]),
                          u16FromJson(std::as_const(s)["val"])};
    }
    if (hasKey(opJson, "fill_rect"))
    {
        const json &f = std::as_const(opJson)["fill_rect"];
        return AgentOpFillRect{parsePointFromObj(f),
                               intFromJson(std::as_const(f)["w"]),
                               intFromJson(std::as_const(f)["h"]),
                               intFromJson(std::as_const(f)["plane"]),
                               u16FromJson(std::as_const(f)["val"])};
    }
    if (hasKey(opJson, "room_outline"))
    {
        const json &r = std::as_const(opJson)["room_outline"];
        AgentOpRoomOutline ro;
        ro.pos = parsePointFromObj(r);
        ro.w = intFromJson(std::as_const(r)["w"]);
        ro.h = intFromJson(std::as_const(r)["h"]);
        ro.wall_tile = u16FromJson(std::as_const(r)["wall_tile"]);
        ro.area_tile = hasKey(r, "area_tile")
                           ? u16FromJson(std::as_const(r)["area_tile"])
                           : 107; // AREATILE
        ro.floor_texture = hasKey(r, "floor_texture")
                               ? u16FromJson(std::as_const(r)["floor_texture"])
                               : 0;

        if (hasKey(r, "door"))
        {
            const json &d = std::as_const(r)["door"];
            if (!isNull(d))
            {
                AgentOpRoomOutline::Door door;
                door.side = std::as_const(d)["side"].get<std::string>();
                door.offset = intFromJson(std::as_const(d)["offset"]);
                door.tile = u16FromJson(std::as_const(d)["tile"]);
                ro.door = door;
            }
        }
        return ro;
    }
    if (hasKey(opJson, "flood_fill"))
    {
        const json &f = std::as_const(opJson)["flood_fill"];
        Point2i seed;
        if (hasKey(f, "seed"))
            seed = parsePoint(std::as_const(f)["seed"]);
        else
            seed = parsePointFromObj(f);
        return AgentOpFloodFill{seed,
                                intFromJson(std::as_const(f)["plane"]),
                                u16FromJson(std::as_const(f)["val"])};
    }
    if (hasKey(opJson, "door"))
    {
        const json &d = std::as_const(opJson)["door"];
        return AgentOpDoor{parsePointFromObj(d),
                           u16FromJson(std::as_const(d)["tile"])};
    }
    if (hasKey(opJson, "floorceil"))
    {
        const json &f = std::as_const(opJson)["floorceil"];
        return AgentOpFloorCeil{parsePointFromObj(f),
                                intFromJson(std::as_const(f)["w"]),
                                intFromJson(std::as_const(f)["h"]),
                                u8FromJson(std::as_const(f)["floor"]),
                                u8FromJson(std::as_const(f)["ceil"])};
    }

    throw std::runtime_error("Unknown operation type in agent_ops.json");
}

// ---------------------------------------------------------------------------
// MapAgent implementation
// ---------------------------------------------------------------------------

MapAgent::MapAgent(MapTool_Map_t *map, Point2i cursor_pos)
    : m_map(map), m_cursor(cursor_pos)
{
}

// --- Context export ---

AgentContext MapAgent::buildContext()
{
    AgentContext ctx;
    ctx.map_size = MAPSIZE;
    ctx.cursor = m_cursor;

    ctx.current_room = extractRoom(m_cursor);
    ctx.adjacent_rooms = findAdjacentRooms(ctx.current_room);

    if (ctx.current_room.tiles.empty())
    {
        return ctx;
    }

    // Collect room tile positions for fast lookup
    std::set<std::pair<int, int>> roomSet;
    for (const auto &t : ctx.current_room.tiles)
    {
        roomSet.insert({t.v[0], t.v[1]});
    }

    const auto &b = ctx.current_room.bounds;
    const int x1 = std::max(lwlib_X(b.p[0]) - 1, 0);
    const int y1 = std::max(lwlib_Y(b.p[0]) - 1, 0);
    const int x2 = std::min(lwlib_X(b.p[1]) + 1, MAPSIZE - 1);
    const int y2 = std::min(lwlib_Y(b.p[1]) + 1, MAPSIZE - 1);

    for (int y = y1; y <= y2; y++)
    {
        for (int x = x1; x <= x2; x++)
        {
            if (roomSet.count({x, y}))
                continue;

            uint16_t plane0 = MAPSPOT(x, y, 0);
            uint16_t plane1 = MAPSPOT(x, y, 1);
            uint16_t floorplane = FLOORSPOT(x, y);
            uint16_t ceiltex = (floorplane >> 8) & 0xff;
            uint16_t floortex = floorplane & 0xff;
            ctx.shell.push_back(
                std::make_tuple(vec2i(x, y), plane0, plane1, floortex, ceiltex));
        }
    }

    return ctx;
}

bool MapAgent::exportContext(const std::string &path)
{
    auto ctx = buildContext();
    json j = contextToJson(ctx);

    std::ofstream ofs(path);
    if (!ofs.is_open())
        return false;

    ofs << j.dump(2);
    return true;
}

// --- Operations import ---

AgentOpsFile MapAgent::parseOpsFile(const std::string &path)
{
    AgentOpsFile result;
    result.version = 0;

    std::ifstream ifs(path);
    if (!ifs.is_open())
        return result;

    printf("parsing json file\n");
    json j;
    ifs >> j;
    printf("finished parsing json file\n");

    // Handle bare op object (no version/ops wrapper at all)
    static const char *opKeys[] = {"set", "fill_rect", "room_outline",
                                   "flood_fill", "door", "floorceil"};
    bool isBareOp = false;
    for (const auto &key : opKeys)
    {
        if (hasKey(j, key))
        {
            isBareOp = true;
            break;
        }
    }

    if (isBareOp)
    {
        // Entire file is a single operation object, e.g. {"room_outline":{...}}
        result.version = 1;
        result.ops.push_back(parseOp(j));
        return result;
    }

    result.version = intFromJson(std::as_const(j)["version"]);

    const json &opsArr = std::as_const(j)["ops"];
    if (!isNull(opsArr))
    {
        // ordered_json has no is_array() — check dump prefix
        std::string opsDump = opsArr.dump();
        if (!opsDump.empty() && opsDump[0] == '[')
        {
            // Normal case: "ops" is an array of operation objects
            for (size_t i = 0; i < opsArr.size(); i++)
            {
                result.ops.push_back(parseOp(opsArr[i]));
            }
        }
        else
        {
            // Single operation object without array brackets, e.g. "ops":{...}
            result.ops.push_back(parseOp(opsArr));
        }
    }

    return result;
}

// --- Operations application ---

bool MapAgent::applyOps(const AgentOpsFile &ops)
{
    for (const auto &op : ops.ops)
    {
        std::visit(
            [this](const auto &concrete) {
                using T = std::decay_t<decltype(concrete)>;
                if constexpr (std::is_same_v<T, AgentOpSet>)
                    applySet(concrete);
                else if constexpr (std::is_same_v<T, AgentOpFillRect>)
                    applyFillRect(concrete);
                else if constexpr (std::is_same_v<T, AgentOpRoomOutline>)
                    applyRoomOutline(concrete);
                else if constexpr (std::is_same_v<T, AgentOpFloodFill>)
                    applyFloodFill(concrete);
                else if constexpr (std::is_same_v<T, AgentOpDoor>)
                    applyDoor(concrete);
                else if constexpr (std::is_same_v<T, AgentOpFloorCeil>)
                    applyFloorCeil(concrete);
            },
            op);
    }
    return true;
}

// --- Prompt construction ---

std::string MapAgent::buildPromptSuffix(const std::string &userCommand,
                                        const std::string &opsFilePath)
{
    std::ostringstream ss;
    ss << "User wants to: " << userCommand << "\n"
       << "\n"
       << "When the user asks to insert a room, use the \"room_outline\" op.\n"
       << "This is the ONLY op that creates rooms.\n"
       << "The \"room_outline\" op is sufficient to form a basic room on its own.\n"
       << "\n"
       << "Write tile operations to " << opsFilePath << " using the write tool.\n"
       << "JSON format: {\"version\":\"1\",\"ops\":[\"op1\":{...},\"op2\":{...},...]}\n"
       << "where \"op1\" and \"op2\", etc, are one of the available ops described below.\n"
       << "IMPORTANT: All numeric values MUST be JSON strings, e.g. \"1\" not 1.\n"
       << "The JSON parser only supports strings, true, false, null.\n"
       << "\n"
       << "Do make sure the JSON format above is adhered to. In particular the JSON array is REQUIRED and the op codes MUST be present and must be chosen from one of the available ops below!\n"
       << "\n"
       << "Available ops:\n"
       << "- set: {\"x\":\"N\",\"y\":\"N\",\"plane\":\"N\",\"val\":\"N\"}\n"
       << "- fill_rect: {\"x\":\"N\",\"y\":\"N\",\"w\":\"N\",\"h\":\"N\","
       << "\"plane\":\"N\",\"val\":\"N\"}\n"
       << "- room_outline: {\"x\":\"N\",\"y\":\"N\",\"w\":\"N\",\"h\":\"N\","
       << "\"wall_tile\":\"N\",\"area_tile\":\"N\",\"floor_texture\":\"N\","
       << "\"door\":{\"side\":\"left|right|top|bottom\","
       << "\"offset\":\"N\",\"tile\":\"N\"}}\n"
       << "- door: {\"x\":\"N\",\"y\":\"N\",\"tile\":\"N\"}\n"
       << "- floorceil: {\"x\":\"N\",\"y\":\"N\",\"w\":\"N\",\"h\":\"N\","
       << "\"floor\":\"N\",\"ceil\":\"N\"}\n"
       << "- flood_fill: {\"x\":\"N\",\"y\":\"N\",\"plane\":\"N\",\"val\":\"N\"}\n"
       << "\n"
       << "Map tile values: 0=empty, 1-89=solid wall, 90-105=door "
       << "(even=vertical odd=horizontal), "
       << "106=ambush, 107-145=area tile.\n"
       << "For unlocked doors: 90=vertical, 91=horizontal.\n"
       << "\n"
       << "ROOM_OUTLINE RULES — follow these exactly when placing a room_outline:\n"
       << "\n"
       << "1. DOOR ADJACENCY: The door tile must be IMMEDIATELY adjacent to the cursor\n"
       << "   (touching with no gap). For example, if cursor is at (26,20) and the user\n"
       << "   says \"on the left\", the door goes at (25,20) — exactly one tile left of cursor.\n"
       << "\n"
       << "2. HOW TO CALCULATE ROOM X/Y FROM CURSOR AND DOOR SIDE:\n"
       << "   The door sits on the room's border, on the side specified by \"side\".\n"
       << "   - door side \"right\":  the door tile is at (x + w - 1, y + offset).\n"
       << "     To make it adjacent to cursor, set x + w - 1 = cursor.x - 1 (if room is to the left)\n"
       << "     so x = cursor.x - w.\n"
       << "   - door side \"left\":   the door tile is at (x, y + offset).\n"
       << "     To make it adjacent, set x = cursor.x + 1 (if room is to the right).\n"
       << "   - door side \"bottom\": the door tile is at (x + offset, y + h - 1).\n"
       << "     To make it adjacent, set y + h - 1 = cursor.y - 1 (if room is above)\n"
       << "     so y = cursor.y - h.\n"
       << "   - door side \"top\":    the door tile is at (x + offset, y).\n"
       << "     To make it adjacent, set y = cursor.y + 1 (if room is below).\n"
       << "\n"
       << "3. TILE CONSTRAINTS:\n"
       << "   - Tiles you change to form the new room must be solid walls already (1-89).\n"
       << "   - All tiles you change (except the door tile) must be surrounded with solid\n"
       << "     walls in all 4 directions (east, west, north, south).\n"
       << "\n"
       << "4. AREA TILE SELECTION:\n"
       << "   - Use the area tile at the cursor to decide which area_tile value to store in the new room.\n"
       << "\n"
       << "Do NOT print the JSON. Only write the file. Do not explain your plan.";
    return ss.str();
}

// --- Per-op applicators ---

void MapAgent::applySet(const AgentOpSet &op)
{
    printf("AGENT applySet: pos=(%d,%d) plane=%d val=%u\n",
           op.pos.v[0], op.pos.v[1], op.plane, op.val);
#ifdef AGENT_DRY_RUN
    return;
#endif
    int x = op.pos.v[0];
    int y = op.pos.v[1];
    if (!TILEINMAP(x, y))
        return;

    switch (op.plane)
    {
    case 0:
        MAPSPOT(x, y, 0) = op.val;
        break;
    case 1:
        MAPSPOT(x, y, 1) = op.val;
        break;
    case 2:
        FLOORSPOT(x, y) = op.val;
        break;
    }
}

void MapAgent::applyFillRect(const AgentOpFillRect &op)
{
    printf("AGENT applyFillRect: pos=(%d,%d) w=%d h=%d plane=%d val=%u\n",
           op.pos.v[0], op.pos.v[1], op.w, op.h, op.plane, op.val);
#ifdef AGENT_DRY_RUN
    return;
#endif
    int x0 = op.pos.v[0];
    int y0 = op.pos.v[1];

    for (int y = y0; y < y0 + op.h && y < MAPSIZE; y++)
    {
        for (int x = x0; x < x0 + op.w && x < MAPSIZE; x++)
        {
            if (x < 0 || y < 0 || x >= MAPSIZE || y >= MAPSIZE)
                continue;
            switch (op.plane)
            {
            case 0:
                MAPSPOT(x, y, 0) = op.val;
                break;
            case 1:
                MAPSPOT(x, y, 1) = op.val;
                break;
            case 2:
                FLOORSPOT(x, y) = op.val;
                break;
            }
        }
    }
}

void MapAgent::applyRoomOutline(const AgentOpRoomOutline &op)
{
    printf("AGENT applyRoomOutline: pos=(%d,%d) w=%d h=%d wall_tile=%u area_tile=%u floor_tex=%u",
           op.pos.v[0], op.pos.v[1], op.w, op.h, op.wall_tile, op.area_tile, op.floor_texture);
    if (op.door)
        printf(" door={side=%s off=%d tile=%u}",
               op.door->side.c_str(), op.door->offset, op.door->tile);
    printf("\n");
#ifdef AGENT_DRY_RUN
    return;
#endif
    int rx = op.pos.v[0]; // top-left of interior
    int ry = op.pos.v[1];
    int rw = op.w;
    int rh = op.h;
    uint16_t wall = op.wall_tile;

    // Top wall
    applyFillRect(AgentOpFillRect{vec2i(rx - 1, ry - 1), rw + 2, 1, 0, wall});
    // Bottom wall
    applyFillRect(AgentOpFillRect{vec2i(rx - 1, ry + rh), rw + 2, 1, 0, wall});
    // Left wall
    applyFillRect(AgentOpFillRect{vec2i(rx - 1, ry), 1, rh, 0, wall});
    // Right wall
    applyFillRect(AgentOpFillRect{vec2i(rx + rw, ry), 1, rh, 0, wall});

    // Interior: fill with area tile
    applyFillRect(AgentOpFillRect{vec2i(rx, ry), rw, rh, 0, op.area_tile});

    // Floor/ceiling texture for interior
    if (op.floor_texture != 0)
    {
        applyFillRect(AgentOpFillRect{vec2i(rx, ry), rw, rh, 2, op.floor_texture});
    }

    // Door placement
    if (op.door)
    {
        const auto &d = *op.door;
        int dx = 0, dy = 0;

        if (d.side == "left")
        {
            dx = rx - 1;
            dy = ry + d.offset;
        }
        else if (d.side == "right")
        {
            dx = rx + rw;
            dy = ry + d.offset;
        }
        else if (d.side == "top")
        {
            dx = rx + d.offset;
            dy = ry - 1;
        }
        else if (d.side == "bottom")
        {
            dx = rx + d.offset;
            dy = ry + rh;
        }

        if (TILEINMAP(dx, dy))
        {
            MAPSPOT(dx, dy, 0) = d.tile;
            MAPSPOT(dx, dy, 1) = 0; // clear actors at door
        }
    }
}

void MapAgent::applyFloodFill(const AgentOpFloodFill &op)
{
    printf("AGENT applyFloodFill: seed=(%d,%d) plane=%d val=%u\n",
           op.seed.v[0], op.seed.v[1], op.plane, op.val);
#ifdef AGENT_DRY_RUN
    return;
#endif
    int sx = op.seed.v[0];
    int sy = op.seed.v[1];
    if (!TILEINMAP(sx, sy))
        return;

    uint16_t targetVal = 0;
    switch (op.plane)
    {
    case 0:
        targetVal = MAPSPOT(sx, sy, 0);
        break;
    case 1:
        targetVal = MAPSPOT(sx, sy, 1);
        break;
    case 2:
        targetVal = FLOORSPOT(sx, sy);
        break;
    }

    if (targetVal == op.val)
        return;

    std::queue<Point2i> q;
    q.push(op.seed);

    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};

    while (!q.empty())
    {
        Point2i cur = q.front();
        q.pop();
        int cx = cur.v[0];
        int cy = cur.v[1];

        // Skip if already filled (by a different path)
        uint16_t curVal = 0;
        switch (op.plane)
        {
        case 0:
            curVal = MAPSPOT(cx, cy, 0);
            break;
        case 1:
            curVal = MAPSPOT(cx, cy, 1);
            break;
        case 2:
            curVal = FLOORSPOT(cx, cy);
            break;
        }
        if (curVal != targetVal)
            continue;

        switch (op.plane)
        {
        case 0:
            MAPSPOT(cx, cy, 0) = op.val;
            break;
        case 1:
            MAPSPOT(cx, cy, 1) = op.val;
            break;
        case 2:
            FLOORSPOT(cx, cy) = op.val;
            break;
        }

        for (int i = 0; i < 4; i++)
        {
            int nx = cx + dx[i];
            int ny = cy + dy[i];
            if (!TILEINMAP(nx, ny))
                continue;

            uint16_t nval = 0;
            switch (op.plane)
            {
            case 0:
                nval = MAPSPOT(nx, ny, 0);
                break;
            case 1:
                nval = MAPSPOT(nx, ny, 1);
                break;
            case 2:
                nval = FLOORSPOT(nx, ny);
                break;
            }

            if (nval == targetVal)
                q.push(vec2i(nx, ny));
        }
    }
}

void MapAgent::applyDoor(const AgentOpDoor &op)
{
    printf("AGENT applyDoor: pos=(%d,%d) tile=%u\n",
           op.pos.v[0], op.pos.v[1], op.tile);
#ifdef AGENT_DRY_RUN
    return;
#endif
    int x = op.pos.v[0];
    int y = op.pos.v[1];
    if (!TILEINMAP(x, y))
        return;

    MAPSPOT(x, y, 0) = op.tile;
    MAPSPOT(x, y, 1) = 0; // clear actors at door
}

void MapAgent::applyFloorCeil(const AgentOpFloorCeil &op)
{
    printf("AGENT applyFloorCeil: pos=(%d,%d) w=%d h=%d floor_tex=%u ceil_tex=%u\n",
           op.pos.v[0], op.pos.v[1], op.w, op.h, op.floor_tex, op.ceil_tex);
#ifdef AGENT_DRY_RUN
    return;
#endif
    int x0 = op.pos.v[0];
    int y0 = op.pos.v[1];

    for (int y = y0; y < y0 + op.h && y < MAPSIZE; y++)
    {
        for (int x = x0; x < x0 + op.w && x < MAPSIZE; x++)
        {
            if (x < 0 || y < 0)
                continue;
            uint16_t val = (uint16_t(op.ceil_tex) << 8) | op.floor_tex;
            FLOORSPOT(x, y) = val;
        }
    }
}

// --- Room extraction ---

RoomInfo MapAgent::extractRoom(Point2i seed)
{
    RoomInfo room;
    room.id = 0;

    int sx = seed.v[0];
    int sy = seed.v[1];

    if (!TILEINMAP(sx, sy))
        return room;

    // If cursor is on a solid tile, return empty room
    if (MAPSPOT_ISSOLID(sx, sy))
        return room;

    // BFS flood-fill for contiguous non-solid region
    std::queue<Point2i> q;
    std::set<std::pair<int, int>> visited;
    std::set<std::pair<int, int>> perimeterSet;

    q.push(seed);
    visited.insert({sx, sy});

    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};

    int minX = sx, minY = sy, maxX = sx, maxY = sy;

    while (!q.empty())
    {
        Point2i cur = q.front();
        q.pop();
        int cx = cur.v[0];
        int cy = cur.v[1];

        room.tiles.push_back(cur);

        if (cx < minX) minX = cx;
        if (cy < minY) minY = cy;
        if (cx > maxX) maxX = cx;
        if (cy > maxY) maxY = cy;

        for (int i = 0; i < 4; i++)
        {
            int nx = cx + dx[i];
            int ny = cy + dy[i];

            if (!TILEINMAP(nx, ny))
            {
                // Map edge acts as perimeter
                perimeterSet.insert({nx, ny});
                continue;
            }

            if (MAPSPOT_ISSOLID(nx, ny))
            {
                // Solid neighbor → perimeter
                perimeterSet.insert({nx, ny});
            }
            else if (MAPSPOT_ISDOOR(nx, ny))
            {
                // Door neighbor → record as door, also perimeter
                RoomInfo::DoorInfo di;
                di.pos = vec2i(nx, ny);
                di.tile = MAPSPOT(nx, ny, 0);
                di.connects_to_room_id = -1;
                room.doors.push_back(di);
                perimeterSet.insert({nx, ny});
            }
            else if (!visited.count({nx, ny}))
            {
                visited.insert({nx, ny});
                q.push(vec2i(nx, ny));
            }
        }
    }

    room.bounds.p[0] = vec2i(minX, minY);
    room.bounds.p[1] = vec2i(maxX, maxY);

    for (const auto &p : perimeterSet)
    {
        room.perimeter.push_back(vec2i(p.first, p.second));
    }

    return room;
}

std::vector<RoomInfo> MapAgent::findAdjacentRooms(const RoomInfo &room)
{
    std::vector<RoomInfo> adjacent;

    if (room.doors.empty())
        return adjacent;

    // For each door, flood-fill into the connected room
    for (const auto &doorInfo : room.doors)
    {
        int dx = doorInfo.pos.v[0];
        int dy = doorInfo.pos.v[1];

        // Determine door orientation: vertical door (even tile) connects horizontally
        bool verticalDoor = (doorInfo.tile % 2 == 0);
        int stepX = verticalDoor ? 1 : 0;
        int stepY = verticalDoor ? 0 : 1;

        // Try both directions from the door
        for (int sign = -1; sign <= 1; sign += 2)
        {
            int nx = dx + stepX * sign;
            int ny = dy + stepY * sign;

            if (!TILEINMAP(nx, ny))
                continue;
            if (MAPSPOT_ISSOLID(nx, ny))
                continue;
            if (MAPSPOT_ISDOOR(nx, ny))
                continue;

            // Check that this tile isn't already in the current room
            bool inCurrentRoom = false;
            for (const auto &t : room.tiles)
            {
                if (t.v[0] == nx && t.v[1] == ny)
                {
                    inCurrentRoom = true;
                    break;
                }
            }
            if (inCurrentRoom)
                continue;

            RoomInfo adjRoom = extractRoom(vec2i(nx, ny));
            if (!adjRoom.tiles.empty())
            {
                adjRoom.id = static_cast<int>(adjacent.size()) + 1;
                // Update door connection info
                for (auto &d : adjRoom.doors)
                {
                    if (d.pos.v[0] == dx && d.pos.v[1] == dy)
                        d.connects_to_room_id = room.id;
                }
                adjacent.push_back(adjRoom);
            }
        }
    }

    return adjacent;
}
