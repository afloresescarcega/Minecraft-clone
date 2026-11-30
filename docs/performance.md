# Game performance results

The rendered movement route improved from 42.9 to 109.4 FPS, a 2.55x gain. These are medians of five alternating Release runs per build on an Apple M1 Pro with 10 CPU cores, 16 GiB of memory, and macOS 27.0.1. Every run rendered the same 600 movement frames after 60 warmup frames at a 1600 by 1200 framebuffer resolution.

| Measurement | Baseline | Improved |
| --- | ---: | ---: |
| Rendered FPS | 42.9 | 109.4 |
| FPS range across five runs | 42.7 to 43.0 | 107.5 to 111.7 |
| Mean frame time | 23.30 ms | 9.14 ms |
| 95th-percentile frame time | 36.12 ms | 16.74 ms |
| CPU cloud culling and index preparation | 2.534 ms | 0.010 ms |
| Frames above 33.33 ms, all five runs | 353 of 3000 | 0 of 3000 |

The comparison validates identical player positions and terrain triangle counts at every route frame. All runs completed with zero OpenGL errors. Other game processes were stopped. System indexing and other desktop applications remained active, so the runs alternated to reduce the effect of changing background load. Exploratory runs with an extra game process were discarded.

The baseline profile spent time scanning the cloud triangles and waiting in the OpenGL driver's geometry-shader processing. Clouds now use spatial batches in a static index buffer and a vertex shader. Terrain also uses a vertex shader, with explicit face normals generated when the terrain mesh changes. Its original 256-entry noise permutation is stored in an integer texture instead of a private array in each fragment. All 256 entries match the original shader. A separate profile of final live flight shows the main thread mostly waiting for buffer presentation rather than cloud processing. Matched screenshots at three route frames are pixel-identical outside the debug overlay. Terrain generation, cloud surfaces, draw distance, framebuffer size, and multisampling remain the same.

Manual native play covered walking, strafing, jumping, collision, and flight before and after the change. The final build displayed roughly 120 FPS during that check. The statistical results above come from the repeatable rendered route, not those individual overlay readings. [Reproduction commands](benchmark-game.md) and [per-run measurements](performance-results.json) are included. Raw CSVs and logs are saved locally in `/tmp/minecraft-performance/release-final`.

Validation passed all 120 C++ tests and 13 Python tests. `git diff --check` passed. Local `sonar analyze --base HEAD` found no secrets but skipped code analysis because Vortex was unavailable. SonarScanner was run with `build-perf/compile_commands.json` and stopped at server authentication with "Not authorized or organization not found". No clean Sonar result is claimed.
