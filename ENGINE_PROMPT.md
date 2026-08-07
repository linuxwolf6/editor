# AgentOpEnginePrompt Implementation Plan

## Overview

Add a new agentic command `AgentOpEnginePrompt` that functions like `AgentOpSceneryBlocking`
but is more general-purpose. It allows the user to provide an arbitrary prompt to a Pi agent
session, preambled by the editor with contextual information about which files and actors
are relevant.

## Trigger

When the `agentCommand` string field in the Edit pane contains **exactly** one of:
- `"for this actor"`
- `"for these actors"`

...pressing the `agentCommandEdit` command activates the `enginePrompt` field group
(instead of launching the normal agent ops flow).

## Edit Pane Fields

Under `mapTool > agent > enginePrompt`:
- `prompt` — string (editable, buffer ~1024 chars) — the user's prompt
- `execute` — bool — when toggled on, launches the Pi session

## Data Model

### lw_agent.h changes

```cpp
struct AgentOpEnginePrompt
{
    bool execute = false;
};
```

Added to `AgentOp` variant as `AgentOpEnginePrompt`.

Added in parseOp: `"engine_prompt"` key handled, produces `AgentOpEnginePrompt{false}`.

### lw_maptool.cpp NonPodData additions

```cpp
AgentOpEnginePrompt enginePrompt;
char enginePromptBuffer[1024];
```

### lw_maptool.h additions

New command: `Command *enginePromptExecute` — maps to a keybinding that launches the Pi session.

## Execution Flow

1. User types `"for this actor"` or `"for these actors"` in the `agentCommand` field
2. User presses Enter / agentCommandEdit command
3. `updateFrame` detects the exact match, activates Edit pane, navigates to `enginePrompt` group
4. User fills in the `prompt` field with their request
5. User toggles `execute` on (or presses the enginePromptExecute command)
6. Editor constructs a preamble:
   ```
   You are editing a Wolfenstein 3D level.
   
   The file games/legacy_newedition/editstate.wle has most data relating to
   static scenery, enemies and actors.
   
   Affected actor IDs: [list of IDs]
   ```
7. The preamble is prepended to the user's prompt
8. A Pi session is launched (with `--session-dir` and `--session-id "editor-engine-prompt"`)
9. The prompt file is written and Pi runs with `@" + promptPath`

### Actor ID Collection

- **"for this actor"**: single actor at the tile cursor position
  - Read `MAPSPOT(cx, cy, 1)` to get the actor value
  - If non-zero, add to the list
  
- **"for these actors"**: all actors within the active selection box
  - Check if `priv.yank.tileBoxForming == false` and yank mode is TileBox
  - Iterate the box, collect all unique non-zero `MAPSPOT(x, y, 1)` values
  - Or if no selection box is active, fall back to cursor actor with a warning

## Detailed Implementation Steps

### Step 1: lw_agent.h
- Add `struct AgentOpEnginePrompt { bool execute = false; };`
- Add `AgentOpEnginePrompt` to `AgentOp` variant
- Declare `static Edit_ItemHandle_t EnginePrompt_AddToEdit(...)` in `MapAgent`

### Step 2: lw_agent.cpp
- Add `engine_prompt` to `opKeys` array
- Add parsing case in `parseOp` for `engine_prompt`
- Add skip case in `applyOps` visitor for `AgentOpEnginePrompt`
- Add `EnginePrompt_AddToEdit` implementation
- Add `buildEnginePromptPreamble` static method

### Step 3: lw_maptool.h
- Add `Command *enginePromptExecute` to `MapTool_CommandSet_t`
- Add `void agentRunEnginePrompt()` private method
- Add `void agentEnginePromptEdit()` private method

### Step 4: lw_maptool.cpp — NonPodData
- Add `AgentOpEnginePrompt enginePrompt`
- Add `char enginePromptBuffer[1024]`

### Step 5: lw_maptool.cpp — Constructor
- Initialize `enginePromptBuffer` to empty
- Create and register `enginePromptExecute` command

### Step 6: lw_maptool.cpp — updateEdit
- Add `enginePrompt` group under `agent`:
  - `prompt` string field
  - `execute` bool field

### Step 7: lw_maptool.cpp — updateFrame
- Modify `agentCommandEdit` handler: if agentCommand matches trigger phrases,
  activate enginePrompt group and navigate to it instead of beginning string edit
- Add check for `enginePrompt.execute` → call `agentRunEnginePrompt()`
- Add check for `enginePromptExecute` command → call `agentRunEnginePrompt()`

### Step 8: lw_maptool.cpp — agentRunEnginePrompt
- Verify no other Pi session is running
- Collect actor IDs based on cursor or selection box
- Build preamble
- Write prompt file
- Launch Pi session thread

### Step 9: lw_maptool.cpp — agentFinish
- Handle engine prompt session completion in appropriate path
