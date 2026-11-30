# Compare rendered movement performance

Run the comparison on a machine with a working OpenGL display. Close other game instances first. The script checks for other game processes before every run on macOS and Linux.

1. Build the improved game in Release mode.

   ```sh
   cmake -S . -B build-perf -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=OFF -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
   cmake --build build-perf -j 6
   ```

2. Prepare the original game with the same measurement code. The patch adds measurement hooks to commit `c1b8fde` without changing its renderer.

   ```sh
   mkdir -p /tmp/minecraft-baseline-source
   git archive c1b8fde | tar -x -C /tmp/minecraft-baseline-source
   cp src/performance_run.h src/performance_run.cc /tmp/minecraft-baseline-source/src/
   patch -p1 -d /tmp/minecraft-baseline-source < scripts/benchmark-baseline.patch
   cmake -S /tmp/minecraft-baseline-source -B /tmp/minecraft-baseline-build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=OFF
   cmake --build /tmp/minecraft-baseline-build -j 6
   ```

3. Run five alternating pairs. Keep the display configuration and other applications unchanged during the comparison.

   ```sh
   python3 scripts/benchmark_game.py /tmp/minecraft-baseline-build/bin/minecraft build-perf/bin/minecraft --output /tmp/minecraft-comparison --runs 5
   ```

4. Read `/tmp/minecraft-comparison/summary.json`. Keep the CSVs and logs beside that file. Add `--reuse` to validate and summarize existing recordings without replaying the game.

Each run warms up for 60 frames, then renders 600 frames. The route walks, jumps, strafes, switches to flight, turns, and returns to the player. Movement uses the actual GUI input handlers and physics with a fixed simulation step of 1/60 second. Normal play continues to use elapsed wall time.

The CSV records frame time across event polling, physics, terrain updates, drawing, the overlay, logging, and buffer swap. Startup and warmup are excluded. The normal swap interval remains 1. FPS describes rendered frame throughput, which can differ from the display refresh rate.

The script rejects incomplete routes, OpenGL failures, missing geometry, mismatched framebuffer sizes, and differences in player positions or terrain triangle counts. CPU cloud preparation includes culling and index preparation. Unsynchronized per-pass submission times are not GPU execution times.

For diagnosis and matched screenshots, run each build separately with `--profile-render`:

```sh
build-perf/bin/minecraft --benchmark /tmp/minecraft-profile.csv --profile-render --free-cursor
```

This mode synchronizes the GPU after terrain and cloud drawing and saves JPEGs at route frames 60, 300, and 599. Exclude these diagnostic runs from the normal performance comparison.
