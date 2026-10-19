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
#include <variant>
#include <vector>

#include "lw_vec.h"

namespace lwlib
{

// Forward-declare types (full definitions in other headers)
class Edit;
struct MapTool_Map_s;
struct Edit_Item_s;
typedef struct Edit_Item_s *Edit_ItemHandle_t;

// --- Operation types (mirrors JSON schema in agent_ops.json) ---

namespace AgentSide
{
enum e
{
    Left,
    Right,
    Top,
    Bottom,
    Max,
};
}

lwlib_EnumStrExtern(AgentSide);

namespace AgentLightHaloShape
{
enum e
{
    Round,
    Square,
    Max,
};
}

lwlib_EnumStrExtern(AgentLightHaloShape);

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
    // No pos — the editor computes placement automatically.
    // side tells which direction from the cursor to place the room.
    AgentSide::e side = AgentSide::Left;
    int w = 4, h = 4;    // interior dimensions
    Point2i sourceRoomPos = vec2i(-1, -1); // style source room position for wall/floor defaults
    uint16_t wall_tile = 0;
    uint16_t area_tile = 107;    // tile value for interior floor (AREATILE..AREATILE+NUMAREAS-1, i.e. 107..145)
    uint16_t floor_texture = 0; // combined floor+ceiling (low byte = floor, high byte = ceiling)
    uint8_t ambient_light_level = 4;
    bool execute = false;
    bool door_needed = true; // whether to insert a door when executing the operation
    struct Door
    {
        uint16_t tile;       // door tile value (e.g. 90 = vertical, 91 = horizontal)
    };
    std::optional<Door> door;
};

struct AgentOpLightHalo
{
    int tileRadius = 4;
    uint8_t maxLitLevel = 15;
    AgentLightHaloShape::e shape = AgentLightHaloShape::Round;
    bool execute = false;
};

struct AgentOpLightScenery
{
    uint8_t ambient_light_level = 4;
    bool execute = false;
};

struct AgentOpSceneryBlocking
{
    int statInfoId = -1;
    int type = 0;
    bool execute = false;
};

struct AgentOpEnginePrompt
{
    bool execute = false;
    char prompt[1024] = {};
    char model[128] = "moonshotai/kimi-k3";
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

using AgentOp = std::variant<AgentOpSet, AgentOpFillRect, AgentOpRoomOutline, AgentOpLightHalo,
                              AgentOpLightScenery, AgentOpSceneryBlocking, AgentOpEnginePrompt,
                              AgentOpFloodFill, AgentOpDoor, AgentOpFloorCeil>;

struct AgentOpsFile
{
    int version;
    std::vector<AgentOp> ops;
};

// --- Context types ---

// Minimal context — the agent no longer needs room detection or cursor position.
// The editor handles all placement decisions internally.
struct AgentContext
{
    int version;
};

/**
 * MapAgent - exports map context for an LLM agent and applies the
 * resulting tile operations back to the map.
 */
class MapAgent
{
public:
    MapAgent(struct MapTool_Map_s *map, Point2i cursor_pos);

    // --- Context export ---
    AgentContext buildContext();
    bool exportContext(const std::string &path); // writes JSON

    // --- Operations import & apply ---
    static AgentOpsFile parseOpsFile(const std::string &path);
    bool applyOps(const AgentOpsFile &ops);

    // Per-op applicators (public so editor can invoke individual ops directly)
    void applyRoomOutline(const AgentOpRoomOutline &op);
    void applyLightHalo(const AgentOpLightHalo &op);
    int applyLightScenery(const AgentOpLightScenery &op);

    // --- Edit panel helpers ---
    static lwlib::Edit_ItemHandle_t RoomOutline_AddToEdit(AgentOpRoomOutline *ro, Edit *edit);
    static lwlib::Edit_ItemHandle_t LightHalo_AddToEdit(AgentOpLightHalo *lh, Edit *edit);
    static lwlib::Edit_ItemHandle_t LightScenery_AddToEdit(AgentOpLightScenery *ls, Edit *edit);
    
    // Update room outline struct selectively based on which fields are present in JSON.
    // This allows partial updates where only specified fields change.
    // Requires: JSON is an object containing room_outline fields (e.g. {"side": "...", "w": "..."})
    static void RoomOutline_UpdateFromJson(AgentOpRoomOutline *ro_dest,
                                           const void *json_obj,
                                           const Point2i *request_source_room_pos = nullptr);
    static void LightHalo_UpdateFromJson(AgentOpLightHalo *lh_dest, const void *json_obj);
    static void LightScenery_UpdateFromJson(AgentOpLightScenery *ls_dest,
                                            const void *json_obj);

    // --- Engine prompt preamble ---
    static std::string buildEnginePromptPreamble(const std::vector<int> &actorIds);

    // --- Prompt construction ---
    static std::string buildPromptSuffix(const std::string &userCommand,
                                         const std::string &opsFilePath);

private:
    struct MapTool_Map_s *m_map;
    Point2i m_cursor;

    // Per-op applicators
    void applySet(const AgentOpSet &op);
    void applyFillRect(const AgentOpFillRect &op);
    void applyFloodFill(const AgentOpFloodFill &op);
    void applyDoor(const AgentOpDoor &op);
    void applyFloorCeil(const AgentOpFloorCeil &op);
};

} // namespace lwlib

#endif
