# Tsinghua Bike Rush · V0.4

A silent C++17 cycling game with four timed missions and an endless mode across five procedural Tsinghua campus zones. Three distinct collisions end a ride.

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

For the V0.4 Intel Release build, run these commands from the project root.

```sh
cmake -S . -B build/macos-v04-release -DCMAKE_BUILD_TYPE=Release
cmake --build build/macos-v04-release --parallel 4
ctest --test-dir build/macos-v04-release --output-on-failure
./build/macos-v04-release/TsinghuaBikeRush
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
| A / D or Left / Right | Tap to change one lane. Hold to keep steering, then release to align to a lane. |
| W / S or Up / Down | Accelerate / brake while held |
| 1 / 2 / 3 | Compare weak, default, and strong perspective in 3D |
| R | Retry the current ride |
| M / Esc | Return to the main menu while riding |
| Up / Down and Enter | Select a menu option |

On Macs with media keys enabled, press **Fn+F1** or **Fn+F2**. The game starts in provisional 3D at 75° elevation and 29.2° vertical FOV. The three lenses preserve target-plane scale while changing perspective. The 2.5D view shares the route and HUD.

## Routes, traffic, and timing

| Mission | Destination | Distance | Deadline |
| --- | --- | ---: | ---: |
| Late for Class | Sixth Teaching Building | 566 m | 90 s |
| Lunch Rush | Qingfen Canteen | 636 m | 100 s |
| Campus Crossing | Second Gate | 782 m | 120 s |
| Dinner Rush | Zijing Canteen | 640 m | 100 s |
| Endless Ride | Continuous campus loop | Unlimited | None |

- Steering, speed, camera follow, countdown and traffic advance on the same 120 Hz clock. Frames above 250 ms contribute 250 ms of simulation time. The rider starts at 24 km/h and tops out at 36 km/h. Hold accelerate to regain speed after braking or a collision.
- Encounter groups are seeded and placed ahead in 72 m sections. Traffic follows local riders, reacts to braking or pedestrians, and uses gaps to pass. The collision event identifies the involved character. The presentation runs the wobble or final tip independently of the gameplay clock.
- Each valid collision reduces player speed by 32% and grants 1.1 s of protection. Continuous contact remains one hit. The third hit ends simulation movement, then the final tip plays before the result overlay.
- Personal bests are stored as versioned plain text in `bike-rush-records.txt` in the launch directory. Version 1 begins with `BIKERUSH 1`, followed by four mission best times, endless distance in metres, and endless survival time in seconds. Zero represents an unset best.
- The five-floor Zijing dorms are stylized from [residential facade photography](https://www.sohu.com/a/205749690_100029023). For the new zones, architectural studies used the [Sixth Teaching Building](https://slide.edu.sina.com.cn/image_11_264_32.html), [Second Gate](https://www.xinhuanet.com/2021-04/26/c_1127374874.htm), [Qingfen Canteen](https://news.sina.com.cn/c/2020-08-30/doc-iivhvpwy3850836.shtml), and [Zijing Canteen](https://www.amap.com/place/B0FFF4NS7W). Geometry and gate lettering are generated in code.

## Checkpoint 1 notes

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
