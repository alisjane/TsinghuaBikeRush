# Milestone 5.2 native review

The local corrective branch and GitHub’s matching ref began at `2d676f367efeda35419d91f0475754e9114b88db`. The current implementation is a local working-tree revision. The graphical builds use C++17 and the pinned Raylib 5.5 source. The graphics-free tests build separately with C++17. Evidence and isolated test records live under the ignored build directory. [Acceptance register](ACCEPTANCE.md) · [Code and storage audit](STORAGE_AND_CODE_AUDIT.md) · [Academic handoff](../../academic/ACADEMIC_STATUS.md)

| Evidence | Capture method |
| --- | --- |
| [Before title](../../../build/m5.2-evidence/baseline/app/01-title.jpg), [current title](../../../build/m5.2-evidence/final/algebra-culling/title.jpg), [Auditorium reference](../../../build/m5.2-evidence/reference/auditorium-photograph.jpg) | Standalone native windows driven through Raylib input states and the game’s ordinary title path. |
| [Menu and handbook captures](../../../build/m5.2-evidence/final/menus-verified/), [Pointer checks](../../../build/m5.2-evidence/final/mouse-verified/), [Algebra journey](../../../build/m5.2-evidence/final/algebra-culling/), [Lunch journey](../../../build/m5.2-evidence/final/lunch-final/) | Standalone Release executable with scripted key and pointer input and a fixed frame clock. Game code handles the menu transitions, traffic, scores and File I/O. |
| [Architecture, riders and cameras](../../../build/m5.2-evidence/final/models/), [collision and rescue fixtures](../../../build/m5.2-evidence/final/scenes/), [motion and signal fixtures](../../../build/m5.2-evidence/final/mechanics/) | Native Raylib renderer and scripted scenarios in the optional `visual_review` target. Some fixtures position actors to isolate a state. |
| [Test logs](../../../build/m5.2-evidence/final/), [benchmark runs](../../../build/m5.2-evidence/final/benchmark/), [seed trials](../../../build/m5.2-evidence/final/seed-results.csv) | CTest, a matched uncapped renderer benchmark, and offline input policies. In the seed CSV, seed `0` denotes the normal default `2026`. |

The native scripted Algebra run reached Teaching Six in **39.21 s**, scoring **6,615 (B)**. It saved the time, showed the postcard and unlocked Lunch Frenzy. The Lunch run opened with that Algebra save and reached Zijing Canteen in **54.40 s**, scoring **6,672 (B)**. Both runs retained one heart. The populated Records screen shows both results after the second run. The separate failure capture uses an unattended input sequence and shows three distinct hits and a fresh retry countdown. [Algebra result](../../../build/m5.2-evidence/final/algebra-culling/algebra-result.jpg) · [Lunch result](../../../build/m5.2-evidence/final/lunch-final/lunch-result.jpg) · [Saved Records screen](../../../build/m5.2-evidence/final/lunch-final/records.jpg) · [Isolated save](../../../build/m5.2-evidence/final/lunch-final/bike-rush-algebra-v07.txt)

Both journeys logged zero removals of an actor flagged as visible at its preceding traffic sample. Rows tagged `player` store the current position at the sample and use ID `0`. Arrival times above come from the saved records. [Algebra trace](../../../build/m5.2-evidence/final/algebra-culling/traffic.csv) · [Lunch trace](../../../build/m5.2-evidence/final/lunch-final/traffic.csv)

The 126-second native demo follows launch, handbook, both complete rides, the unlock and populated Records. Lunch starts in a second app session using the isolated Algebra save. The encoded 640×360 video was decoded and inspected at seven points, including the corrected Lunch result and final Records screen. [Demo MP4](../../../build/m5.2-evidence/final/Tsinghua-Bike-Rush-M5.2-verified.mp4) · [Video decoding log](../../../build/m5.2-evidence/final/verified-decode.log) · [Before and after comparison sheet](../../../build/m5.2-evidence/final/native-comparison.jpg)

The baseline uses the original commit above. The matched title and handbook comparisons use a 1280×720 logical canvas and 2560×1440 backing pixels. The small-window captures use a 640×480 logical window with letterboxing. The final binary produced both ride replays and timing runs. The menu, failure, reset and model fixtures also include earlier captures from the same review cycle, before the final canteen culling and time-bonus precision fix. [Capture checksums](../../../build/m5.2-evidence/final/artifacts.sha256) · [Source snapshot checksums](../../../build/m5.2-evidence/preflight/current-source.sha256) · [Earlier build identities](../../../build/m5.2-evidence/preflight/binaries-before-culling.log)

### Reproduction

From the repository root, use the preset commands in the manual or the separate verification build directories below. The review runs reused the pinned Raylib 5.5 source already cached in the local workspace. Initial CMake downloads also verify the archive hash.

```sh
cmake -S . -B build/m52-release -DCMAKE_BUILD_TYPE=Release -DBUILD_VISUAL_REVIEW=ON
cmake --build build/m52-release --parallel 4
ctest --test-dir build/m52-release --output-on-failure
cmake -S . -B build/m52-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/m52-debug --parallel 4
ctest --test-dir build/m52-debug --output-on-failure
cmake -S . -B build/m52-simulation -DCMAKE_BUILD_TYPE=Debug -DBUILD_GRAPHICS=OFF
cmake --build build/m52-simulation --parallel 4
ctest --test-dir build/m52-simulation --output-on-failure
```

The two graphical verification builds supplied `-DFETCHCONTENT_SOURCE_DIR_RAYLIB="$PWD/build/macos/_deps/raylib-src"` to reuse the local Raylib source. The offline trial driver is a temporary review tool. Compile it with `clang++ -O2 -std=c++17 -I include build/m5.2-evidence/tools/drive_policy.cpp src/Simulation.cpp -o build/m5.2-evidence/tools/drive_policy` and run it with `seeds`. Algebra completed 28/30 with one attentive policy, 22/30 with the other, and 30/30 with either. Lunch completed 30/30 with policy 4 on its fixed authored traffic. All three unattended policies failed all trials on each route. [Trial CSV](../../../build/m5.2-evidence/final/seed-results.csv)

The standalone verification used an external macOS harness that sets Raylib input states and captures the actual backbuffer. The game binary follows `main` and writes through `Records::save`. The final Lunch replay keeps scripted input focused in the harness for repeatability. The app’s default run uses its real clock. The optional renderer checks use `visual_review --benchmark --hidpi`, `--milestone-5.2 --hidpi`, `--scenes --hidpi` and `--mechanics --hidpi` from isolated directories. [Release launch](../../../build/m5.2-evidence/final/release-final-app/run.log) · [Debug launch](../../../build/m5.2-evidence/final/debug-final-app/run.log) · [Script sources](../../../build/m5.2-evidence/tools/) · [Binary SHA-256 and dependencies](../../../build/m5.2-evidence/preflight/binaries.log)

The same macOS preset can be run natively on Apple Silicon. On Windows x64, use `cmake --preset windows`, `cmake --build build/windows --config Release`, and `ctest --test-dir build/windows -C Release --output-on-failure`, then launch `build/windows/Release/TsinghuaBikeRush.exe`. These platform checks are pending.

### Frame timing

The benchmark ran uncapped on Intel UHD Graphics 617 with macOS 14.8.9, Apple Clang 16 and CMake 4.5.1. Each scene used seed 2026 and 100 measured frames after 20 warmup frames at 1280×720 logical and 2560×1440 backing pixels. Samples include submission and presentation. Values are median / p95 in milliseconds. The targets are 16.7 / 20 ms. [First baseline](../../../build/m5.2-evidence/final/benchmark/baseline-quiet/run.log) · [Baseline repeat](../../../build/m5.2-evidence/final/benchmark/baseline-repeat/run.log) · [Final run 1](../../../build/m5.2-evidence/final/benchmark/final-1/run.log) · [Final run 2](../../../build/m5.2-evidence/final/benchmark/final-2/run.log)

| Scene | Baseline repeat | Final run 1 | Final run 2 |
| --- | ---: | ---: | ---: |
| Algebra ordinary | 13.00 / 16.74 | 12.55 / 17.85 | 13.12 / 18.58 |
| Algebra congested | 9.17 / 15.40 | 8.77 / 20.75 | 9.28 / 21.92 |
| Lunch ordinary | 12.32 / 17.16 | 10.35 / 14.82 | 10.46 / 17.04 |
| Lunch congested | 17.56 / 21.34 | 16.87 / 31.94 | 16.38 / 18.48 |

Caching the curved shell and culling off-screen canteen geometry reduced Lunch congestion median from 19.28 ms in the pre-culling repeat to 16.38–16.87 ms. Lunch met both targets in the second final run. Tail latency remains variable in Lunch, and Algebra congestion missed the p95 target in both final runs. Algebra’s congested renderer submission p95 measured 8.19–8.47 ms; most of that scene’s tail was in presenting frames. The earlier baseline and intermediate first runs also had presentation spikes. [Pre-culling repeat](../../../build/m5.2-evidence/final/benchmark/current-repeat/run.log)

### Architecture and camera

The Great Auditorium comparison checks the shallow dome and brick drum, the four-column portico, the three arched doors and the sundial on the same lawn axis. The native scene compresses the distance from the sundial to the entrance. [Tsinghua Auditorium](https://www.arts.tsinghua.edu.cn/en/info/1124/1623.htm) · [University sundial description](https://www.tsinghua.edu.cn/info/1966/76622.htm)

The central photograph on page 3 shows the curved glazing, cream bands, rectangular entrance and piers, circular detail and gold sign of Zijing Canteen. The native version uses four above-ground bands and a compressed residential plaza. [Qiuzhen College facade photograph](https://qzc.tsinghua.edu.cn/__local/3/9D/AB/59182724835631861034FFE3594_40445C51_8A6DEA.pdf#page=3) · [Dining guide](https://www.tsinghua.edu.cn/ysfwzx/info/1004/1007.htm) · [Local photograph](../../../build/m5.2-evidence/reference/canteen-photograph.jpg)

Teaching Six uses the university’s description of the three wings, quarter-circle C wing, axial and sunken plazas, gallery and five retained pines. The admissions plan places the A and shared B/C entrances on different sides of the diagonal passage. The game keeps its approved arrival coordinates and presents a provisional approach-facing entrance. The remaining reference is a curb-level, straight-on image or panorama looking along the chosen Algebra approach toward the doors, with both bordering wings visible. [University description](https://www.tsinghua.edu.cn/info/1360/1410.htm) · [Entrance plan](https://yz.tsinghua.edu.cn/__local/F/70/20/3D9B71E19510928A1DE22AF5150_957DC86E_105469.pdf#page=5) · [Gallery photograph](https://beijingcitylab.org/tsinghuafinder/place-sixth-teaching-court.html)

Gameplay retains its approved nominal 60° view with combined junction pullback and charging zoom. The 65°, 60° and 55° matches use the same simulated approach, projected scale and logical canvas. They measure 65.08°, 60.09° and 55.11° below horizontal, with 27.81° vertical field of view and a 1.91 m junction lift. Native sign-off on a lower setting remains an owner decision. The local Windows x64 and Apple Silicon build/run checks, physical controls and human difficulty target also remain open. [Matched camera captures](../../../build/m5.2-evidence/final/camera-comparison.jpg) · [Landmark comparison](../../../build/m5.2-evidence/final/landmark-comparison.jpg)
