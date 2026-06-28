## Goal

Make the editor the source of truth for the visual content of a map. When a map is saved out, the editor must export the game assets needed for that map so the game can render the same walls, floors, and ceilings that the editor is showing.

This task is editor-only. No engine changes should be required.

## Export Output

Saving a map must produce a dedicated export folder containing:

- `config.json`
- `pngs/`

The `pngs/` folder contains the exported PNG textures. The file names inside `pngs/` are an internal export detail and do not need to be stable.

`config.json` is the wall-tile configuration output. It is regenerated on every save-out and is not read back from disk.

The exported PNGs are the wall texture pages sourced from the loaded `vswap` content. Sprite pages are not part of this export.

Each PNG must be written as true color image data, at minimum 24-bit RGB.

`texture_names` entries are chosen from the exported wall texture pages in `vswap` order. The logical name must be `wall<num>`, where `<num>` is the exported page number starting at `1` for `vswap` page `0`. The PNG file name must use the same number as `<num>.png`.

## New Capabilities

The editor currently has PNG read support, but the export flow needs two new capabilities:

1. PNG write support.
   - Add a write path that emits the exported wall texture pages as PNG files.
   - The written files must be true color PNGs, at minimum 24-bit RGB.
2. JSON write support.
   - Add a writer for `config.json` using the live `WallTileConfig` data.
   - The writer must emit the map-agnostic `texture_names` section and the map-specific tile sections in the shape shown in this spec.

These capabilities also require build-system updates:

- `Makefile`
  - Assume the system already provides the JSON library.
  - Add the required link flag(s) so the editor can link against the installed JSON library.
  - Add unit tests using the `gtest` framework for `config.json` export and PNG export.
- `CMakeLists.txt`
  - For Windows cross-builds, add `nlohmann_json::nlohmann_json` as a third-party dependency through the CMake build so it is included cleanly and consistently.
  - Link the editor target against `nlohmann_json::nlohmann_json`.
  - Unit tests are not required for the Windows CMake build.

## JSON Shape

`config.json` contains both map-agnostic and map-specific data.

- `texture_names`
  - Map-agnostic.
  - Maps logical texture names to exported PNG file names.
- `wall_tiles`
  - Map-specific.
  - Wall tile definitions.
- `door_tiles`
  - Map-specific.
  - Door tile definitions.
  - Wall plane tile `90` maps to `door_tiles` entry `1`, tile `91` maps to entry `2`, tile `92` maps to entry `3`, and so on.
- `doorside_tiles`
  - Map-specific.
  - Door side tile definitions.
  - The door-side definition for a given door tile index is used alongside the corresponding `door_tiles` entry for that wall tile.
- `floor_tiles`
  - Map-specific.
  - Flat definitions used for floor and ceiling save-out remapping.

The example output in this spec is the target shape for the exporter.

## Save-Out Rules

- The editor must export the wall-tile configuration at map save time.
- The wall-tile configuration must be generated from the editor state, not loaded from a preexisting file.
- The editor must export the PNG assets into the `pngs/` folder during the same save-out flow.
- The saved map data must continue to use binary map plane data.
- The floor and ceiling map plane values must be rewritten on save so they store the correct flat ID from the generated `floor_tiles` table in `config.json`.
- Wall, door, and door-side tile definitions must be written into `config.json` so the game can resolve the same visual assets that the editor used.

## Implementation Plan

1. Add the PNG write path needed to export wall texture pages from `vswap` into `pngs/` as true color PNGs.
2. Add the JSON write path needed to generate `config.json` from the live `WallTileConfig` data.
3. Update `Makefile` so the editor links against the installed JSON library for native builds.
4. Add `gtest`-based unit tests in the `Makefile` build for `config.json` export and PNG export.
5. Update `CMakeLists.txt` so Windows cross-builds bring in the JSON library as a third-party dependency and link it into the editor target.
6. Add an editor save-out export step that creates the dedicated export folder.
7. Rework save-out handling for floor and ceiling data so the saved map plane uses the flat IDs defined in `floor_tiles`.
8. Keep the map file format itself as binary map planes.
9. Verify that the exporter can produce a complete set of files for a saved map without any engine-side changes.

## Work Breakdown

1. Locate the editor save path and identify the hook that runs when a map is written out.
2. Add an export context that resolves the dedicated export folder and the `pngs/` subfolder.
3. Build the `config.json` writer from `wl_walltileconfig.h` so the JSON is generated from the live editor state.
4. Export the wall texture pages from the loaded `vswap` content into the `pngs/` directory as true color PNGs, excluding sprite pages.
5. Map editor floor and ceiling texture choices to the generated `floor_tiles` IDs before the map planes are persisted.
6. Keep the underlying map serialization in binary plane form and avoid engine-side changes.
7. Validate the save flow on a representative map to confirm the export folder, JSON, PNGs, and remapped flat IDs are all produced together.

## Measure Of Complete

This task is complete when a saved map produces:

- a `config.json` file that matches the example JSON structure in this spec
- a `pngs/` folder containing the exported textures
- map data whose floor and ceiling plane values reference the correct flat IDs from `floor_tiles`

At that point, the game engine should be able to see the same walls, floors, and ceilings that the editor rendered, using only the exported files.

## Example JSON Output

The file name output is `config.json`. Some of the data is map agnostic while the rest is map-specific.

```
{
    "texture_names": 
    {
        "wall001": "1.png",
        "wall002": "2.png",
        "wall003": "3.png",
        "wall004": "4.png",
        "wall005": "5.png",
        "wall006": "6.png",
        "wall007": "7.png",
        "wall008": "8.png"
    },
    "wall_tiles": 
    {
        "1": 
        {
            "all": "wall001",
            "horizontal": "wall001",
            "vertical": "wall002"
        }
    },
    "door_tiles": 
    {
        "1": 
        {
            "all": "wall003",
            "isVerticalDoor": false
        },
        "2": 
        {
            "all": "wall004",
            "isVerticalDoor": true
        }
    },
    "doorside_tiles": 
    {
        "1":
        {
            "all": "wall005"
        },
        "2":
        {
            "all": "wall006"
        }
    },
    "floor_tiles": 
    {
        "5": 
        {
            "all": "wall007",
            "up": "wall007",
            "down": "wall008"
        }
    }
}
```
