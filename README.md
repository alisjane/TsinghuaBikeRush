# Tsinghua Bike Rush

A silent C++17 arcade cycling game. Reach Sixth Teaching Building in 55 seconds to unlock the harder 65-second ride to Zijing Canteen. Three ordinary collisions end the ride. A car or shuttle costs one heart in Algebra and ends Lunch Frenzy immediately. The main menu includes an eight-lesson interactive handbook and independent high-score and best-time records for both missions.

The December 26 corrective branch has a [review report and native comparisons](docs/evidence/final-corrective/REPORT.md). The earlier revision is documented in the [native review](docs/evidence/final-revision/FULL_GAME_REVIEW.html), [academic compliance audit](docs/evidence/final-revision/ACADEMIC_AUDIT.md), and [submission index](docs/evidence/final-revision/SUBMISSION_INDEX.md).

## Before you build

- **macOS** — Install Apple Command Line Tools and CMake 3.25 or later. Use the Kitware CMake installer or an existing installation. In Terminal, confirm that `clang++ --version` and `cmake --version` work.
- **Windows** — Install Visual Studio 2022 Community or Build Tools with the **Desktop development with C++** workload, the MSVC x64 toolchain, and a Windows SDK. Open **Developer PowerShell for VS 2022** and confirm that `cmake --version` shows 3.25 or later. Use the Kitware CMake installer if the Visual Studio installation lacks a suitable version.
- Open your terminal in the folder containing this README. The first graphical configure needs access to `codeload.github.com`. CMake downloads the Raylib 5.5 source archive, verifies its SHA-256 checksum, and builds it with the project. Subsequent builds reuse the downloaded source in that build folder. A separate Raylib or Homebrew installation is unnecessary.

## Build, test, and play

### macOS

```sh
cmake --preset macos
cmake --build --preset macos --parallel 4
ctest --preset macos
./build/macos/TsinghuaBikeRush
```

For the Release build, run these commands from the project root.

```sh
cmake -S . -B build/final-release -DCMAKE_BUILD_TYPE=Release
cmake --build build/final-release --parallel 4
ctest --test-dir build/final-release --output-on-failure
./build/final-release/TsinghuaBikeRush
```

The macOS presets use Apple Clang with Unix Makefiles. Raylib may print warnings about its CMake policy version and Apple's OpenGL deprecation.

### Windows x64

```powershell
cmake --preset windows
cmake --build --preset windows --parallel 4
ctest --preset windows
.\build\windows\Debug\TsinghuaBikeRush.exe
```

The preset selects Visual Studio 2022, and the build and test presets select Debug. If CMake cannot find Visual Studio, check the installed C++ workload in Visual Studio Installer. If a configure step fails while downloading Raylib, check access to GitHub and rerun the configure command.

### Simulation tests only

These commands use your system's default CMake generator and build without graphics or network access.

```sh
cmake --preset simulation
cmake --build --preset simulation
ctest --preset simulation
```

## Controls

| Key | Action |
| --- | --- |
| F1 / F2 | Switch to projected 2.5D / 3D |
| A / D or Left / Right | Hold to steer continuously. Release to settle at the current lateral position. |
| W / S or Up / Down | Accelerate / slow while held |
| Space | Emergency stop while held. Release to recover to cruising speed. |
| 1 / 2 / 3 | Compare weak, default, and strong perspective in 3D |
| E | Ring the bell ahead. The indicator refills over two seconds. |
| R | Retry from Pause or Results. |
| Esc / M | Esc pauses or resumes. M returns to the main menu from an active ride, Pause or Results. Pause is also clickable. |
| Up / Down, Tab, Enter | Move menu focus and release Enter to activate. A mouse click activates on release within the same button. |
| Left / Right, then Enter | Browse destinations and open the selected mission briefing. Choose **Start Ride** there to begin. |
| Handbook | Q / E turns pages, Left / Right selects rider and traffic examples, Tab moves button focus, Enter activates the focused button, and Esc returns to the title. The illustrations play automatically. Mouse tabs and navigation are also available. |
| Enter | Continue from the postcard after parking. On your first Algebra success, Continue on the result opens the Lunch Frenzy reveal. |

On Macs with media keys enabled, press **Fn+F1** or **Fn+F2**. The game starts in 3D at approximately 60° elevation and 29.2° vertical FOV. The camera pulls back near a major junction and can zoom slightly while you charge. The three lenses preserve target-plane scale while changing perspective. The 2.5D view shares the route and HUD.

## Routes, traffic, and timing

Two missions are playable. Choose **Start Game**, browse the destination carousel, and choose **Select Mission** to read the briefing. Late for Linear Algebra is available immediately. Finish Algebra once to unlock Lunch Frenzy. Existing valid Algebra records unlock it on startup. Other route rows describe legacy modes kept in the simulation. See [the vertical slice audit](docs/specifications/V07_AUDIT.md) and pass `--traffic-log PATH` when launching to record traffic events.

| Mission | Destination | Distance | Deadline |
| --- | --- | ---: | ---: |
| Late for Linear Algebra! | Sixth Teaching Building | 275 m | 55 s |
| Lunch Frenzy | Zijing Canteen | 228 m | 65 s |
| Don't Keep Them Waiting | Second Gate | 638 m | 90 s |
| Dinner Emergency | Zijing Canteen | 537 m | 75 s |
| Endless Ride | Continuous campus circuit | Unlimited | None |

- Mission and endless rides read a shared 32-block campus definition. Algebra and Lunch each use an authored list of blocks and an arrival position. Lunch compresses the return trip into a forward ride with a descending block sequence and a final canteen connection. The main riding corridor is a compressed circuit. Side roads carry simulated cyclists at three junctions, and the player rides along the main corridor. See the [Tsinghua campus map](https://www.tuiir.tsinghua.edu.cn/lxwm.htm) and [Great Auditorium reference](https://www.arts.tsinghua.edu.cn/en/info/1124/1623.htm).
- Countdown and pause hold the simulation still. Once a ride is active, movement, traffic, countdown, and camera follow use the 120 Hz simulation. A long frame contributes at most 250 ms of gameplay. Arrival stops the timer before the dismount sequence.
- Lunch traffic repeats on retry. Steer around slow cyclists, leave room for walkers and overtaking delivery e-bikes, and brake before the striped rubber bumps. Parked bicycles sit behind a curb on rider-left. Roll over at up to 18 km/h to minimize the bounce. A fast hit lifts and slows the bicycle while preserving hearts.
- Lunch has a left-side T-junction at 84 m, a right-side T-junction at 172 m, and the four-way Canteen Chaos junction at 205 m. Continue straight through each. The roadside capsule counts down to green on red or amber and to amber on green. Check the crossing before proceeding. Vehicles honk and cyclists ring through silent comic lettering.
- The player's bell can give slower leisure riders and walkers a moment to move aside when space is clear. Watch their reaction before steering. Delivery riders and motor vehicles continue along their paths.
- An ordinary hit costs one heart, reduces speed by 32%, grants 1.1 seconds of protection, and resets the combo. In Algebra, motor impacts cost one heart with stronger recoil and automatic recovery when hearts remain. In Lunch Frenzy, motor impacts trigger the ambulance at the crash site while nearby traffic keeps moving.
- Teaching Six is on the right at the end of the Algebra route. Time and score freeze at the finish, then Mochi parks and walks to the entrance. Each mission opens a postcard before its result.
- Records lead with high score and its associated rank. A faster finish can improve best time independently. Results briefly show NEW RECORD when the score improves or NEW BEST TIME when only time improves. RESET RECORDS requires confirmation and clears both missions’ records and relocks Lunch Frenzy.
- `bike-rush-algebra-v07.txt` in the launch directory stores records. `BIKERUSH 2` keeps the four mission times and two endless values, followed by four score/rank pairs. `BIKERUSH 1` saves keep their times and unlock status and start with empty high scores. A successful improvement writes a temporary file before replacing the previous record. Missing or malformed files start with empty records.
- Geometry uses procedural shapes and cached dorm, canopy and canteen meshes. The gate and Zijing Canteen use stroke-built Chinese lettering. The game loads no external art, fonts or audio.
- The records file needs a writable launch directory. Launch from the project root as shown above to keep using the same records file. A failed save is displayed on the results screen.
- The [Revision 3.4 checklist](IMPLEMENTATION_CHECKLIST.md) tracks implementation against the approved workshop and historical requirements. The [evidence register](docs/evidence/revision-3.4/MANIFEST.md) links build logs, captures, replays and owner-review candidates.
- The [Milestone 5.2 academic handoff](docs/academic/ACADEMIC_STATUS.md) covers the current architecture, algorithms, AI assistance and submission materials. It also links the earlier defense handoff.

The [Milestone 5.2 review](docs/evidence/milestone-5.2/README.md) links the current native captures, test results and review items. The [Milestone 4 review](docs/evidence/milestone-4/README.md) remains available for the prior comparison.

## V0.6 campus connections

| Junction | Campus block | Layout and traffic |
| --- | ---: | --- |
| Residence Crossroads | 7 | Four arms. Opposing side-road bikes cross on offset paths. |
| Library T-Junction | 18 | One side road connects to the library forecourt. Two cyclists turn into the main road. |
| Canteen Junction | 26 | Staggered side arms with a sheltered canteen forecourt. A cyclist crosses and a delivery rider merges. |

Signals cycle through go, prepare, and stop on the fixed-step clock. Red holds approaching cyclists while side-road bikes and pedestrian groups use the opening. The player can wait or ride through an available gap. Only physical contact registers a collision.

The Main Library has one world location at block 19, beside the library junction and along the academic corridor. The 1991 **New Library** is the West/Yifu wing, represented with low red-brick masses in front of a taller rear stack. The historic Old Library has a tiled roof, stepped entrance, and arched windows. The 2016 North/Lee Wenzheng wing uses a pale stone frame, glazed frontage, and recessed entrance. The model compresses the connected compound and courtyard into the shared circuit. Signs use English and Romanized names.

References for the modeled wings and placement are the university’s [Main Library guide](https://lib.tsinghua.edu.cn/newstudentsen/Gtktl/Main_Library.htm), [New Library architecture notes](https://www.tsinghua.edu.cn/en/info/1569/13208.htm), [historic exterior photograph](https://www.tsinghua.edu.cn/sjmt/wx/60.htm), [North Library entrance photograph](https://lib.tsinghua.edu.cn/service/libmonth2016/subpagexxx.html), and [library campus map](https://lib.tsinghua.edu.cn/newstudentsen/PDF/TsinghualibraryGuide2023-dinggao.pdf#page=12).

## Historical Checkpoint 1 notes

- The simulation advances wheel rotation from distance traveled and recycles traffic relative to the player.
- The existing simulation test covers initialization, lane bounds, acceleration, braking, reset, and repeatability. The project previously reported a passing Linux simulation run.
- 3D uses flat primitives and layered contact shadows. The 2.5D view uses a perspective approximation and partial depth ordering. Their geometry and object placement differ. Repeating scenery can pop at section boundaries.
- Collision response, missions, persistence, and the approved final 16-class structure are later work. Assess both views before choosing a renderer or advancing to Checkpoint 2.
- AI assistance for this update covered build setup, a 2.5D ground rendering fix, documentation, and verification. Teammates should be able to explain how the presets, dependency pin, and simulation test work.

## Checkpoint 1 verification

- Intel x86_64 macOS 14.8.9 with Apple Clang 16 and CMake 4.5.1 fetched Raylib 5.5, compiled and linked the prototype, and opened and closed its window using the Intel UHD Graphics 617.
- CTest passed 1 of 1 tests in both the macOS graphical build and the Raylib-free simulation build.
- Captured the same starting simulation state in both renderers. Reversed the 2.5D ground triangles and extended the near edge past the screen bottom to restore the road and sidewalks. The 3D capture shows more facade and balcony detail. The views use opposite horizontal orientation and different framing.
- Windows build and launch, interactive controls, frame rate, and visual acceptance remain unverified.
