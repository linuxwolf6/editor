# editor
Wolfenstein 3D map editor using OpenGL

## Table of contents

- [Key Overview](#key-overview)
  * [Copying, pasting and removing tiles](#copying--pasting-and-removing-tiles)
  * [Rectangular selection of tiles](#rectangular-selection-of-tiles)
  * [Panning, zoom and tile cursor motion](#panning--zoom-and-tile-cursor-motion)
  * [Floor and ceiling texture toggle](#floor-and-ceiling-texture-toggle)

# Key Overview

| Key                         | Event    | Action                        |
| --------------------------- | -------- | ----------------------------- |
| c                           | Press    | yankTile                      |
| space                       | Hold     | pasteTile                     |
| f                           | Press    | flipXyTileBox                 |
| =                           | Press    | zoomIn                        |
| -                           | Press    | zoomOut                       |
| t                           | Press    | toggleCeilingMode             |
| p                           | Press    | pushWall                      |
| a                           | Press    | ambush                        |
| g                           | Press    | toggleGrid                    |
| ctrl-s                      | Press    | saveMaps                      |
| ctrl-l                      | Press    | loadMaps                      |
| tab                         | Press    | picker                        |
| d                           | Hold     | removeTile                    |
| n                           | Press    | nextDir                       |
| shift-n                     | Press    | nextSkill                     |
| x                           | Press    | cutTile                       |
| b                           | Press    | tileBox                       |
| shift-.                     | Press    | nextMap                       |
| shift-,                     | Press    | prevMap                       |
| left-arrow                  | Hold     | moveViewLeft                  |
| right-arrow                 | Hold     | moveViewRight                 |
| up-arrow                    | Hold     | moveViewUp                    |
| down-arrow                  | Hold     | moveViewDown                  |
| shift-left-arrow            | Hold     | shiftTileLeft                 |
| shift-right-arrow           | Hold     | shiftTileRight                |
| shift-up-arrow              | Hold     | shiftTileUp                   |
| shift-down-arrow            | Hold     | shiftTileDown                 |
| shift                       | Hold     | panView                       |
| shift-1                     | Press    | seekActor1                    |
| shift-2                     | Press    | seekActor2                    |
| shift-3                     | Press    | seekActor3                    |
| shift-s                     | Press    | pfStart                       |
| shift-e                     | Press    | pfEnd                         |

| Mouse                       | Event    | Action                        |
| --------------------------- | -------- | ----------------------------- |
| Right Button                | Hold     | yankTile                      |
| Left Button                 | Hold     | pasteTile                     |
| Motion                      | N/A      | moveTileCursor                |

## Copying, pasting and removing tiles

| Key                         | Mouse Button                | Action                        |
| --------------------------- | --------------------------- | ----------------------------- |
| c                           | Right                       | yankTile                      |
| space                       | Left                        | pasteTile                     |
| d                           | N/A                         | removeTile                    |

- Use yankTile to copy the current tile into a buffer
   - yankTile can copy a tile from any map plane
      - plane 0: walls
      - plane 1: actors
      - plane 2: floors and ceilings
   - yankTile should be used in conjunction with tileBox to copy all 3 map planes at once
- Use pasteTile to insert the buffer tile into the current tile
   - pasteTile may be held down while moving the view (e.g., moveViewLeft) to fill a span of tiles with the buffer tile
- Use removeTile to delete the current tile
   - removeTile can delete a wall or actor, whichever is sitting on the tile cursor

## Rectangular selection of tiles

| Key                         | Event    | Action                        |
| --------------------------- | -------- | ----------------------------- |
| b                           | Press    | tileBox                       |
| f                           | Press    | flipXyTileBox                 |

- Use tileBox to form a rectangular region of tiles
   - While forming the region, use yankTile to copy the region into a buffer
   - Use pasteTile to insert a copy of the region at the current tile location
- Use flipXyTileBox to flip the copied region along the x- and y-axis
   - Useful for rotating a room by 90 degrees
- Use picker (tab) to cancel the effect of tileBox and return to editing individual tiles

## Panning, zoom and tile cursor motion

| Key                         | Event    | Action                        |
| --------------------------- | -------- | ----------------------------- |
| =                           | Press    | zoomIn                        |
| -                           | Press    | zoomOut                       |
| left-arrow                  | Hold     | moveViewLeft                  |
| right-arrow                 | Hold     | moveViewRight                 |
| up-arrow                    | Hold     | moveViewUp                    |
| down-arrow                  | Hold     | moveViewDown                  |

| Mouse                       | Action                        |
| --------------------------- | ----------------------------- |
| Motion                      | moveTileCursor                |

- Use zoomIn or zoomOut to view a smaller or larger region of the map, respectively
- Use moveViewLeft, moveViewRight, and so on, to pan the view in a chosen direction
   - The tile cursor will pan in the same direction as the view
- Use moveTileCursor to move the tile cursor within the view

## Floor and ceiling texture toggle

| Key                         | Event    | Action                        |
| --------------------------- | -------- | ----------------------------- |
| t                           | Press    | toggleCeilingMode             |

- Use toggleCeilingMode to change the view to display floor or ceiling textures
