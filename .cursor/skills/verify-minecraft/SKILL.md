---
name: verify-minecraft
description: Build, run, and verify the native GLFW/OpenGL Minecraft clone, including unit tests, live window rendering, in-app GPU frame capture, the F3 debug overlay, controls, and clean exit.
---

# Verify Minecraft

Validate the native OpenGL/GLFW `minecraft` desktop app end-to-end. The world is generated procedurally in memory (no external assets, ports, or sign-in).

## Workflow

Run from the repo root using `.cursor/skills/verify-minecraft/scripts/verify-minecraft`:

```sh
ctl=.cursor/skills/verify-minecraft/scripts/verify-minecraft

# 1. Fast unit-test baseline
"$ctl" test

# 2. Create an isolated run directory and launch the app (incremental Release build)
run=$("$ctl" new)
"$ctl" start "$run" --debug-overlay --debug-log

# 3. Verify live process, window, OpenGL health, and telemetry
"$ctl" status "$run"

# 4. Capture real rendered GPU frames (works regardless of OS Screen Recording permissions)
"$ctl" capture "$run" with-overlay
"$ctl" toggle-overlay "$run"
"$ctl" capture "$run" without-overlay

# 5. Always stop and retain logs/screenshots in $run/evidence/
"$ctl" stop "$run"
```

- `start` runs in the background, waits for OpenGL initialization (`Renderer:`) and the macOS window, and returns in one terminal.
- Inspect every captured `.jpg` visually with your image-reading tool; a running PID alone is not proof of rendering.
- Because the app captures the mouse pointer while focused (`GLFW_CURSOR_DISABLED`), keep runs short and run only one instance at a time.

## Driving Interactive Controls

Use whatever GUI/desktop tool is available in your runtime (or manual input when assisted):

- **macOS computer-use tools** (e.g., `cua.getApp` if present): bind the `App:` bundle path printed by `start` (`$run/Minecraft Verification.app`). Use `capture` or native screenshots to inspect the OpenGL canvas; the accessibility tree only exposes window chrome.
- **Shell-only agents** (no GUI input tool): run `test`, `start --debug-overlay --debug-log`, `status`, `toggle-overlay`, and `capture` to verify compilation, GPU context creation, window presentation, shader compilation, frame loop health, debug overlay rendering, and sky progression over time. Explicitly report interactive keyboard/mouse steps as unverified if you had no GUI input driver.

## Verification Checklist

| Feature | How to exercise | What to verify |
| --- | --- | --- |
| **Unit tests & build** | `"$ctl" test` and `"$ctl" build` | All CTest targets pass; `build/bin/minecraft` builds without error. |
| **Startup & OpenGL** | `"$ctl" start "$run" --debug-log` + `"$ctl" status "$run"` | `Renderer:` and `OpenGL version` logged, window exists (`Skinning`), `Errors: none`, `FB` matches display resolution (e.g. `1600X1200` on Retina). |
| **F3 debug overlay** | Press `F3` (or `Fn+F3` on macOS, or `toggle-overlay` / `--debug-overlay`) | Panel toggles cleanly in upper-left, text is crisp and legible, `FPS`/`F#` advance, and `STATUS: OK` or active `WARN:` flags are surfaced. |
| **Screenshot (`J`)** | Press `J` (or `"$ctl" capture "$run" <label>`) | `SCREENSHOT <path>` logged and saved `.jpg` matches the rendered framebuffer (including overlay when visible). |
| **Mouse look & `C` mode** | Move/drag mouse in focused window; tap `C` twice | `YAW`, `PITCH`, and `LOOK` update; `MODE` switches `FPS` <-> `ORBIT` and returns to `FPS`. |
| **Horizontal movement** | Tap `W`, `S`, `A`, `D` with F3 on | `KEY` reflects each key; `TRVL` changes along/across the look vector unless `MOVE BLOCKED` reports a terrain collision. |
| **Jump & gravity** | While `MODE FPS` and `GROUND YES`, press `Space`; also test `Up` | `JUMP #N` increments, transitions `AIR` -> `LAND` with `P > S` and `L < P`, then settles back to `GROUND YES`. `Up` raises `EYE Y`. |
| **Sky & clouds** | Wait across frames while looking upward or observing `SKY` | `SKY` progresses `0%..100%`, alternates `SUN` / `MOON`, sky clear color shifts, and clouds/sun/moon render when in view. |
| **Clean exit** | Press `Escape` or click window close button, then run `"$ctl" status "$run"` | Process exits with `code 0` (`$run/evidence/exit-code.txt`). Check from shell rather than re-binding the `.app` bundle (which can relaunch it). |

## Reading the Debug Overlay & Telemetry

Enable with `F3`, `--debug-overlay`, or `toggle-overlay`. Add `--debug-log` to mirror the same fields into `$run/evidence/game.log` as `[DEBUG] ...` lines.

- **`STATUS: OK` vs `WARN:`**:
  - `NAN` — non-finite camera, look, velocity, ground, or frame timing value.
  - `GL_ERR(0X...)` — OpenGL error observed during overlay draw.
  - `EBO_OVERFLOW` — `TERRAIN` triangle count exceeded the startup `floor_pass` EBO capacity (`TERRAIN cur/cap TRI`).
  - `ZERO_TERRAIN` — `draw_floor` is enabled but `floor_faces` is empty.
  - `STALL` — single frame exceeded 100 ms after frame 1.
- **`KEY <name>  MOVE CLEAR | BLOCKED (#N)`**: confirms whether the window received keyboard input and whether `GUI::checkCollision` rejected the move.
- **`EYE` / `GND` / `TRVL`**: `EYE` is the local camera coordinate (wrapped in X/Z), `GND` is `max_y_under_player`, and `TRVL` is cumulative world displacement.
- **`JUMP #N`**: monotonic jump counter plus `S` (takeoff), `P` (peak), and `L` (landing) heights.

## Known Codebase Quirks

Keep these pre-existing behaviors in mind so you do not misdiagnose them (or so you can verify fixes if working on them):

- **Window title** is `"Skinning"` (legacy starter-code title in `src/main.cc`).
- **Initial view & frustum culling**: `src/procedure_geometry.cc` has inverted frustum culling (`if (cull)`), and `src/main.cc` only uploads the floor EBO once at startup — so the default straight-ahead startup frame can show flat sky and trigger `WARN: EBO_OVERFLOW` when `EYE Y` snaps to ground height.
- **Initial cursor jump**: `GLFW_CURSOR_DISABLED` captures the pointer; the first mouse move event can jump `PITCH` to `+89.0` (pointing straight up at the sky).
- **Toroidal `EYE X/Z`**: `GUI::wrapEyePosition` wraps local `EYE X/Z` within `[45, 50]`. Always use `TRVL` to measure horizontal travel across cell edges.
- **Asymmetric key release**: in `src/gui.cc`, `W` checks `action != GLFW_RELEASE`, while `S`, `A`, and `D` trigger on both press and release (double step per tap).
- **`Down` arrow in FPS mode**: `GLFW_KEY_DOWN` sets `y_velocity = 6.5f`, which is currently unused in `src/main.cc`; it only moves `center_` vertically in `ORBIT` mode.
- **macOS `F3` shortcut**: physical `F3` may invoke Mission Control unless `Fn+F3` is pressed; use `--debug-overlay` or `toggle-overlay` when verifying via CLI.

## Evidence & Cleanup

`$run/evidence/` retains `revision.txt`, `build.log`, `game.log`, `exit-code.txt`, and any captured `.jpg` frames after `"$ctl" stop "$run"`. Always run `stop` (even on failure) so no background `minecraft` process remains capturing the cursor.
