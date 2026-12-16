# ATE-39 Editor session recording handoff

## Run a recording

1. Initialize the pinned Dear ImGui submodule with `git submodule update --init --recursive`, then build with `make`.
2. Launch the editor with a game profile. Open **Session** near the top of the editor and enter a unique name. **Start session** creates `data/sessions/<name>/` under the same data directory the editor uses for its assets. An existing folder triggers a warning in the popup.
3. Press backtick or choose **Add note** to open the note field. It holds keyboard focus until **Enter** saves the note, including when a map file dialog is open.
4. Choose **Highlight region**, then drag a rectangle over the editor. Release the mouse button to save the bounds and an accompanying PNG. Press **Esc** to cancel the selection.
5. Choose **Stop session** to finish. To resume on the next launch, exit the editor while the session is still recording.

Names can be up to 80 characters and can contain ASCII letters, digits, spaces, hyphens, and underscores. Start with a letter or digit and omit trailing spaces. The recorder takes a PNG at start or resume and then every five seconds while the editor is rendering. Region captures also produce a PNG when a drag completes.

## Read the recording

| File | Contents |
| --- | --- |
| `session.txt` | Append-only ASCII timeline of session lifecycle events, launch arguments, input events, submitted notes, messages, captures, and region bounds. |
| `messages.log` | ASCII copy of the message entries with their original timeline sequence numbers and timestamps. |
| `screen-<sequence>.png` | Full editor framebuffer, including ImGui. The sequence number matches the corresponding `screen` entry. |

Each timeline line starts with a sequence number, UTC timestamp, and event type. Sort or merge by sequence number to preserve recording order across restarts. Values such as notes and launch arguments are quoted. Control characters and non-ASCII bytes are escaped, with non-ASCII text represented as escaped UTF-8 bytes. The `command_line` entry preserves the argument boundaries from `argv`, including the executable argument.

A `region` references its PNG and records the framebuffer width and height along with `x0`, `y0`, `x1`, and `y1`. Coordinates are in pixels from the top left, with exclusive right and bottom edges. The region PNG contains the full frame, so a reader can crop it with those coordinates.

The session root has a `.active-session` marker and a process lock. The marker is created on start and removed on stop. On relaunch the recorder recovers complete log lines, appends a resume entry and the new invocation, and continues the sequence. One editor process at a time can record in a given data directory. Session files are ignored by Git and can contain typed text, screenshots, and launch arguments.

## Code entry points

- [`lw_session.cpp`](lw_session.cpp) owns storage, restart recovery, timestamps, sequence numbers, and event serialization.
- [`lw_imgui.cpp`](lw_imgui.cpp) implements the session and note popups, region selection, and framebuffer capture after ImGui renders and before the buffer swap.
- [`wl_ed.cpp`](wl_ed.cpp) records SDL events before ImGui or the editor handles them. [`lw_glfw.cpp`](lw_glfw.cpp) records the equivalent GLFW callbacks.
- [`wl_main.cpp`](wl_main.cpp) initializes recording from the editor data path and process arguments and records editor exit. Message sources include map-tool notifications and agent status, game message display, and fatal editor errors.

## Verification

- `make -j6` built the editor. The PNG export test passed. The GLFW and ImGui-disabled integration files passed syntax checks.
- An SDL/OpenGL run on an isolated Xvfb display used the `valentines_pack` profile. It exercised start, backtick notes and focus retention, notes from the map browser, timed PNG capture, region coordinates, message logging, restart and resume, explicit stop, and the existing-folder warning.
- A storage check verified quoted arguments, escaped text, and recovery from incomplete final log lines.
- `make test` stops at an existing compile error in `tests/test_walltileconfig.cpp`. Its assertion compares `nlohmann::ordered_json` with a `double`, which the bundled JSON header does not support.
