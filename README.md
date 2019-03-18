# editor
Wolfenstein 3D map editor using OpenGL

## Table of contents

- [Sample Screens](#sample-screens)
  * [Editor view sample](#editor-view-sample)
  * [Menu overlay sample](#menu-overlay-sample)
  * [Picker sample](#picker-sample)
- [Key Overview](#key-overview)
  * [Tile editing](#tile-editing)
  * [Rectangular selection of tiles](#rectangular-selection-of-tiles)
  * [View control](#view-control)
  * [Map operations](#map-operations)
  * [Searching for tiles and paths](#searching-for-tiles-and-paths)
  * [Accessing the picker](#accessing-the-picker)
    + [Picker keys](#picker-keys)
  * [Accessing the menu overlay](#accessing-the-menu-overlay)
    + [Menu keys](#menu-keys)

# Sample Screens

## Editor view sample

In this screen the user may pan the camera around the level, manipulate tiles and insert actors.

![Editor View](editor1.png)

## Menu overlay sample

The menu overlay system allows the user to do advanced hacks to a level.

![Menu Overlay](editor2.png)

## Picker sample

The picker allows the user to visually choose walls, enemies, bonuses, and other items for inserting into a level.

![Picker](editor3.png)

# Key Overview

| Key                         | Event    | Action                        |
| --------------------------- | -------- | ----------------------------- |
| c                           | Press    | `yankTile`                    |
| space                       | Hold     | `pasteTile`                   |
| f                           | Press    | `flipXyTileBox`               |
| =                           | Press    | `zoomIn`                      |
| -                           | Press    | `zoomOut`                     |
| t                           | Press    | `toggleCeilingMode`           |
| p                           | Press    | `pushWall`                    |
| a                           | Press    | `ambush`                      |
| g                           | Press    | `toggleGrid`                  |
| ctrl-s                      | Press    | `saveMaps`                    |
| ctrl-l                      | Press    | `loadMaps`                    |
| tab                         | Press    | `picker`                      |
| ;                           | Press    | `menu`                        |
| d                           | Hold     | `removeTile`                  |
| n                           | Press    | `nextDir`                     |
| shift-n                     | Press    | `nextSkill`                   |
| x                           | Press    | `cutTile`                     |
| b                           | Press    | `tileBox`                     |
| shift-.                     | Press    | `nextMap`                     |
| shift-,                     | Press    | `prevMap`                     |
| left-arrow                  | Hold     | `moveViewLeft`                |
| right-arrow                 | Hold     | `moveViewRight`               |
| up-arrow                    | Hold     | `moveViewUp`                  |
| down-arrow                  | Hold     | `moveViewDown`                |
| shift-left-arrow            | Hold     | `shiftTileLeft`               |
| shift-right-arrow           | Hold     | `shiftTileRight`              |
| shift-up-arrow              | Hold     | `shiftTileUp`                 |
| shift-down-arrow            | Hold     | `shiftTileDown`               |
| shift                       | Hold     | `panView`                     |
| shift-1                     | Press    | `seekActor1`                  |
| shift-2                     | Press    | `seekActor2`                  |
| shift-3                     | Press    | `seekActor3`                  |
| shift-s                     | Press    | `pfStart`                     |
| shift-e                     | Press    | `pfEnd`                       |

| Mouse                       | Event    | Action                        |
| --------------------------- | -------- | ----------------------------- |
| Right Button                | Hold     | `yankTile`                    |
| Left Button                 | Hold     | `pasteTile`                   |
| Motion                      | N/A      | `moveTileCursor`              |

## Tile editing

| Key                         | Action                        |
| --------------------------- | ----------------------------- |
| c                           | `yankTile`                    |
| space                       | `pasteTile`                   |
| d                           | `removeTile`                  |
| p                           | `pushWall`                    |
| n                           | `nextDir`                     |
| shift-n                     | `nextSkill`                   |
| x                           | `cutTile`                     |
| shift-left-arrow            | `shiftTileLeft`               |
| shift-right-arrow           | `shiftTileRight`              |
| shift-up-arrow              | `shiftTileUp`                 |
| shift-down-arrow            | `shiftTileDown`               |

| Mouse                       | Action                        |
| --------------------------- | ----------------------------- |
| Right Button                | `yankTile`                    |
| Left Button                 | `pasteTile`                   |

- Use **yankTile** to copy the current tile into a buffer
   - **yankTile** can copy a tile from any map plane
      - plane 0: walls
      - plane 1: actors
      - plane 2: floors and ceilings
   - **yankTile** should be used in conjunction with **tileBox** to copy all 3 map planes at once
- Use **pasteTile** to insert the buffer tile into the current tile
   - **pasteTile** may be held down while moving the view (e.g., moveViewLeft) to fill a span of tiles with the buffer tile
- Use **removeTile** to delete the current tile
   - **removeTile** can delete a wall or actor, whichever is sitting on the tile cursor
- Use **pushWall** to insert a push wall actor on a wall tile
- Use **nextDir** to rotate the enemy actor standing on the tile cursor by 90 degrees
- Use **nextSkill** to increase the spawn difficulty of the enemy actor standing on the tile cursor
   - The spawn difficulty will wrap around to baby mode after increasing beyond the hardest skill
- Use **cutTile** to delete the current tile and store it into a buffer
   - Use **pasteTile** subsequently to insert the buffer tile into the current tile
- Use **shiftTileLeft**, **shiftTileRight**, and so on, to relocate an existing actor tile into an adjacent tile

## Rectangular selection of tiles

| Key                         | Action                        |
| --------------------------- | ----------------------------- |
| b                           | `tileBox`                     |
| f                           | `flipXyTileBox`               |

- Use **tileBox** to form a rectangular region of tiles
   - While forming the region, use **yankTile** to copy the region into a buffer
   - Use **pasteTile** to insert a copy of the region at the current tile location
- Use **flipXyTileBox** to flip the copied region along the x- and y-axis
   - Useful for rotating a room by 90 degrees
- Use **picker** (tab) to cancel the effect of `tileBox` and return to editing individual tiles

## View control

| Key                         | Action                        |
| --------------------------- | ----------------------------- |
| =                           | `zoomIn`                      |
| -                           | `zoomOut`                     |
| left-arrow                  | `moveViewLeft`                |
| right-arrow                 | `moveViewRight`               |
| up-arrow                    | `moveViewUp`                  |
| down-arrow                  | `moveViewDown`                |
| shift                       | `panView`                     |
| t                           | `toggleCeilingMode`           |

| Mouse                       | Action                        |
| --------------------------- | ----------------------------- |
| Motion                      | `moveTileCursor`              |

- Use **zoomIn** or **zoomOut** to view a smaller or larger region of the map, respectively
- Use **moveViewLeft**, **moveViewRight**, and so on, to pan the view in a chosen direction
   - The tile cursor will pan in the same direction as the view
- Use the mouse (**moveTileCursor**) to move the tile cursor within the view
- The view can be panned by holding shift and moving the mouse (**panView** + **moveTileCursor**)
- Use **toggleCeilingMode** to change the view to display floor or ceiling textures

## Map operations

| Key                         | Action                        |
| --------------------------- | ----------------------------- |
| ctrl-s                      | `saveMaps`                    |
| ctrl-l                      | `loadMaps`                    |
| shift-.                     | `nextMap`                     |
| shift-,                     | `prevMap`                     |

- Use **saveMaps** to save all maps back to disk
   - A new maphead.sod will be written
   - A new gamemaps.sod will be written
- Use **loadMaps** to load all maps from the disk for editing
   - maphead.sod will be loaded
   - gamemaps.sod will be loaded
- Use **nextMap** and **prevMap** to cycle the active map being edited
   - Tiles may be transferred between maps via the commands in [Tile editing](#tile-editing)

## Searching for tiles and paths

| Key                         | Action                        |
| --------------------------- | ----------------------------- |
| shift-1                     | `seekActor1`                  |
| shift-2                     | `seekActor2`                  |
| shift-3                     | `seekActor3`                  |
| shift-s                     | `pfStart`                     |
| shift-e                     | `pfEnd`                       |

- Use **seekActor1**, **seekActor2** or **seekActor3** to move the tile cursor onto a tile carrying a specific actor (e.g., gold key)
   - **seekActor1** is bound to the gold key
   - **seekActor2** is bound to the silver key
   - **seekActor3** is unbound
- Use **pfStart** and **pfEnd** to find the shortest path connecting two tiles in the map
   - Use **pfStart** to set the start tile
   - Use **pfEnd** to set the end tile
   - **pfEnd** will reveal the map flow, taking keys and locked doors into account

## Accessing the picker

| Key                         | Action                        |
| --------------------------- | ----------------------------- |
| tab                         | `picker`                      |

- Use **picker** to jump into the picker tool

### Picker keys

The mapper selects an item to be inserted into a level using the picker tool.

| Key                         | Action                        |
| --------------------------- | ----------------------------- |
| w                           | `pickerWall`                  |
| f                           | `pickerFloor`                 |
| c                           | `pickerCeiling`               |
| p                           | `pickerWallPatch`             |
| s                           | `pickerStatActor`             |
| e                           | `pickerEnemyActor`            |
| d                           | `pickerDoor`                  |
| a                           | `pickerArea`                  |
| i                           | `pickerColorIndex`            |
| pgdn                        | `pickerNextPage`              |
| pgup                        | `pickerPrevPage`              |
| tab                         | `pickerMapToolPending`        |
| left-arrow                  | `pickerMoveLeft`              |
| right-arrow                 | `pickerMoveRight`             |
| down-arrow                  | `pickerMoveDown`              |
| up-arrow                    | `pickerMoveUp`                |

| Mouse                       | Action                        |
| --------------------------- | ----------------------------- |
| Motion                      | `pickerMoveSelector`          |

- Use **pickerWall** to display walls
- Use **pickerFloor** to display floors
- Use **pickerCeiling** to display ceilings
- Use **pickerWallPatch** to display wall patches
- Use **pickerStatActor** to display static scenery and bonus items
- Use **pickerEnemyActor** to display enemy actors
- Use **pickerDoor** to display doors
- Use **pickerArea** to display area codes
- Use **pickerColorIndex** to display colors
- Use **pickerNextPage** to cycle to the next page
- Use **pickerPrevPage** to cycle to the previous page
- Use **pickerMapToolPending** to return to map editor
- Navigate between items in the view using the remaining actions
   - **pickerMoveLeft**, **pickerMoveRight**, **pickerMoveDown**, **pickerMoveUp** are provided for navigation via the keyboard
   - **pickerMoveSelector** is provided for navigation via the mouse

## Accessing the menu overlay

| Key                         | Action                        |
| --------------------------- | ----------------------------- |
| ;                           | `menu`                        |

- Use **menu** to bring up the menu overlay

### Menu keys

| Key                         | Action                        |
| --------------------------- | ----------------------------- |
| ;                           | `menuExit`                    |
| j                           | `menuNextItem`                |
| k                           | `menuPrevItem`                |
| e                           | `menuEditItem`                |
| u                           | `menuReturn`                  |

- Use **menuExit** to deactivate the menu overlay
- Use **menuNextItem** and **menuPrevItem** to cycle between items
- Use **menuEditItem** to edit an item or edit an item sub-group
- Use **menuReturn** to return from an item sub-group
