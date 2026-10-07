# Repository Guidelines

## Project Structure & Module Organization
This is a C++ Wolfenstein 3D editor and launcher. Core runtime and editor code live at the repository root in `*.cpp` and `*.h` files such as `wl_*.cpp`, `lw_*.cpp`, and `id_*.cpp`. Shared third-party code is under `deps/`, platform-specific packaging lives in `macosx/` and `thirdparty/`, and game data is stored in `games/` and `data/`. Use `data/rawmaps/` for editable map fixtures and `data/games/<profile>/` for profile-specific assets.

## Build, Test, and Development Commands
The primary build path is `make` from the repo root. Common targets are:
- `make` or `make all`: builds the default binary (`wolf3d` or `wolf3d.exe` when cross-compiling).
- `make run`: launches the editor against `$(RUN_GAME_DIR)` with the configured runtime flags.
- `make clean`: removes objects, dependency files, and the built binary.
- `cmake -S . -B build && cmake --build build`: alternate CMake build path on supported toolchains.

## Coding Style & Naming Conventions
Follow the existing legacy C/C++ style in the codebase rather than imposing a modern formatter. Keep file names and symbols aligned with current conventions: `wl_*.cpp` for Wolf3D systems, `lw_*.cpp` for editor/library code, and `id_*.cpp` for engine subsystems. Preserve local indentation and alignment in touched files, including tabs where surrounding code already uses them. Prefer descriptive lower-case or mixed-case function names that match the surrounding module.

## Editing Policy
When editing files preserve existing line endings, do not convert line endings.

## Testing Guidelines
There is no dedicated automated test suite in the repository. Validate changes by building the project and exercising the relevant editor flow or map path manually. When a change affects map loading, saving, or rendering, verify it against a known fixture in `data/rawmaps/` or a profile under `data/games/`.

## Commit & Pull Request Guidelines
Recent commits use short imperative subjects, often prefixed by a ticket or area tag, for example `TSH-21: No need to load JSON file, only write it`. Keep commit messages focused on one change. Use the body to explain the reason, behavior, and relevant validation. Wrap every commit body line at 80 characters or fewer. Pull requests should describe the user-visible effect, list the build or runtime paths you exercised, and include screenshots or short recordings for UI changes.

## Configuration Notes
Local defaults come from `config.default` when present. Avoid committing machine-specific paths or build outputs; keep generated binaries and intermediate files out of version control.
