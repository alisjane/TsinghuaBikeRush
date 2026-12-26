# Reproduce the revision checks

The baseline is commit `5c66b88b10b3e212654385059be7307687246017`. Each patch applies to the previous source state. The patches describe project-owned source only. Native captures use isolated records and fixed scripted controls. The project’s `TsinghuaBikeRush` executable runs its ordinary app loop for the full route evidence.

## Fixed-step comparison

From the repository root, configure a graphics-free Release build. Compile the trace driver against each build’s simulation library and execute from distinct working directories. Use the same `inputs` directory each time. Run `cmp` on the two `state.csv` and two `trace-records-v2.txt` outputs. The trace uses hexadecimal float output for key player values and per-tick fingerprints on named fields, retaining exact float bits. It excludes padding and memory addresses. The binary output is portable with the matching compiler and standard-library arithmetic. Test output on another platform should be evaluated independently.

```sh
cmake -S . -B build/final-headless -DBUILD_GRAPHICS=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build/final-headless --parallel 2
ctest --test-dir build/final-headless --output-on-failure
mkdir -p build/final-replay
c++ -std=c++17 -O2 -Iinclude docs/evidence/final-revision/repro/replay_trace.cpp \
  build/final-headless/libsimulation.a -o build/final-replay/replay_trace
TBR_REPO="$PWD"
cd build/final-replay
./replay_trace "$TBR_REPO/docs/evidence/final-revision/repro/inputs" >state.csv 2>outcomes.log
```

The input CSVs are the existing Milestone 5.2 policies captured into files. The motion and scenery probe, when used, is an evidence tool that renders production assets with isolated scripted camera or actor state. The real executable and optional `visual_review` are the gameplay and regression entry points.

## Capture commands

Run `visual_review --benchmark --hidpi`, `visual_review --mechanics`, `visual_review --menus`, `visual_review --unlocked`, and `visual_review --scenes` from separate empty working directories. The opt-in runner is enabled with `-DBUILD_VISUAL_REVIEW=ON`. The standalone scripts rely on the existing macOS harness in `build/m5.2-evidence/tools`. It provides Raylib input and captures native framebuffer pixels. It does not substitute for `main`, the simulation or the renderer.

A copy of the macOS input/capture harness and the script files used for standalone runs is in `macos/`. The harness reads the Raylib 5.5 `CoreData` layout. Use it only with the pinned Raylib version and local test binaries. Run the scripts from fresh folders; Lunch reads the disposable V2 save created by the Algebra script. The `video` subfolder holds the native framebuffer frames selected by each script’s recording interval.

```sh
TBR_REPO="$PWD"
TBR_HARNESS="$TBR_REPO/docs/evidence/final-revision/repro/macos"
mkdir -p build/final-native-algebra/video
clang -dynamiclib -fobjc-arc -Wno-deprecated-declarations \
  -Ibuild/_deps/raylib-src/src "$TBR_HARNESS/native_replay_stable.m" \
  -framework Cocoa -framework OpenGL -framework ImageIO -framework CoreGraphics \
  -o build/final-native-algebra/native_replay.dylib
cd build/final-native-algebra
DYLD_INSERT_LIBRARIES="$PWD/native_replay.dylib" \
  TBR_REPLAY_SCRIPT="$TBR_HARNESS/algebra-culling.script" TBR_REPLAY_PRESERVE_FOCUS=1 \
  "$TBR_REPO/build/final-revision/baseline/release-graphics/TsinghuaBikeRush" --traffic-log traffic.csv
```
