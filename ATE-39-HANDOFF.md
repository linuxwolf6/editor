# ATE-39 Editor session recording handoff

## Run a recording

1. Initialize the pinned Dear ImGui submodule with `git submodule update --init --recursive`, then build with `make`.
2. Launch the editor with a game profile. Press backtick to toggle the **Session** window, or open it from the button near the top of the editor. Enter a unique name. **Start session** creates `data/sessions/<name>/` under the same data directory the editor uses for its assets. An existing folder triggers a warning in the popup.
3. While recording, the editor message area shows **Session active** and the session name. Open **Session**, type in the **Note** field, and press **Enter** or click **Save note**. The Session window also opens from inside a map file dialog.
4. With map file dialogs closed, choose **Highlight region**, then drag a rectangle over the editor. Release the mouse button to save the bounds and an accompanying PNG. Press **Esc** to cancel the selection.
5. Choose **Stop session** to finish. To continue a recording, including one interrupted when the editor exited, choose it from **Saved sessions** and click **Resume session**.
6. To remove an inactive recording, choose it from **Saved sessions**, click **Delete session...**, and confirm. This removes that recording's notes, logs, and screenshots.

Names can be up to 80 characters and can contain ASCII letters, digits, spaces, hyphens, and underscores. Start with a letter or digit and omit trailing spaces. The recorder takes a PNG at start or resume and then every five seconds while the editor is rendering. Region captures also produce a PNG when a drag completes.

## Read the recording

| File | Contents |
| --- | --- |
| `session.txt` | Append-only ASCII timeline of session lifecycle events, build IDs, launch arguments, input events, submitted notes, messages, diagnostics, captures, and region bounds. |
| `messages.log` | ASCII copy of the message entries with their original timeline sequence numbers and timestamps. |
| `diagnostics.log` | ASCII copy of diagnostic entries with their timeline sequence numbers, UTC timestamps, severity, and SDL category. |
| `screen-<sequence>.png` | Full editor framebuffer, including ImGui. The sequence number matches the corresponding `screen` entry. |

Each timeline line starts with a sequence number, UTC timestamp, and event type. Sort or merge by sequence number to preserve recording order across restarts. Values such as notes and launch arguments are quoted. Control characters and non-ASCII bytes are escaped, with non-ASCII text represented as escaped UTF-8 bytes. The `command_line` entry preserves the argument boundaries from `argv`, including the executable argument.

Use SDL diagnostics for editor milestones, explicit map edits, and actionable failures that add context to the session. Startup records the profile and resolution in one entry. Ordinary map load and save confirmations use the existing on-screen message path where available. SDL diagnostics at Info severity and above go to the active recording. The recorder keeps one entry per severity, category, and exact message in a five-second window, measured from the last recorded occurrence using a monotonic clock. New text or a different severity or category can be recorded immediately. Filtering starts fresh on start or resume.

MapTool records explicit copy, picker insert, paste, cut, and removal operations, plus clipboard transforms, fills, lighting edits, map clears, and history actions. Entries use one-based map slots and history positions and zero-based tile coordinates. Region entries include dimensions in tiles. Held copy logs once per press, and edits log when map data changes. A cut or fill produces one entry for the command.

A `build_id` entry precedes the launch arguments at session start and whenever the editor launches with an active recording. It contains an FNV-1a 64-bit fingerprint of the executable bytes. Copies of the same executable share an ID, and byte-distinct builds can be correlated even when they share a version label. If the executable cannot be read, the entry reports `unavailable`.

A `region` references its PNG and records the framebuffer width and height along with `x0`, `y0`, `x1`, and `y1`. Coordinates are in pixels from the top left, with exclusive right and bottom edges. The region PNG contains the full frame, so a reader can crop it with those coordinates.

The session root has a `.active-session` marker and a process lock. The marker is saved on start or resume and removed on stop. On resume the recorder recovers complete log lines, appends a resume entry and the current invocation, and continues the sequence. One editor process at a time can record in a given data directory. Session files are ignored by Git and can contain typed text, screenshots, and launch arguments.

## Code entry points

- [`lw_session.cpp`](lw_session.cpp) owns storage, restart recovery, timestamps, sequence numbers, and event serialization.
- [`lw_imgui.cpp`](lw_imgui.cpp) implements the Session window and its note field, the editor message overlay, region selection, and framebuffer capture after ImGui renders and before the buffer swap.
- [`wl_ed.cpp`](wl_ed.cpp) records SDL events before ImGui or the editor handles them. [`lw_glfw.cpp`](lw_glfw.cpp) records the equivalent GLFW callbacks.
- [`wl_main.cpp`](wl_main.cpp) initializes recording from the editor data path and process arguments and records editor exit. Message sources include map-tool notifications and agent status, game message display, and fatal editor errors.

## Verification

- `make -j6` built the editor. The PNG export test passed. The GLFW and ImGui-disabled integration files passed syntax checks.
- An SDL/OpenGL run on an isolated Xvfb display used the `valentines_pack` profile. It exercised start, the backtick toggle in both session states, notes entered in the Session window, timed PNG capture, region coordinates, message logging, restart and resume, explicit stop, and the existing-folder warning.
- Storage checks verified quoted arguments, escaped text, and recovery from incomplete final log lines. Diagnostic checks covered concurrent emitters, five-second repeat suppression, and resuming sessions created before `diagnostics.log` was introduced.
- `make test` stops at an existing compile error in `tests/test_walltileconfig.cpp`. Its assertion compares `nlohmann::ordered_json` with a `double`, which the bundled JSON header does not support.
