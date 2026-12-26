# Reproduce the corrective verification

Use separate working directories for each native run. Each route script uses a local `bike-rush-algebra-v07.txt`. Copy Algebra’s saved file into Lunch’s working directory to exercise the real unlock gate. Run the replay scripts on macOS with the pinned Raylib 5.5 build and the supplied test harness. The scripts inject input into the native application and capture framebuffer pixels. They use a fixed input clock unless `TBR_REPLAY_REAL_CLOCK=1`.

The [existing reproduction guide](../final-revision/repro/README.md) gives the harness compiler invocation and the fixed-step comparison command. For this review, build the baseline from `70ecac4` and compare `state.csv`, the outcome log and `trace-records-v2.txt` against the corrective branch. Use the same `inputs` directory. The course build uses the regular CMake targets.

```sh
cmake -S . -B build/review-debug -DCMAKE_BUILD_TYPE=Debug -DBUILD_VISUAL_REVIEW=ON
cmake --build build/review-debug --parallel 4
ctest --test-dir build/review-debug --output-on-failure
```

Repeat with Release. Set `-DBUILD_GRAPHICS=OFF` for the graphics-free checks. Use `algebra-culling.script` and `lunch-final.script` from the existing reproduction folder for the complete routes. The extra scripts in this folder cover scaled mouse selection and handbook cycles. The `dpi` command sets the Cocoa surface to 1× for the scaling fixture. This takes effect after the script resizes the window.

The existing `visual_review` target supports `--menus`, `--unlocked`, `--handbook`, `--mechanics`, `--scenes`, `--rides` and `--extras`. Use `--benchmark --hidpi` from a fresh directory for ordinary and congested frame timings. Its benchmark uses the same scripted traffic seed and sample positions in both builds.

Compile the [scene probe](../final-revision/repro/scene_probe.cpp) with `src/Renderer.cpp`, `src/RendererProjected.cpp`, `src/RendererHud.cpp`, the simulation and Raylib libraries, and the native frameworks. The baseline at `70ecac4` has all renderer definitions in `src/Renderer.cpp`. The probe accepts `campus`, `route`, `motion` or `seated`. The seated test feeds production rendering 192 frames at 24 fps, with 64 frames each at 9, 24 and 36 km/h.
