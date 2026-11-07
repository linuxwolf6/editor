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
#include <cstdio>
#include <sstream>
#include <algorithm>
#include <cmath>

#include <nlohmann/json.hpp>

#include "lw_agent.h"
#include "lw_edit.h"
#include "lw_maptool.h"
#include "wl_def.h"

using namespace lwlib;
using json = nlohmann::json;

namespace lwlib {
lwlib_EnumStr(AgentSide, "left", "right", "top", "bottom", );
lwlib_EnumStr(AgentLightHaloShape, "round", "square", );
}

// Local macros matching those in lw_maptool.cpp for accessing the map.
// Undefine the wl_def.h version first.
#ifdef MAPSPOT
#undef MAPSPOT
#endif
#define MAPSPOT(x, y, plane) m_map->planes[plane][(y)*MAPSIZE + (x)]
#define FLOORSPOT(x, y) m_map->floorplane[(y)*MAPSIZE + (x)]
#define LIGHTSPOT(x, y) m_map->lightplane[(y)*MAPSIZE + (x)]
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

static uint8_t clampU8(int v)
{
    if (v < 0) return 0;
    if (v > 255) return 255;
    return static_cast<uint8_t>(v);
}

#if 0
static bool boolFromJson(const json &j)
{
    const std::string raw = j.dump();
    if (raw == "true") return true;
    if (raw == "false") return false;

    std::string s = j.get<std::string>();
    return !(s.empty() || s == "false" || s == "0" || s == "no");
}
#endif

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
// Context export: minimal stub — the agent no longer needs room/cursor data.
// ---------------------------------------------------------------------------

static json contextToJson(const AgentContext &ctx)
{
    json obj = json::object();
    obj["version"] = json(numStr(ctx.version));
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
        // side is required — editor computes position from cursor + side
        std::string sideStr = std::as_const(r)["side"].get<std::string>();
        if (sideStr == "left")
            ro.side = AgentSide::Left;
        else if (sideStr == "right")
            ro.side = AgentSide::Right;
        else if (sideStr == "top")
            ro.side = AgentSide::Top;
        else if (sideStr == "bottom")
            ro.side = AgentSide::Bottom;
        else
            ro.side = AgentSide::Left; // fallback
        ro.w = intFromJson(std::as_const(r)["w"]);
        ro.h = intFromJson(std::as_const(r)["h"]);
        if (hasKey(r, "ambient_light_level"))
            ro.ambient_light_level = clampU8(intFromJson(std::as_const(r)["ambient_light_level"]));
        else if (hasKey(r, "ambient_light"))
            ro.ambient_light_level = clampU8(intFromJson(std::as_const(r)["ambient_light"]));
        // door_needed: default to true unless explicitly set to false
        if (hasKey(r, "door_needed"))
        {
            const json &doorNeeded = std::as_const(r)["door_needed"];
            std::string dnStr = doorNeeded.get<std::string>();
            ro.door_needed = (dnStr != "false" && dnStr != "0" && dnStr != "no");
        }
        else
        {
            ro.door_needed = true;
        }
        // wall_tile, area_tile, floor_texture, door are set by the editor
        // in applyRoomOutline based on the cursor and map context.
        ro.wall_tile = 0;
        ro.area_tile = 0;
        ro.floor_texture = 0;
        return ro;
    }
    if (hasKey(opJson, "light_halo"))
    {
        const json &l = std::as_const(opJson)["light_halo"];
        AgentOpLightHalo lh;
        if (hasKey(l, "tileRadius"))
            lh.tileRadius = intFromJson(std::as_const(l)["tileRadius"]);
        else if (hasKey(l, "tile_radius"))
            lh.tileRadius = intFromJson(std::as_const(l)["tile_radius"]);
        if (hasKey(l, "maxLitLevel"))
            lh.maxLitLevel = clampU8(intFromJson(std::as_const(l)["maxLitLevel"]));
        else if (hasKey(l, "max_lit_level"))
            lh.maxLitLevel = clampU8(intFromJson(std::as_const(l)["max_lit_level"]));
        if (hasKey(l, "shape"))
        {
            std::string shapeStr = std::as_const(l)["shape"].get<std::string>();
            if (shapeStr == "square")
                lh.shape = AgentLightHaloShape::Square;
            else if (shapeStr == "round")
                lh.shape = AgentLightHaloShape::Round;
        }
        return lh;
    }
    if (hasKey(opJson, "light_scenery"))
    {
        const json &l = std::as_const(opJson)["light_scenery"];
        AgentOpLightScenery ls;
        if (hasKey(l, "ambient_light_level"))
            ls.ambient_light_level = static_cast<uint8_t>(
                std::clamp(intFromJson(std::as_const(l)["ambient_light_level"]), 0, 15));
        return ls;
    }
    if (hasKey(opJson, "scenery_blocking"))
    {
        const json &s = std::as_const(opJson)["scenery_blocking"];
        return AgentOpSceneryBlocking{-1, intFromJson(std::as_const(s)["type"]), false};
    }
    if (hasKey(opJson, "engine_prompt"))
    {
        return AgentOpEnginePrompt{false};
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

MapAgent::MapAgent(struct MapTool_Map_s *map, Point2i cursor_pos)
    : m_map(map), m_cursor(cursor_pos)
{
}

// --- Context export ---

AgentContext MapAgent::buildContext()
{
    AgentContext ctx;
    ctx.version = 1;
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
    static const char *opKeys[] = {"set", "fill_rect", "room_outline", "light_halo",
                                   "light_scenery", "scenery_blocking", "engine_prompt",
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
                {
                    // Room outline operations are not executed here.
                    // Instead, the caller should detect and handle them by updating the
                    // Edit pane. This allows the user to review and modify before execution.
                    printf("AGENT: skipping room_outline op in applyOps (caller will handle)\n");
                }
                else if constexpr (std::is_same_v<T, AgentOpLightHalo>)
                {
                    // Light halo operations are not executed here.
                    // Instead, the caller should detect and handle them by updating the
                    // Edit pane. This allows the user to review and modify before execution.
                    printf("AGENT: skipping light_halo op in applyOps (caller will handle)\n");
                }
                else if constexpr (std::is_same_v<T, AgentOpLightScenery>)
                {
                    // This operation is configured in the Edit pane and executed by MapTool.
                    printf("AGENT: skipping light_scenery op in applyOps (caller will handle)\n");
                }
                else if constexpr (std::is_same_v<T, AgentOpSceneryBlocking>)
                {
                    printf("AGENT: skipping scenery_blocking op in applyOps (caller will handle)\n");
                }
                else if constexpr (std::is_same_v<T, AgentOpEnginePrompt>)
                {
                    printf("AGENT: skipping engine_prompt op in applyOps (caller will handle)\n");
                }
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
       << "You do NOT need to calculate coordinates, wall tiles, area tiles, or door tiles.\n"
       << "The editor handles all of that automatically based on the cursor context.\n"
       << "\n"
       << "IMPORTANT: room_outline operations are NOT executed directly.\n"
       << "Instead, they populate fields in the editor's Edit pane for user review.\n"
       << "Only specify the fields that the user mentioned:\n"
       << "  - If user says \"insert above\": only include {\"side\":\"top\"} or similar\n"
       << "  - If user says \"5x5 room\": only include {\"w\":\"5\",\"h\":\"5\"}\n"
       << "  - Omit fields the user didn't mention; unspecified fields keep their previous values\n"
       << "  - If user explicitly asks for no door: include {\"door_needed\":\"false\"}\n"
       << "  - If user says \"using this room\" or \"based on this room\": include {\"request_source_pos\":true}\n"
       << "\n"
       << "When the user asks to insert/add a light halo around the cursor,\n"
       << "use the \"light_halo\" op and set only fields the user mentioned.\n"
       << "If shape is not specified, omit shape so it keeps the default \"round\".\n"
       << "IMPORTANT: light_halo operations are NOT executed directly.\n"
       << "They only populate mapTool.agent.lightHalo in the Edit pane.\n"
       << "Example: user says \"insert 5-tile light\" => {\"tileRadius\":\"5\"}\n"
       << "Example: user says \"insert 5-tile light up to intensity 10\" => "
       << "{\"tileRadius\":\"5\",\"maxLitLevel\":\"10\"}\n"
       << "Example: user says \"insert 5-tile square light\" => "
       << "{\"tileRadius\":\"5\",\"shape\":\"square\"}\n"
       << "Example: user says \"insert a 5-tile round light\" => "
       << "{\"tileRadius\":\"5\",\"shape\":\"round\"}\n"
       << "\n"
       << "When the user asks to light scenery, use the \"light_scenery\" op and set "
          "ambient_light_level only if they specify it.\n"
       << "This operation is configured in the Edit pane and must be executed there.\n"
       << "\n"
       << "When the user asks to make this scenery blocking or non-blocking, use the "
          "\"scenery_blocking\" op. Set type to \"1\" for block and \"0\" for none.\n"
       << "IMPORTANT: scenery_blocking operations are NOT executed directly.\n"
          "They populate mapTool.agent.sceneryBlocking for user review. The editor determines "
          "the statInfo from the actor under the cursor.\n"
       << "\n"
       << "When the user says \"for this actor\" or \"for these actors\" followed by a request,\n"
          "use the \"engine_prompt\" op with an empty object.\n"
       << "IMPORTANT: engine_prompt operations are NOT executed directly.\n"
          "They populate mapTool.agent.enginePrompt for user review. The user will fill in the "
          "prompt field and execute it manually from the Edit pane.\n"
       << "Example: user says \"for this actor: make the guard patrol faster\" => "
          "{\"engine_prompt\":{}}\n"
       << "\n"
       << "Write tile operations to " << opsFilePath << " using the write tool.\n"
       << "JSON format: {\"version\":\"1\",\"ops\":[{...},{...}]}\n"
       << "where each op object has a single key naming the operation.\n"
       << "IMPORTANT: All numeric values MUST be JSON strings, e.g. \"1\" not 1.\n"
       << "The JSON parser only supports strings, true, false, null.\n"
       << "\n"
       << "Do make sure the JSON format above is adhered to. In particular the JSON array\n"
       << "is REQUIRED and the op codes MUST be present and must be chosen from one of the\n"
       << "available ops below!\n"
       << "\n"
       << "Available ops:\n"
       << "- set: {\"x\":\"N\",\"y\":\"N\",\"plane\":\"N\",\"val\":\"N\"}\n"
       << "- fill_rect: {\"x\":\"N\",\"y\":\"N\",\"w\":\"N\",\"h\":\"N\","
       << "\"plane\":\"N\",\"val\":\"N\"}\n"
       << "- room_outline: {\"side\":\"left|right|top|bottom\",\"w\":\"N\",\"h\":\"N\",\"door_needed\":\"true|false\",\"request_source_pos\":true|false} (optional, partial fields OK)\n"
       << "- light_halo: {\"tileRadius\":\"N\",\"maxLitLevel\":\"N\",\"shape\":\"round|square\"} (optional, partial fields OK)\n"
       << "- light_scenery: {\"ambient_light_level\":\"0-15\"} (optional)\n"
       << "- scenery_blocking: {\"type\":\"0|1\"} (0=none, 1=block)\n"
       << "- engine_prompt: {} (empty object, for \"for this actor\" / \"for these actors\" requests)\n"
       << "- door: {\"x\":\"N\",\"y\":\"N\",\"tile\":\"N\"}\n"
       << "- floorceil: {\"x\":\"N\",\"y\":\"N\",\"w\":\"N\",\"h\":\"N\","
       << "\"floor\":\"N\",\"ceil\":\"N\"}\n"
       << "- flood_fill: {\"x\":\"N\",\"y\":\"N\",\"plane\":\"N\",\"val\":\"N\"}\n"
       << "\n"
       << "Map tile values (for set/fill_rect/door/flood_fill ops): "
       << "0=empty, 1-89=solid wall, 90-105=door "
       << "(even=vertical odd=horizontal), "
       << "106=ambush, 107-145=area tile.\n"
       << "\n"
       << "Do NOT print the JSON. Only write the file. Do not explain your plan.";
    return ss.str();
}

// --- Engine prompt preamble ---

std::string MapAgent::buildEnginePromptPreamble(const std::vector<int> &actorIds)
{
    std::ostringstream ss;
    ss << "You are editing a Wolfenstein 3D level.\n"
       << "\n"
       << "The file games/legacy_newedition/editstate.wle has most data relating to\n"
       << "static scenery, enemies and actors.\n"
       << "\n"
       << "An actor ID is the 'actor' field in a 'spawn' or 'statInfo' entry in editstate.wle.\n"
       << "It is NOT an enemy type index. It identifies a specific placed instance on the map.\n"
       << "\n"
       << "Affected actor IDs:";
    if (actorIds.empty())
    {
        ss << " (none)";
    }
    else
    {
        for (size_t i = 0; i < actorIds.size(); i++)
        {
            ss << (i == 0 ? " " : ", ") << actorIds[i];
        }
    }
    ss << "\n";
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
    printf("AGENT applyRoomOutline: side=%s w=%d h=%d door_needed=%d ambient=%u\n",
           AgentSide_Str[op.side], op.w, op.h, op.door_needed ? 1 : 0, op.ambient_light_level);
#ifdef AGENT_DRY_RUN
    return;
#endif
    int cx = m_cursor.v[0];
    int cy = m_cursor.v[1];
    int rw = op.w;
    int rh = op.h;
    uint8_t ambientLightLevel = op.ambient_light_level;

    // Compute door position (connection point) and interior top-left (rx,ry)
    int doorX = 0, doorY = 0; // tile where the door goes (shared boundary)
    int rx = 0, ry = 0;       // top-left of new room interior

    // Whether the door is on a vertical wall of the new room
    // (left/right placement → door on vertical wall; top/bottom → horizontal)
    bool verticalDoorWall = false;

    if (op.side == AgentSide::Left)
    {
        // Room is to the left of cursor. Door connects at (cx-1, cy).
        doorX = cx - 1;
        doorY = cy;
        rx = doorX - rw;        // interior is left of the door
        ry = cy - rh / 2;       // centre vertically on cursor
        verticalDoorWall = true;
    }
    else if (op.side == AgentSide::Right)
    {
        doorX = cx + 1;
        doorY = cy;
        rx = doorX + 1;         // interior is right of the door; door sits on left wall
        ry = cy - rh / 2;
        verticalDoorWall = true;
    }
    else if (op.side == AgentSide::Top)
    {
        doorX = cx;
        doorY = cy - 1;
        rx = cx - rw / 2;       // centre horizontally on cursor
        ry = doorY - rh;        // interior is above the door; door on bottom wall
        verticalDoorWall = false;
    }
    else if (op.side == AgentSide::Bottom)
    {
        doorX = cx;
        doorY = cy + 1;
        rx = cx - rw / 2;
        ry = doorY + 1;         // interior is below the door; door on top wall
        verticalDoorWall = false;
    }
    else
    {
        printf("AGENT applyRoomOutline: unknown side, skipping\n");
        return;
    }

    // --- Editor sets defaults based on map context ---

    Point2i sourceRoomPos = m_cursor;
    if (TILEINMAP(op.sourceRoomPos.v[0], op.sourceRoomPos.v[1]))
        sourceRoomPos = op.sourceRoomPos;
    const int sx = sourceRoomPos.v[0];
    const int sy = sourceRoomPos.v[1];

    // wall_tile: infer from the source room by finding the nearest solid tile.
    uint16_t wall = 0;
    if (TILEINMAP(sx, sy) && MAPSPOT_ISSOLID(sx, sy))
        wall = MAPSPOT(sx, sy, 0);
    if (wall == 0)
    {
        for (int r = 1; r < MAPSIZE && wall == 0; r++)
        {
            int minX = sx - r;
            int maxX = sx + r;
            int minY = sy - r;
            int maxY = sy + r;
            for (int y = minY; y <= maxY && wall == 0; y++)
            {
                if (TILEINMAP(minX, y) && MAPSPOT_ISSOLID(minX, y))
                    wall = MAPSPOT(minX, y, 0);
                else if (TILEINMAP(maxX, y) && MAPSPOT_ISSOLID(maxX, y))
                    wall = MAPSPOT(maxX, y, 0);
            }
            for (int x = minX + 1; x <= maxX - 1 && wall == 0; x++)
            {
                if (TILEINMAP(x, minY) && MAPSPOT_ISSOLID(x, minY))
                    wall = MAPSPOT(x, minY, 0);
                else if (TILEINMAP(x, maxY) && MAPSPOT_ISSOLID(x, maxY))
                    wall = MAPSPOT(x, maxY, 0);
            }
        }
    }

    // Fallback to the connection wall if no source-room wall was found.
    if (wall == 0 && TILEINMAP(doorX, doorY))
        wall = MAPSPOT(doorX, doorY, 0);
    if (wall == 0)
        wall = 1;

    // area_tile: find an unused area code not yet present in the map.
    // First, determine which area codes are already in use.
    uint16_t area_tile = MAPSPOT(cx, cy, 0);
    if (op.door_needed)
    {
        bool areaUsed[NUMAREAS] = {};
        for (int y = 0; y < MAPSIZE; y++)
        {
            for (int x = 0; x < MAPSIZE; x++)
            {
                uint16_t t = MAPSPOT(x, y, 0);
                if (t >= AREATILE && t <= LASTAREA)
                    areaUsed[t - AREATILE] = true;
            }
        }
        // Pick the first unused area code (skip area 0 = AREATILE+0 if possible,
        // to avoid reusing the same area as adjacent rooms).
        for (int i = 1; i < NUMAREAS; i++)
        {
            if (!areaUsed[i])
            {
                area_tile = AREATILE + i;
                break;
            }
        }
        // Fallback: area 0 if no other code is available
        if (area_tile == AREATILE && areaUsed[0])
        {
            // All areas used — reuse 0 anyway (shouldn't happen normally)
            area_tile = AREATILE;
        }
    }

    // floor_texture: copy from source room position
    uint16_t floor_texture = FLOORSPOT(sx, sy);

    // Ambient light source:
    // - door_needed=true: use the requested room-outline ambient value
    // - door_needed=false: preserve continuity by using cursor tile ambient
    if (!op.door_needed && TILEINMAP(cx, cy))
        ambientLightLevel = LIGHTSPOT(cx, cy).at(MapTool_LightTileComponent::Ambient).first;

    // door: always add, tile depends on orientation
    AgentOpRoomOutline::Door door;
    door.tile = verticalDoorWall ? DOORTILE_FIRST : (DOORTILE_FIRST+1);

    printf("AGENT applyRoomOutline: defaults wall=%u area=%u floor_tex=%u door_tile=%u source=(%d,%d)\n",
           wall, area_tile, floor_texture, door.tile, sx, sy);

    // Shift the room outward if the desired footprint collides with existing
    // non-solid tiles (area tiles, other doors, empty space).
    const int MAX_SHIFT = 32;
    const int MAX_SIDE_SHIFT = 16;
    int bestRx = rx, bestRy = ry;
    int shift = 0;
    int shift_ind = 0;
    for (shift_ind = 0; shift_ind < MAX_SHIFT; shift_ind++)
    {
        const int shift_side = shift_ind % MAX_SIDE_SHIFT;
        const int shift_out = shift_ind / MAX_SIDE_SHIFT;
        shift = (shift_side & 1) ? -(shift_side/2) : (shift_side/2);

        int tryRx = rx;
        int tryRy = ry;
        if (op.side == AgentSide::Left || op.side == AgentSide::Right)
        {
            tryRy = ry + shift;
            tryRx += (op.side == AgentSide::Left ? -shift_out : shift_out);
        }
        if (op.side == AgentSide::Top || op.side == AgentSide::Bottom)
        {
            tryRx = rx + shift;
            tryRy += (op.side == AgentSide::Top ? -shift_out : shift_out);
        }

        // Check door tile is within placement
        bool door_placement_ok = true;
        switch (op.side)
        {
            case AgentSide::Left:
            case AgentSide::Right:
                door_placement_ok = (doorY >= tryRy && doorY < tryRy + rh);
                break;
            case AgentSide::Top:
            case AgentSide::Bottom:
                door_placement_ok = (doorX >= tryRx && doorX < tryRx + rw);
                break;
            default:
                break;
        }
        if (!door_placement_ok)
            continue;

        // Check if the full footprint (walls + interior) is within map bounds
        if (tryRx - 1 < 0 || tryRy - 1 < 0 ||
            tryRx + rw + 1 >= MAPSIZE || tryRy + rh + 1 >= MAPSIZE)
            continue;

        // Lambda: check if a position is an existing room wall tile —
        // a solid tile that neighbours at least one non-solid tile.
        auto is_room_wall_tile = [this](int x, int y) -> bool {
            if (!TILEINMAP(x, y) || !MAPSPOT_ISSOLID(x, y))
                return false;
            if (TILEINMAP(x - 1, y) && !MAPSPOT_ISSOLID(x - 1, y)) return true;
            if (TILEINMAP(x + 1, y) && !MAPSPOT_ISSOLID(x + 1, y)) return true;
            if (TILEINMAP(x, y - 1) && !MAPSPOT_ISSOLID(x, y - 1)) return true;
            if (TILEINMAP(x, y + 1) && !MAPSPOT_ISSOLID(x, y + 1)) return true;
            return false;
        };

        // Check that no existing non-solid tiles are within the footprint
        // (excluding the door tile itself, which may be a non-solid area tile
        // belonging to the current room)
        bool collision = false;
        for (int y = tryRy - 1; y <= tryRy + rh && !collision; y++)
        {
            for (int x = tryRx - 1; x <= tryRx + rw && !collision; x++)
            {
                // Non-solid tiles (area tiles, empty) mean we'd overwrite
                // an existing room or passageway.
                if (!MAPSPOT_ISSOLID(x, y))
                {
                    collision = true;
                }
            }
        }

        // Check that inserting the new room walls wouldn't change the
        // value of any existing room wall tile.
        if (!collision)
        {
            // Helper: scan a wall segment for room-wall-tile value changes.
            auto wall_segment_ok = [&](const char *seg_name,
                                        int x0, int y0, int x1, int y1) -> bool {
                for (int y = y0; y <= y1; y++)
                    for (int x = x0; x <= x1; x++)
                    {
                        // Door tile is always allowed to change
                        if (x == doorX && y == doorY)
                        {
                            printf("AGENT applyRoomOutline: wall seg '%s' skipping door tile (%d,%d) shift_out=%d shift=%d\n",
                                   seg_name, x, y, shift_out, shift);
                            continue;
                        }
                        // When creating an open connection (no door), the
                        // entire common-wall segment is allowed to change
                        if (!op.door_needed)
                        {
                            if ((op.side == AgentSide::Left ||
                                 op.side == AgentSide::Right) && x == doorX)
                            {
                                printf("AGENT applyRoomOutline: wall seg '%s' skipping common-wall tile (%d,%d) shift_out=%d shift=%d\n",
                                       seg_name, x, y, shift_out, shift);
                                continue;
                            }
                            if ((op.side == AgentSide::Top ||
                                 op.side == AgentSide::Bottom) && y == doorY)
                            {
                                printf("AGENT applyRoomOutline: wall seg '%s' skipping common-wall tile (%d,%d) shift_out=%d shift=%d\n",
                                       seg_name, x, y, shift_out, shift);
                                continue;
                            }
                        }
                        if (TILEINMAP(x, y) && is_room_wall_tile(x, y) &&
                            MAPSPOT(x, y, 0) != wall)
                        {
                            printf("AGENT applyRoomOutline: wall seg '%s' REJECT tile (%d,%d) existing=%u new=%u shift_out=%d shift=%d\n",
                                   seg_name, x, y, MAPSPOT(x, y, 0), wall, shift_out, shift);
                            return false;
                        }
                    }
                return true;
            };

            if (!wall_segment_ok("top", tryRx - 1, tryRy - 1, tryRx + rw, tryRy - 1) ||
                !wall_segment_ok("bottom", tryRx - 1, tryRy + rh, tryRx + rw, tryRy + rh) ||
                !wall_segment_ok("left", tryRx - 1, tryRy, tryRx - 1, tryRy + rh - 1) ||
                !wall_segment_ok("right", tryRx + rw, tryRy, tryRx + rw, tryRy + rh - 1))
            {
                printf("AGENT applyRoomOutline: wall-change collision at try=(%d,%d) shift_out=%d shift=%d, rejecting\n",
                       tryRx, tryRy, shift_out, shift);
                collision = true;
            }
        }

        if (!collision)
        {
            bestRx = tryRx;
            bestRy = tryRy;
            break;
        }
    }

    if (shift_ind >= MAX_SHIFT)
    {
        printf("AGENT applyRoomOutline: could not find collision-free placement\n");
        return;
    }

    rx = bestRx;
    ry = bestRy;

    int doorOffset = verticalDoorWall ? (cy - ry) : (cx - rx);
    printf(
        "AGENT applyRoomOutline: computed pos=(%d,%d) door=(%d,%d) side=%s offset=%d (shifted "
        "%d)\n",
        rx, ry, doorX, doorY, AgentSide_Str[op.side], doorOffset, shift);

    // Top wall
    applyFillRect(AgentOpFillRect{vec2i(rx - 1, ry - 1), rw + 2, 1, 0, wall});
    // Bottom wall
    applyFillRect(AgentOpFillRect{vec2i(rx - 1, ry + rh), rw + 2, 1, 0, wall});
    // Left wall
    applyFillRect(AgentOpFillRect{vec2i(rx - 1, ry), 1, rh, 0, wall});
    // Right wall
    applyFillRect(AgentOpFillRect{vec2i(rx + rw, ry), 1, rh, 0, wall});

    // Interior: fill with area tile
    applyFillRect(AgentOpFillRect{vec2i(rx, ry), rw, rh, 0, area_tile});

    // Floor/ceiling texture for interior
    applyFillRect(AgentOpFillRect{vec2i(rx - 1, ry - 1), rw + 2, rh + 2, 2, floor_texture});

    // Door / open passage placement
    if (TILEINMAP(doorX, doorY))
    {
        if (op.door_needed)
        {
            // Place a door tile to connect the two rooms
            MAPSPOT(doorX, doorY, 0) = door.tile;
            MAPSPOT(doorX, doorY, 1) = 0; // clear actors at door
        }
        else
        {
            // Remove the common wall so the rooms connect openly.
            // Replace the entire shared wall segment with the area tile
            // from the cursor's position (the existing room).
            uint16_t connectArea = MAPSPOT(cx, cy, 0);
            if (!(connectArea >= AREATILE && connectArea <= LASTAREA))
                connectArea = area_tile;

            if (op.side == AgentSide::Left || op.side == AgentSide::Right)
            {
                // Shared wall runs vertically along x = doorX
                int wx = doorX;
                for (int wy = ry; wy < ry + rh; wy++)
                {
                    if (!TILEINMAP(wx, wy))
                        continue;
                    // Check that the tile on the cursor side is non-solid
                    int adjX = (op.side == AgentSide::Left) ? wx + 1 : wx - 1;
                    if (TILEINMAP(adjX, wy) && !MAPSPOT_ISSOLID(adjX, wy))
                    {
                        MAPSPOT(wx, wy, 0) = connectArea;
                        MAPSPOT(wx, wy, 1) = 0;
                    }
                }
            }
            else // Top or Bottom
            {
                // Shared wall runs horizontally along y = doorY
                int wy = doorY;
                for (int wx = rx; wx < rx + rw; wx++)
                {
                    if (!TILEINMAP(wx, wy))
                        continue;
                    // Check that the tile on the cursor side is non-solid
                    int adjY = (op.side == AgentSide::Top) ? wy + 1 : wy - 1;
                    if (TILEINMAP(wx, adjY) && !MAPSPOT_ISSOLID(wx, adjY))
                    {
                        MAPSPOT(wx, wy, 0) = connectArea;
                        MAPSPOT(wx, wy, 1) = 0;
                    }
                }
            }
        }

        // Ambient light for all new room tiles (walls + interior).
        for (int y = ry - 1; y <= ry + rh; y++)
        {
            for (int x = rx - 1; x <= rx + rw; x++)
            {
                if (!TILEINMAP(x, y))
                    continue;
                LIGHTSPOT(x, y).at(MapTool_LightTileComponent::Ambient).first =
                    ambientLightLevel;
            }
        }
    }
}

void MapAgent::applyLightHalo(const AgentOpLightHalo &op)
{
    printf("AGENT applyLightHalo: tileRadius=%d maxLitLevel=%u shape=%s\n",
           op.tileRadius, op.maxLitLevel, AgentLightHaloShape_Str[op.shape]);
#ifdef AGENT_DRY_RUN
    return;
#endif
    const int cx = m_cursor.v[0];
    const int cy = m_cursor.v[1];
    if (!TILEINMAP(cx, cy))
        return;

    const int tileRadius = std::max(0, op.tileRadius);
    const uint8_t maxLitLevel = static_cast<uint8_t>(std::min(15, static_cast<int>(op.maxLitLevel)));
    const uint8_t ambientLitLevel =
        static_cast<uint8_t>(LIGHTSPOT(cx, cy).at(MapTool_LightTileComponent::Ambient).first & 0x0f);

    bool roomInterior[MAPSIZE][MAPSIZE] = {};
    bool visited[MAPSIZE][MAPSIZE] = {};
    std::queue<Point2i> q;

    auto enqueueInteriorSeed = [&](int sx, int sy, uint16_t roomAreaTile) {
        if (!TILEINMAP(sx, sy) || visited[sx][sy] || MAPSPOT(sx, sy, 0) != roomAreaTile)
            return;
        visited[sx][sy] = true;
        q.push(vec2i(sx, sy));
    };

    const uint16_t roomAreaTile = MAPSPOT(cx, cy, 0);
    enqueueInteriorSeed(cx, cy, roomAreaTile);
    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};
    for (int i = 0; i < 4; i++)
        enqueueInteriorSeed(cx + dx[i], cy + dy[i], roomAreaTile);

    while (!q.empty())
    {
        const Point2i cur = q.front();
        q.pop();
        const int x = cur.v[0];
        const int y = cur.v[1];
        roomInterior[x][y] = true;

        for (int i = 0; i < 4; i++)
        {
            const int nx = x + dx[i];
            const int ny = y + dy[i];
            if (!TILEINMAP(nx, ny) || visited[nx][ny] || MAPSPOT(nx, ny, 0) != roomAreaTile)
                continue;
            visited[nx][ny] = true;
            q.push(vec2i(nx, ny));
        }
    }

    auto isRoomWallTile = [&](int x, int y) -> bool {
        if (!TILEINMAP(x, y) || !MAPSPOT_ISSOLID(x, y))
            return false;
        if (TILEINMAP(x - 1, y) && roomInterior[x - 1][y]) return true;
        if (TILEINMAP(x + 1, y) && roomInterior[x + 1][y]) return true;
        if (TILEINMAP(x, y - 1) && roomInterior[x][y - 1]) return true;
        if (TILEINMAP(x, y + 1) && roomInterior[x][y + 1]) return true;
        return false;
    };

    const int minX = std::max(0, cx - tileRadius);
    const int maxX = std::min(MAPSIZE - 1, cx + tileRadius);
    const int minY = std::max(0, cy - tileRadius);
    const int maxY = std::min(MAPSIZE - 1, cy + tileRadius);

    for (int y = minY; y <= maxY; y++)
    {
        for (int x = minX; x <= maxX; x++)
        {
            const int dx = x - cx;
            const int dy = y - cy;
            const int absDx = (dx < 0) ? -dx : dx;
            const int absDy = (dy < 0) ? -dy : dy;
            const double dist = (op.shape == AgentLightHaloShape::Square)
                                    ? static_cast<double>(std::max(absDx, absDy))
                                    : std::sqrt(static_cast<double>(dx * dx + dy * dy));
            if (dist > static_cast<double>(tileRadius))
                continue;

            if (!roomInterior[x][y] && !isRoomWallTile(x, y))
                continue;

            uint8_t lit = maxLitLevel;
            if (tileRadius > 0)
            {
                const double t = std::min(1.0, dist / static_cast<double>(tileRadius));
                const double litf =
                    static_cast<double>(maxLitLevel) +
                    (static_cast<double>(ambientLitLevel) - static_cast<double>(maxLitLevel)) * t;
                lit = static_cast<uint8_t>(std::max(0, std::min(15, static_cast<int>(litf + 0.5))));
            }
            if (lit < ambientLitLevel)
                lit = ambientLitLevel;

            auto &litComp = LIGHTSPOT(x, y).at(MapTool_LightTileComponent::Lit);
            if (lit < litComp.first)
                continue;
            litComp.first = lit;
            litComp.second = 1;
        }
    }
}

int MapAgent::applyLightScenery(const AgentOpLightScenery &op)
{
    const unsigned tilepos_area = MAPSPOT(m_cursor.v[0], m_cursor.v[1], 0) - AREATILE;
    if (tilepos_area >= NUMAREAS)
        return 0;

    int numLit = 0;
    const uint8_t ambientLightLevel =
        static_cast<uint8_t>(std::min(15, static_cast<int>(op.ambient_light_level)));

    auto has_area_neighbour = [=](int tx, int ty) {
        constexpr std::array<Point2i, 9> NEIGHPOS{
            {-1, 0, 1, 0, 0, -1, 0, 1, 1, 1, -1, -1, 1, -1, -1, 1, 0, 0}};
        for (auto neighpos : NEIGHPOS)
        {
            const auto pos = vec_add(vec2i(tx, ty), neighpos);
            if (pos.v[0] < 0 || pos.v[0] >= m_map->width || pos.v[1] < 0 ||
                pos.v[1] >= m_map->height)
            {
                continue;
            }
            const auto tile = MAPSPOT(pos.v[0], pos.v[1], 0);
            if (tile >= AREATILE && tile < AREATILE + NUMAREAS &&
                tile - AREATILE == tilepos_area)
            {
                return true;
            }
        }
        return false;
    };

    for (int y = 0; y < m_map->height; ++y)
    {
        for (int x = 0; x < m_map->width; ++x)
        {
            if (has_area_neighbour(x,y))
            {
                LIGHTSPOT(x, y).at(MapTool_LightTileComponent::Ambient).first =
                    ambientLightLevel;
            }
        }
    }

    for (int y = 0; y < m_map->height; ++y)
    {
        for (int x = 0; x < m_map->width; ++x)
        {
            const int statInfoNum = ED_ActorStatInfo(ed, MAPSPOT(x, y, 1));
            if (statInfoNum < 0)
                continue;

            const unsigned area = MAPSPOT(x, y, 0) - AREATILE;
            if (area != tilepos_area)
                continue;

            const ED_StatInfo_t *statInfo = ED_StatInfo(ed, statInfoNum);
            const ED_LightInfo_t *lightInfo =
                (statInfo != nullptr) ? ED_LightInfo(ed, statInfo->lightId) : nullptr;
            if (lightInfo == nullptr)
                continue;

            AgentOpLightHalo halo;
            halo.tileRadius = lightInfo->tileRadius;
            halo.maxLitLevel = static_cast<uint8_t>(lightInfo->maxLitLevel);
            halo.shape = static_cast<AgentLightHaloShape::e>(lightInfo->shape);

            MapAgent agent(m_map, vec2i(x, y));
            agent.applyLightHalo(halo);
            ++numLit;
        }
    }

    return numLit;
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

lwlib::Edit_ItemHandle_t MapAgent::RoomOutline_AddToEdit(AgentOpRoomOutline *ro, Edit *edit)
{
    lwlib::Edit_ItemHandle_t roomOutlineItem = edit->addItem_group("roomOutline");
    edit->addItem_enum("side", (int *)&ro->side,
                       AgentSide_Str, NULL, AgentSide_StrCount);
    edit->addItem_int("w", &ro->w);
    edit->addItem_int("h", &ro->h);
    edit->addItem_TPoint2i("sourceRoomPos", &ro->sourceRoomPos);
    edit->addItem_uchar("ambient_light_level", &ro->ambient_light_level);
    edit->addItem_bool("door_needed", &ro->door_needed);
    edit->addItem_bool("execute", &ro->execute);
    edit->navigateBack();
    return roomOutlineItem;
}

lwlib::Edit_ItemHandle_t MapAgent::LightHalo_AddToEdit(AgentOpLightHalo *lh, Edit *edit)
{
    lwlib::Edit_ItemHandle_t lightHaloItem = edit->addItem_group("lightHalo");
    edit->addItem_int("tileRadius", &lh->tileRadius);
    edit->addItem_uchar("maxLitLevel", &lh->maxLitLevel);
    edit->addItem_enum("shape", (int *)&lh->shape,
                       AgentLightHaloShape_Str, NULL, AgentLightHaloShape_StrCount);
    edit->addItem_bool("execute", &lh->execute);
    edit->navigateBack();
    return lightHaloItem;
}

lwlib::Edit_ItemHandle_t MapAgent::LightScenery_AddToEdit(AgentOpLightScenery *ls, Edit *edit)
{
    lwlib::Edit_ItemHandle_t lightSceneryItem = edit->addItem_group("lightScenery");
    edit->addItem_uchar("ambient_light_level", &ls->ambient_light_level);
    edit->addItem_bool("execute", &ls->execute);
    edit->navigateBack();
    return lightSceneryItem;
}

void MapAgent::RoomOutline_UpdateFromJson(AgentOpRoomOutline *ro_dest,
                                          const void *json_obj,
                                          const Point2i *request_source_room_pos)
{
    // Cast to JSON object and selectively update fields that are present
    const json &r = *static_cast<const json *>(json_obj);
    
    // side: only update if present in JSON
    if (hasKey(r, "side"))
    {
        std::string sideStr = std::as_const(r)["side"].get<std::string>();
        if (sideStr == "left")
            ro_dest->side = AgentSide::Left;
        else if (sideStr == "right")
            ro_dest->side = AgentSide::Right;
        else if (sideStr == "top")
            ro_dest->side = AgentSide::Top;
        else if (sideStr == "bottom")
            ro_dest->side = AgentSide::Bottom;
    }
    
    // w: only update if present in JSON and non-zero
    if (hasKey(r, "w"))
    {
        int w = intFromJson(std::as_const(r)["w"]);
        if (w > 0) ro_dest->w = w;
    }
    
    // h: only update if present in JSON and non-zero
    if (hasKey(r, "h"))
    {
        int h = intFromJson(std::as_const(r)["h"]);
        if (h > 0) ro_dest->h = h;
    }

    // ambient_light_level: only update if present in JSON
    if (hasKey(r, "ambient_light_level"))
        ro_dest->ambient_light_level = clampU8(intFromJson(std::as_const(r)["ambient_light_level"]));
    else if (hasKey(r, "ambient_light"))
        ro_dest->ambient_light_level = clampU8(intFromJson(std::as_const(r)["ambient_light"]));

    // door_needed: only update if explicitly present in JSON
    if (hasKey(r, "door_needed"))
    {
        const json &doorNeeded = std::as_const(r)["door_needed"];
        std::string dnStr = doorNeeded.get<std::string>();
        ro_dest->door_needed = (dnStr != "false" && dnStr != "0" && dnStr != "no");
    }
}

void MapAgent::LightHalo_UpdateFromJson(AgentOpLightHalo *lh_dest, const void *json_obj)
{
    const json &l = *static_cast<const json *>(json_obj);

    if (hasKey(l, "tileRadius"))
    {
        int tileRadius = intFromJson(std::as_const(l)["tileRadius"]);
        if (tileRadius >= 0)
            lh_dest->tileRadius = tileRadius;
    }
    else if (hasKey(l, "tile_radius"))
    {
        int tileRadius = intFromJson(std::as_const(l)["tile_radius"]);
        if (tileRadius >= 0)
            lh_dest->tileRadius = tileRadius;
    }

    if (hasKey(l, "maxLitLevel"))
        lh_dest->maxLitLevel = clampU8(intFromJson(std::as_const(l)["maxLitLevel"]));
    else if (hasKey(l, "max_lit_level"))
        lh_dest->maxLitLevel = clampU8(intFromJson(std::as_const(l)["max_lit_level"]));

    if (hasKey(l, "shape"))
    {
        std::string shapeStr = std::as_const(l)["shape"].get<std::string>();
        if (shapeStr == "square")
            lh_dest->shape = AgentLightHaloShape::Square;
        else if (shapeStr == "round")
            lh_dest->shape = AgentLightHaloShape::Round;
    }
}

void MapAgent::LightScenery_UpdateFromJson(AgentOpLightScenery *ls_dest,
                                           const void *json_obj)
{
    const json &l = *static_cast<const json *>(json_obj);
    if (hasKey(l, "ambient_light_level"))
    {
        ls_dest->ambient_light_level = static_cast<uint8_t>(
            std::clamp(intFromJson(std::as_const(l)["ambient_light_level"]), 0, 15));
    }
}
