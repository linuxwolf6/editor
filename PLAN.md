# PLAN: Agentic MapTool — File-Based Agent Protocol (FAP)

## Overview

Add natural-language map editing to the Wolf3D editor via a **file-based agent protocol** backed
by the Pi coding agent harness. The user types a command like *"add a room to the right of this
one"* into the editor's Edit pane, presses Ctrl+G, and the editor does the rest automatically:

1. Exports the relevant map context to a compact JSON file
2. Invokes Pi in print mode (`pi -p`) to interpret the command and generate tile operations
3. Reads back the operations JSON and applies them to the map

The user never sees Pi — it runs under the hood, invoked via subprocess. This is token-efficient
because only the region around the cursor is exported (not the full 64×64×3-plane map), and the
operations format is minimal.

**Prerequisites:** Pi must be installed (`npm install -g @earendil-works/pi-coding-agent`) and
authenticated with an API key or subscription.

---

## 1. Map Data Model (what the agent needs to know)

### Tile planes

The map is `MAPSIZE × MAPSIZE` (64×64 or 128×128). Each cell has:

| Plane | C++ field                | Meaning                                        |
|-------|--------------------------|------------------------------------------------|
| 0     | `planes[0][y*MAPSIZE+x]` | Wall/special tile (solidity, texture, doors)   |
| 1     | `planes[1][y*MAPSIZE+x]` | Actor/object (enemies, pickups, pushwalls)     |
| 2     | `floorplane[y*MAPSIZE+x]`| Floor (low byte) + ceiling (high byte) texture |

### Tile value semantics (plane 0)

| Value(s)       | Constant              | Meaning                        |
|----------------|-----------------------|--------------------------------|
| 0              | —                     | Open / empty space             |
| 1              | `LANDSCAPETILE`       | Landscape wall                 |
| 2              | `NORMALWALLTILE`      | Normal wall tile               |
| 1–89            | —                     | Solid walls (various textures) |
| 90–105          | `DOORTILE_FIRST–LAST` | Doors (even=vertical, odd=H)   |
| 106             | `AMBUSHTILE`          | Ambush marker (deaf guard)     |
| 107–145         | `AREATILE–LASTAREA`   | Area codes (floor regions)     |

Solidity test: `MAPSPOT_ISSOLID(x,y)` = plane 0 value > 0 AND < 106.

### Door tiles

`DOORTILE_FIRST` = 90, `DOORTILE_LAST` = 105. Lock level = `(tile - 90) / 2`.  
Even tile (e.g. 90) = vertical door (joins rooms horizontally).  
Odd tile (e.g. 91) = horizontal door (joins rooms vertically).

### Room definition

A **room** is a maximal contiguous region of non-solid tiles (plane 0 value ∈ `{0, AMBUSHTILE,
AREATILE..LASTAREA}`) via 4-directional connectivity, bounded by solid tiles (plane 0 ∈ `[1, 105]`)
or map edge.

---

## 2. Protocol: FAP (File-Based Agent Protocol)

### 2.1 Context file: `agent_data/agent_context.json`

Written by the editor when the user triggers an agentic command. Contains only the data the LLM
needs to interpret the command and plan operations.

```jsonc
{
  "version": 1,
  "map_size": 64,
  "cursor": { "x": 32, "y": 30 },
  "current_room": {
    // The room under the cursor, extracted by flood-fill
    "tiles": [
      // Array of [x, y, plane0_val] for each tile in the room
      [32, 30, 107], [33, 30, 107], ...
    ],
    "bounds": { "x_min": 30, "y_min": 28, "x_max": 38, "y_max": 35 },
    "doors": [
      // Doors on the perimeter of this room
      { "x": 33, "y": 28, "tile": 91, "connects_to_room_id": 2 }
    ]
  },
  "adjacent_rooms": [
    // Rooms adjacent to the current room (shared wall with door)
    {
      "id": 2,
      "direction": "north",     // relative to current room
      "shared_wall_span": { "x_min": 33, "x_max": 35, "y": 29 },
      "tiles": [ ... ],
      "bounds": { ... }
    }
  ],
  "surrounding_shell": [
    // One layer of tiles outside the current room's bounding box+1,
    // so the agent can see what's on the other side of walls
    [29, 27, 0, 0, 0, 0],  // [x, y, plane0, plane1, floor, ceil]
    ...
  ]
}
```

### 2.2 Operations file: `agent_data/agent_ops.json`

Written by the LLM, read and cleared by the editor.

```jsonc
{
  "version": 1,
  "ops": [
    // --- Place a single tile ---
    { "set": { "x": 40, "y": 30, "plane": 0, "val": 1 } },

    // --- Fill a rectangular region with one tile value ---
    { "fill_rect": { "x": 40, "y": 28, "w": 6, "h": 8, "plane": 0, "val": 1 } },

    // --- Fill a rectangular region but leave the center open (room outline) ---
    { "room_outline": {
        "x": 40, "y": 28, "w": 6, "h": 8,
        "wall_tile": 1,           // plane 0 value for walls
        "floor_tile": 107,        // plane 0 for interior, or 0 to leave as-is
        "floor_texture": 0x2828,  // floorplane value (floor byte | ceil byte << 8)
        "door": {
          "side": "left",         // left|right|top|bottom — which wall gets the door
          "offset": 3,            // tiles from top-left of that wall (0-based)
          "tile": 90              // door tile (90=vertical, 91=horizontal)
        }
    }},

    // --- Fill an irregular polygon (list of [x,y] vertices) ---
    { "fill_poly": {
        "verts": [[40,28], [46,28], [46,30], [42,30], [42,36], [40,36]],
        "plane": 0,
        "val": 1
    }},

    // --- Flood-fill from a seed point ---
    { "flood_fill": { "x": 41, "y": 29, "plane": 0, "val": 108 } },

    // --- Place a door connecting two cells ---
    { "door": { "x": 39, "y": 30, "tile": 90 } },

    // --- Set floor/ceiling for a region ---
    { "floorceil": { "x": 40, "y": 28, "w": 5, "h": 7, "floor": 40, "ceil": 40 } }
  ]
}
```

### 2.3 Prompt construction & Pi invocation

The editor assembles the prompt and invokes Pi in print mode as a subprocess. The context JSON
file is included via Pi's `@file` syntax to keep the command line manageable:

```bash
pi -p --no-session -a \
  @agent_data/agent_context.json \
  "User wants to: {user_command}

Write tile operations to agent_data/agent_ops.json using the write tool.
JSON format: {\"version\":1,\"ops\":[...]}

Available ops:
- set: {x,y,plane,val}
- fill_rect: {x,y,w,h,plane,val}
- room_outline: {x,y,w,h,wall_tile,floor_texture,door:{side,offset,tile}}
- door: {x,y,tile}
- floorceil: {x,y,w,h,floor,ceil}
- flood_fill: {x,y,plane,val}

Map tile values: 0=empty, 1-89=solid wall, 90-105=door (even=vertical, odd=horizontal),
106=ambush, 107-145=area floor. Doors: 90=vertical unlocked, 91=horizontal unlocked.

Do NOT print the JSON. Only write agent_data/agent_ops.json. Do not explain your plan."
```

**Why Pi print mode?**
- `--no-session`: ephemeral — doesn't create session files or clutter `~/.pi/agent/sessions/`
- `-a` (--approve): auto-trusts the project so Pi doesn't prompt for trust
- Pi's `write` tool is used to output the ops file; the editor reads it after the subprocess exits
- The subprocess blocks until Pi finishes, so no polling or file-watching needed

---

## 3. C++ Implementation Plan

### 3.1 New files

| File                  | Purpose                                                    |
|-----------------------|------------------------------------------------------------|
| `lw_agent.h`          | `MapAgent` class declaration, operation structs            |
| `lw_agent.cpp`        | Implementation: context export, ops parsing, apply         |
| `agent_data/agent_prompt.md`| Prompt template (optional, could be inlined)               |

### 3.2 `MapAgent` class (`lw_agent.h` / `lw_agent.cpp`)

```cpp
namespace lwlib {

// --- Operation types (mirrors JSON schema) ---

struct AgentOpSet {
    Point2i pos;
    int plane;      // 0, 1, or 2
    uint16_t val;
};

struct AgentOpFillRect {
    Point2i pos;
    int w, h;
    int plane;
    uint16_t val;
};

struct AgentOpRoomOutline {
    Point2i pos;    // top-left of room interior
    int w, h;       // interior dimensions
    uint16_t wall_tile;
    uint16_t floor_texture;  // combined floor+ceiling
    struct Door { std::string side; int offset; uint16_t tile; };
    std::optional<Door> door;
};

struct AgentOpFloodFill {
    Point2i seed;
    int plane;
    uint16_t val;
};

struct AgentOpDoor {
    Point2i pos;
    uint16_t tile;
};

struct AgentOpFloorCeil {
    Point2i pos;
    int w, h;
    uint8_t floor_tex;
    uint8_t ceil_tex;
};

using AgentOp = std::variant<AgentOpSet, AgentOpFillRect, AgentOpRoomOutline,
                              AgentOpFloodFill, AgentOpDoor, AgentOpFloorCeil>;

struct AgentOpsFile {
    int version;
    std::vector<AgentOp> ops;
};

// --- Context types ---

struct RoomInfo {
    int id;
    std::vector<Point2i> tiles;     // all tile positions
    std::vector<Point2i> perimeter;  // solid tiles bordering this room
    Box2i bounds;
    std::vector<AgentOpDoor> doors;  // doors on perimeter
};

struct AgentContext {
    int map_size;
    Point2i cursor;
    RoomInfo current_room;
    std::vector<RoomInfo> adjacent_rooms;
    // surrounding_shell: tiles in bounds.expand(1) not in current_room
    std::vector<std::tuple<Point2i, uint16_t, uint16_t, uint16_t, uint16_t>> shell;
};

class MapAgent {
public:
    MapAgent(MapTool_Map_t *map, Point2i cursor_pos);

    // --- Context export ---
    AgentContext buildContext();
    bool exportContext(const std::string &path);   // writes JSON

    // --- Operations import & apply ---
    static AgentOpsFile parseOpsFile(const std::string &path);
    bool applyOps(const AgentOpsFile &ops);

private:
    MapTool_Map_t *m_map;
    Point2i m_cursor;

    // Flood-fill to find room boundaries
    RoomInfo extractRoom(Point2i seed);
    std::vector<RoomInfo> findAdjacentRooms(const RoomInfo &room);
};

// JSON serialization (using nlohmann::json, already a dependency)
void to_json(nlohmann::json &j, const AgentContext &c);
void from_json(const nlohmann::json &j, AgentOpsFile &ops);

} // namespace lwlib
```

### 3.3 Key algorithms

#### Room extraction (flood-fill)
```
Input: seed point (cursor)
Output: RoomInfo with all tiles, perimeter, bounds, doors

1. If seed is solid, return empty room.
2. BFS/DFS from seed, 4-directional.
   - A tile is "in room" if !MAPSPOT_ISSOLID (plane 0 is 0, AMBUSHTILE, or area code).
   - Add to tiles list.
3. For each tile in room, check 4 neighbors:
   - If neighbor is solid (1..89): add to perimeter set.
   - If neighbor is door (90..105): record as door.
4. Compute bounds: min/max x,y of all room tiles.
```

#### Room outline placement (agent op → tiles)
```
Input: top-left (x,y), interior w, interior h, wall_tile, floor_texture, optional door
Output: modified map tiles

1. Draw top wall:    fill_rect(x-1, y-1, w+2, 1, plane=0, wall_tile)
2. Draw bottom wall: fill_rect(x-1, y+h, w+2, 1, plane=0, wall_tile)
3. Draw left wall:   fill_rect(x-1, y,   1, h,   plane=0, wall_tile)
4. Draw right wall:  fill_rect(x+w, y,   1, h,   plane=0, wall_tile)
5. Set interior:     fill_rect(x, y, w, h, plane=0, 0) or area_code
6. Set floor/ceiling: fill_rect(x, y, w, h, floorplane, floor_texture)
7. If door specified:
   - Compute door position based on side + offset
   - set(door_x, door_y, plane=0, door_tile)
   - set(door_x, door_y, plane=1, 0)  // clear actors at door
```

#### Door orientation logic

```
Given: two rooms connected horizontally (shared vertical wall)
  → use vertical door tile (even: 90, 92, ...)
  Door axis: tiles on left/right wall of one room = vertical door

Given: two rooms connected vertically (shared horizontal wall)
  → use horizontal door tile (odd: 91, 93, ...)
  Door axis: tiles on top/bottom wall = horizontal door

For unlocked door: tile 90 (vertical) or 91 (horizontal).
```

### 3.4 Editor integration points

In `MapTool` (`lw_maptool.h` / `lw_maptool.cpp`):

1. **New Edit pane fields**: Add two items to the MapTool Edit pane (via `map_UpdateEdit`):
   ```cpp
   // Editable text field where the user types the natural-language command
   edit->addItem_string("agentCommand", m_agentCommandBuffer, sizeof(m_agentCommandBuffer));
   // Read-only status field showing progress / result
   edit->addItem_string("agentStatus", m_agentStatusBuffer, sizeof(m_agentStatusBuffer));
   setItemFlags("agentStatus", Edit_ItemFlag::ReadOnly);
   ```
   The user navigates to `agentCommand` in the Edit pane, types a command like
   `add a room to the right of this one`, then presses Ctrl+G.

2. **New member**: `MapAgent *m_agent` (or `std::unique_ptr<MapAgent>`)

3. **New command**: `agentExecute` — bound to Ctrl+G in `MapTool_CommandSet_t`:
   ```cpp
   Command *agentExecute;
   ```

4. **Agent cycle** — fully automated, invoked on Ctrl+G keypress:
   ```cpp
   void MapTool::agentExecute() {
       MapAgent agent(&priv.maps[priv.mapIndex], priv.tilePos);

       auto agentDir = priv.nonPodData->programDataPath / "agent_data";
       std::filesystem::create_directories(agentDir);

       // 1. Export context to agent_data/agent_context.json
       auto ctxPath = agentDir / "agent_context.json";
       agent.exportContext(ctxPath.string());

       // 2. Build the pi command line
       auto opsPath = agentDir / "agent_ops.json";
       std::string cmd = "pi -p --no-session -a @" + ctxPath.string()
           + " \"User wants to: " + m_agentCommandBuffer + "\n"
           + "Write tile operations to " + opsPath.string() + " using the write tool.\n"
           + "JSON format: {\\\"version\\\":1,\\\"ops\\\":[...]}\n"
           + "... (ops reference) ...\n"
           + "Do NOT print the JSON. Only write the file. Do not explain your plan.\"";

       // 3. Run Pi subprocess (blocks until complete)
       snprintf(m_agentStatusBuffer, sizeof(m_agentStatusBuffer),
                "Running agent...");
       int rc = system(cmd.c_str());

       // 4. Parse and apply operations
       if (std::filesystem::exists(opsPath)) {
           auto ops = MapAgent::parseOpsFile(opsPath.string());
           agent.applyOps(ops);
           std::filesystem::remove(opsPath);
           snprintf(m_agentStatusBuffer, sizeof(m_agentStatusBuffer),
                    "OK (%zu ops applied)", ops.ops.size());
       } else {
           snprintf(m_agentStatusBuffer, sizeof(m_agentStatusBuffer),
                    "Error: no ops file (rc=%d)", rc);
       }

       // 5. Cleanup context file
       std::filesystem::remove(ctxPath);
   }
   ```

5. **Run on background thread** (Phase 5 enhancement): The `system()` call blocks the UI.
   Move the Pi invocation to a `std::thread` (or use `popen` + poll in the update loop)
   so the editor stays responsive and a "Cancel" option can be offered.

6. **New buffers** in `MapTool` priv:
   ```cpp
   char m_agentCommandBuffer[256];   // user-editable command string
   char m_agentStatusBuffer[128];    // read-only status display
   ```

### 3.5 Command pipeline flow (fully automated)

```
User types command in Edit pane text field:
  "add a room to the right of this one"
       │
       ▼
User presses Ctrl+G
       │
       ▼
Editor exports context  →  agent_data/agent_context.json
Editor builds pi command line with @file + instructions
Editor invokes:  pi -p --no-session -a @agent_context.json "...instructions..."
       │
       ▼
  ┌─────────────────────────────────────────────┐
  │ Pi runs (subprocess, blocks until complete)  │
  │                                              │
  │  1. Reads agent_context.json (via @file)     │
  │  2. Interprets the user command              │
  │  3. Plans tile operations                    │
  │  4. Writes agent_data/agent_ops.json (write) │
  │  5. Exits                                    │
  └─────────────────────────────────────────────┘
       │
       ▼
Editor reads agent_ops.json
Editor applies operations to map
Editor cleans up temp files
       │
       ▼
Map updated in editor view
Status field shows: "OK (4 ops applied)"
```

---

## 4. Token Efficiency Measures

| Measure                          | Effect                                                      |
|----------------------------------|-------------------------------------------------------------|
| Context only exports cursor room + 1-tile shell, not full map | Typical room is ~20-80 tiles vs 4096+ tiles for full map |
| Tile list uses run-length encoding for compactness           | Reduces JSON size ~3-5× for rectangular rooms             |
| Shell only includes non-empty tiles                          | Most tiles outside rooms are walls; omit them             |
| Operations use compact JSON keys (single letters optional)   | `{"s":[40,30,0,1]}` instead of `{"set":{"x":40,...}}`     |
| Prompt is fixed text with minimal tile-value reference       | ~200 tokens fixed overhead                                |

### RLE tile encoding (proposed)

Instead of `[[30,28,107],[31,28,107],...]`:
```
"rle": "30,28:5x1=107; 30,29:5x1=107; ..."
```
This compresses rectangular rooms to ~1 entry per row.

---

## 5. Implementation Order

### Phase 1: Core data structures & room extraction
- [ ] `lw_agent.h`: structs for `AgentContext`, `RoomInfo`, operation types
- [ ] `lw_agent.cpp`: `extractRoom()` flood-fill
- [ ] `lw_agent.cpp`: `findAdjacentRooms()`
- [ ] JSON serialization for `AgentContext` (using nlohmann::json)

### Phase 2: Operation application
- [ ] `lw_agent.cpp`: `applyOps()` dispatcher
- [ ] Implement each op: `set`, `fill_rect`, `room_outline`, `door`, `floorceil`, `flood_fill`

### Phase 3: Editor integration
- [ ] Add `MapAgent` member to `MapTool`
- [ ] Add `agentExecute` command + keybinding
- [ ] Context export on keypress
- [ ] Ops file import + apply
- [ ] File watcher for auto-apply

### Phase 4: Prompt & LLM workflow
- [ ] Create prompt template
- [ ] Test with Pi: export context → issue command → apply ops
- [ ] Tune prompt for reliability

### Phase 5: Non-blocking execution
- [ ] Run the Pi subprocess without blocking the UI (e.g., `popen` + poll in the update loop, or `std::thread`)

---

## 6. Example: "add a room to the right of this one"

**Input state**: Cursor in a 5×3 room at (30,28)–(34,30), wall texture 1 (landscape), floor 0x2828.

**agent_context.json** (excerpt):
```json
{
  "version": 1,
  "map_size": 64,
  "cursor": { "x": 32, "y": 29 },
  "current_room": {
    "id": 1,
    "tiles_rle": "30,28:5x1=107; 30,29:5x1=107; 30,28:5x1=107",
    "bounds": { "x_min": 30, "y_min": 28, "x_max": 34, "y_max": 30 },
    "doors": []
  },
  "adjacent_rooms": [],
  "surrounding_shell": [
    [30, 27, 1, 0, 0, 0], [31, 27, 1, 0, 0, 0], ...
  ]
}
```

**LLM reasoning** (Pi or other):
- Current room is 5×3, bounds (30,28)–(34,30)
- "To the right" → new room's left wall at x=36 (1-tile gap for shared wall at x=35)
- Same dimensions: 5×3 interior
- New room bounds: (36,28)–(40,30)
- Need: 4 walls, open interior, same floor, vertical door at shared wall center

**agent_ops.json**:
```json
{
  "version": 1,
  "ops": [
    { "room_outline": {
        "x": 36, "y": 28, "w": 5, "h": 3,
        "wall_tile": 1,
        "floor_texture": 10280,
        "door": { "side": "left", "offset": 1, "tile": 90 }
    }},
    { "door": { "x": 35, "y": 29, "tile": 90 } }
  ]
}
```

The `room_outline` creates: left wall at x=35 (which overlaps existing right wall of room 1 →
door replaces it), interior at x=36-40, right wall at x=41, top/bottom walls at y=27/31.

**Result**: Two rooms connected by a vertical door at (35,29).

---

## 7. Open Questions & Decisions

1. **Blocking vs non-blocking Pi invocation**: The initial implementation uses `system()` which
   blocks the editor UI while Pi runs (typically 3–10 seconds). **Decision**: start with
   blocking; Phase 5 adds background-thread execution so the editor stays responsive.

2. **Where to store agent files**: `agent_data/` subdirectory in the program data path.
   Files are temporary, cleaned up after each operation, and not version-controlled.

3. **Prompt location**: Embedded as a C-string constant in `lw_agent.cpp`. No external prompt
   file needed. The user only sees the command they typed; the full prompt is assembled
   programmatically.

4. **Undo**: Wrap all agent ops in a single undo transaction using the existing yank/paste undo
   mechanism (`MapTool_Yank_t` tile box capture before + after). This is Phase 5.

5. **Pi dependency**: The editor requires Pi to be installed and authenticated. If `pi` is not
   on PATH, the editor shows an error in the status field. A future enhancement could add a
   fallback to calling an LLM API directly via libcurl.

6. **Pi authentication**: Pi uses its own credential store (`~/.pi/agent/auth.json` or env vars).
   The editor doesn't manage API keys — the user sets up Pi once and the editor shells out to it.

---

## 8. File Manifest (all changes)

| File                      | Action  | Purpose                                      |
|---------------------------|---------|----------------------------------------------|
| `lw_agent.h`              | **New** | Agent class declaration, operation structs   |
| `lw_agent.cpp`            | **New** | Context export, ops parsing, apply           |
| `lw_maptool.h`            | Modify  | Add `MapAgent` member, agent cmd buffers, `agentExecute` cmd |
| `lw_maptool.cpp`          | Modify  | Wire agent into Edit pane, MapTool update/draw loop          |
| `Makefile`                | Modify  | Add `lw_agent.o` to build                                    |
