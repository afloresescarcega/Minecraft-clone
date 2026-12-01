# Movement and scene validation

Run this pass after startup, with live keyboard/mouse input, debug overlay, and debug logging enabled. On macOS, drive input with `"$ctl" input "$run" ...` after `"$ctl" input-check` reports `trusted` (see SKILL.md, "Driving Interactive Controls"). Inspect the rendered world throughout each action, as well as the saved checkpoints. A changing `TRVL` value proves input affected state; it does not prove the scene rendered correctly.

## Capture and compare

1. Focus the game, let the initial mouse capture and gravity settle, and aim slightly downward at a recognizable terrain feature. Capture `baseline-ground` and record `EYE`, `TRVL`, `YAW`, `PITCH`, `MODE`, `mesh`, terrain/cloud counts, and status from the screenshot's telemetry in `game.log`.
2. For each case below, capture `<case>-before`, `<case>-during`, and `<case>-after` with `"$ctl" capture "$run" <label>`. Use short input bursts and intermediate captures where simultaneous input/capture is unavailable. Watch transitions live; retain a recording too if the input tool supports it.
3. Compare the same terrain feature across frames. Separate expected perspective, occlusion, and sky-time changes from missing surfaces, flicker, seams, or abrupt relocation. Keep overlay evidence; take an additional overlay-free frame if the panel hides a suspect area.

`capture` logs a `[DEBUG]` readout immediately after its `SCREENSHOT` line when debug logging is enabled. Use that readout rather than an unrelated latest sample. Labels rename the JPEG; record its original `SCREENSHOT` path or frame number alongside the labeled path so the evidence can be matched back to the log.

## Required cases

| Case | Action | Expected state and scene behavior |
| --- | --- | --- |
| Forward/backward | In FPS mode, move `W`, then `S` along a clear route, holding yaw/pitch steady. | `TRVL` follows/opposes horizontal `LOOK`. Nearby surfaces grow/shrink with perspective; terrain remains attached to the world, with no holes or disappearing faces. Release stops further travel after pending input events. |
| Strafe | Move `A`, then `D`, watching a nearby feature against distant terrain. | Lateral `TRVL` and visible parallax agree. Check both sides of blocks for missing faces and incorrect occlusion. Test every key even though opposite directions share code. |
| Cell boundaries | Move far enough in both X and Z to cross multiple 5-unit cells; cross boundaries in positive and negative directions and reverse over each. Use a clear elevated route if terrain blocks ground travel. | Local `EYE X/Z` can wrap within `[45,50]`; cumulative `TRVL` continues. Inspect just before/after each crossing for jumps, cracks, missing terrain, and changes to distant clouds. Expected mesh regeneration must still produce a continuous scene. |
| Collision | Approach a visible solid face head-on (include a one-block step you can see over), then strafe along it and move away. Jump while holding `W` to clear the step. | A rejected move increments `blocked`, leaves horizontal `TRVL` unchanged for that move, and keeps the camera outside the solid. Sliding/retreat on a clear route moves both camera and scene; an obstruction does not excuse skipping successful movement. |
| Walking while pitched | On a clear route, repeat forward/backward input at level, about -60 degrees, and about +60 degrees; also check near the pitch limits. Compare equal input event counts, including repeats. | FPS horizontal travel remains consistent across pitch and has no vertical `TRVL`. Vertical `EYE` may change from gravity/terrain. The ground remains intact when looking down; looking up naturally moves ground off-screen. |
| Stationary turns | At fixed `TRVL` in FPS mode, sweep yaw through a full turn with checkpoints roughly 90 degrees apart. At each heading inspect level, downward, and upward views; finish at the starting heading/pitch. | `LOOK`/yaw/pitch change while terrain count and `mesh` remain unchanged. Visible surfaces change with perspective and occlusion, and the starting terrain feature returns intact. Cloud visible counts may change with the frustum. |
| Jump and landing | From `GROUND YES`, press Space; inspect takeoff, airborne peak, and landing while viewing a nearby edge, then turn toward it from the side. | Jump count advances, `AIR` becomes `LAND`, peak exceeds takeoff, and camera settles on ground. No clipping through blocks, missing top/side faces, or terrain popping during height changes. Repeat with forward movement on a clear route. |
| Elevated and orbit views | Use Up to inspect terrain from above (capture while elevated, since gravity can lower the camera). Toggle `C` to ORBIT, inspect the same feature from another angle, then return to FPS and settle. | Verify top and side surfaces, depth ordering, and stable geometry through mode changes. Record `MODE`, `EYE`, and `TRVL`; orbit may reposition the camera, so compare matched poses before asserting invariance. |
| Clouds and sky | From two separated positions, look up toward clouds, sweep them across both screen edges, then look down and back up. Observe the sun/moon when in view. | Complete exposed cloud surfaces enter/leave the frustum without partial blocks or flicker. Terrain occludes sky objects correctly; cloud transparency has no opaque cutouts or incorrect depth ordering. Clouds can legitimately be absent from a downward view. |
| Return view | Retrace a short clear route to the original `TRVL`, heading, pitch, and height in the same run; compare with `baseline-ground`. | Terrain layout and `mesh` match when displacement matches. Allow sky progression and lighting differences; investigate persistent missing geometry or shifted terrain. Use telemetry to match poses, since hold durations in live input are not exact. |

Terrain `mesh` is a geometry fingerprint, not an image hash: equality during stationary turns is necessary but does not prove correct GPU output. Movement across cells can legitimately change it. Judge scene continuity visually and use telemetry to explain the change. Keep comparisons within one run because procedural seeds may differ between launches.

## Completion and failures

Save `$run/evidence/movement-scene.md` with one row per required case: pass/fail/unverified, input and camera pose, observed state change, observed scene change, and relative links to the captures and matching log frames. Mark a case passed only after both the state and rendered scene expectations have been inspected. A warning-free log alone is insufficient.

For a defect, retain the smallest input sequence, first bad frame and preceding good frame, camera/displacement values, and whether it repeats after turning away/back or crossing the boundary again. Known quirks explain observations; they do not turn a failed expectation into a pass. Mark inaccessible views or missing input/recording evidence explicitly instead of inferring success from tests. A recording is optional; intermediate frame evidence is required.

Always stop the app after the pass, including after a failure. Report automated tests, live movement/scene results, and unverified cases separately.
