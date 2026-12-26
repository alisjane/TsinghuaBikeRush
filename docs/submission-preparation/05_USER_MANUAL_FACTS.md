# User manual facts

## System requirements and build

The game uses C++17, CMake 3.25 or later, and pinned Raylib 5.5. It opens a native graphics window and needs a writable working directory for records. The layout is 1280×720 logical pixels, the window is resizable, and the code sets a 640×360 minimum. No formal CPU, RAM or GPU minimum has been measured. Intel macOS 14.8.9, Apple Clang 16 and CMake 4.5.1 are supported by the recorded tests. Windows x64 instructions are based on the repository preset and remain unverified. [CMake configuration](../../CMakeLists.txt), [presets](../../CMakePresets.json), [startup](../../src/main.cpp), [test results](06_TEST_CASES_AND_RESULTS.md)

On **macOS**, install Apple's Command Line Tools and CMake. Use the commands below from the project or clean source package. `play` is a disposable independent directory for a fresh player. For an existing record, continue launching from the directory used for that record.

```sh
cmake --preset macos
cmake --build --preset macos --parallel 4
ctest --preset macos
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 4
ctest --test-dir build/release --output-on-failure
mkdir -p play
(cd play && ../build/release/TsinghuaBikeRush)
```

On **Windows x64 (unverified)**, use Visual Studio 2022 or Build Tools with Desktop development with C++, the x64 tools, a Windows SDK, and CMake 3.25+. Run from Developer PowerShell for VS 2022.

```powershell
cmake --preset windows
cmake --build --preset windows --parallel 4
ctest --preset windows
cmake --build build/windows --config Release --parallel 4
ctest --test-dir build/windows -C Release --output-on-failure
New-Item -ItemType Directory -Force play | Out-Null
Push-Location play
& ..\build\windows\Release\TsinghuaBikeRush.exe
Pop-Location
```

Graphical configuration fetches the validated Raylib source archive. If access is unavailable, extract the exact archive shown in `CMakeLists.txt`, verify its SHA-256, and configure with `-DFETCHCONTENT_SOURCE_DIR_RAYLIB=/absolute/path/to/raylib-5.5` or the corresponding Windows absolute path. To run tests without a window or Raylib, use `cmake --preset simulation`, `cmake --build --preset simulation`, and `ctest --preset simulation`. [Build targets](../../CMakeLists.txt), [test results](06_TEST_CASES_AND_RESULTS.md)

## Menus, handbook and controls

| Where | Action |
| --- | --- |
| Title | Choose Start Game, How to Play, Records or Exit. Move focus with arrows, W/S or Tab. Enter activates on release. The mouse selects with press and release inside the same button. Esc exits from the title. |
| Missions | Browse with Left/Right or A/D, on-screen arrows, adjacent card or dots. Select Mission opens the briefing. Lunch's selector is disabled until Algebra has a valid best time. Esc or Back returns to the title. |
| Briefing | Choose Start Ride. Three seconds of countdown precede the ride. Esc or Back returns to mission selection. |
| Handbook | Eight spreads cover Controls, Pause, Clock, Hearts, Riders, Traffic, Passes and Junction. Q/E or mouse navigation changes pages. Left/Right changes examples where provided. Tab moves focus, Enter activates, Esc returns to the title. Illustrations play automatically. |
| Ride | A/D or Left/Right steer across the road, W/Up accelerates, S/Down brakes. Hold Space for an emergency stop and release to resume cruise. E rings the silent bell with a two-second cooldown. |
| Pause and ride exit | Esc toggles pause during a live ride. The on-screen pause button also pauses. Resume, Retry and Menu are available from pause. R retries from Pause or Results. M returns to title during ride, pause or results. |
| Cameras | F1 selects projected 2.5D, F2 selects 3D, and 1/2/3 select three 3D perspectives. On macOS use Fn if the key row sends media keys. Arrival and fatal motor scenes use 3D. |
| Finish and first unlock | After parking and dismounting, continue from the postcard with Enter or the button. On first Algebra success, choose Continue on Results, then continue from the Lunch reveal to the mission carousel. |

## Missions, traffic and scoring

| Playable mission | Objective and deadline | Conditions |
| --- | --- | --- |
| Late for Linear Algebra | Reach Sixth Teaching Building, 275 m in 55 s | Available on a fresh profile. An on-time completion unlocks Lunch. Cars or shuttles cost one heart, with a stronger reaction and recovery while hearts remain. |
| Lunch Frenzy | Return to Zijing Canteen, 228 m in 65 s | Approach-triggered junctions at 84, 172 and 205 m. Brake for bumps at 156 and 190 m. A car or shuttle ends the ride with a five-second rescue sequence. |

Ordinary physical contacts cost a heart, reduce speed by 32% and give temporary protection. The third distinct ordinary hit or timeout ends the ride. Close following and signal violations alone do not subtract hearts. Watch leisure riders, fast Late riders, drifting Distracted riders, Social pairs, walkers/groups, delivery e-bikes, racers, other junction riders and occasional motor vehicles. The bell can clear room around an eligible slow rider or walker if there is space. A bump is gentler at or below 18 km/h, and does not take a heart. Waiting during active play uses time; pausing does not. [Game rules](../specifications/GAME_RULES.md)

A qualifying pass earns 100 base points or 160 for a close clean pass. The tracked clean crossing gives 280 base points. These rewards increase the combo, with a maximum ×5 multiplier. Sustaining high speed (at least 9.15 m/s, approximately 33 km/h) for five seconds gives 90 points without that multiplier. A counted hit resets the combo. Arriving adds 1,000, plus 20 per remaining second rounded down, plus 600 for three hearts or 300 for two. Failure retains skill points and ranks F. Successful S/A/B thresholds are 9,500/6,800/3,500 for Algebra and 6,800/4,200/2,600 for Lunch. S requires three hearts, A at least two, and other successful results earn C. A no-hit arrival is shown as Perfect Ride. [Scoring code](../../src/Simulation.cpp)

## Records and troubleshooting

- Records shows each mission’s high score and associated rank separately from its best time. Failed rides cannot improve a timed record. A successful improvement can update one or both values.
- The game reads `bike-rush-algebra-v07.txt` from its working directory. `BIKERUSH 1` time data can unlock Lunch. The writer uses `BIKERUSH 2`. Missing or malformed data loads an empty profile. If a record appears to vanish, first check the directory from which the executable was started.
- Records → Reset Records opens a confirmation. Cancel returns to the records view without changing the file. Confirm clears Algebra and Lunch and relocks Lunch, while retaining legacy slots. If a reset fails, the current records stay in memory. If writing a ride result fails, the results screen signals the error and the updated value may be available for the current session only.
- In a separate working directory, optionally launch with `--traffic-log PATH` to capture traffic diagnostics. Keep log output and disposable recordings outside the personal play directory.
- If CMake cannot find the compiler, verify `clang++ --version` on macOS or launch the Visual Studio developer shell on Windows. Confirm CMake 3.25+ and check Raylib download or local archive access. Apple OpenGL deprecation warnings can appear. Reduced display scale or the F1 view can be tried if the 3D scene feels slow, although this does not establish a frame-rate guarantee.
- The campus interprets landmarks and compresses distances. Lunch congestion misses the recorded timing targets. The legacy simulation modes are unavailable through the menu. [Record code](../../src/Records.cpp), [entry point](../../src/main.cpp), [timing report](../evidence/final-corrective/REPORT.md#performance-and-owner-acceptance)
