# Tsinghua Bike Rush

Ride through a miniature Tsinghua campus and reach class before time runs out. Finish **Late for Linear Algebra!** once to unlock **Lunch Frenzy**. The title screen has a **How to Play** handbook.

## What you need

- CMake 3.25 or newer and a C++17 compiler.
- On macOS, have the Xcode Command Line Tools available.
- On Windows x64, use Visual Studio 2022 with **Desktop development with C++**.

Raylib 5.5 and its licenses are in `vendor/raylib-5.5`. The macOS and Windows build commands use the bundled dependency and can run offline once your compiler and CMake are set up. This package was verified on Intel macOS.

## Build and run

Extract the ZIP and open a terminal in `TsinghuaBikeRush_Source`.

**macOS**

```sh
cmake --preset macos
cmake --build --preset macos --parallel 4
ctest --preset macos
./build/macos/TsinghuaBikeRush
```

**Windows x64 (PowerShell)**

```powershell
cmake --preset windows
cmake --build --preset windows --parallel 4
ctest --preset windows
.\build\windows\Debug\TsinghuaBikeRush.exe
```

Keep using the same writable launch folder so the game can find `bike-rush-algebra-v07.txt` when you play again. To clear the two mission records and relock Lunch, use **Records → Reset Records** and confirm.

## Controls

| Keys | Action |
| --- | --- |
| A/D or Left/Right | Steer |
| W/S or Up/Down | Accelerate or brake |
| Space | Emergency brake |
| E | Ring the bell |
| Esc | Pause or resume |
| R | Retry from Pause or Results |
| M | Return to the title |
| F1 / F2 | Switch to projected 2.5D or native 3D |
| 1 / 2 / 3 | Choose weak, default or strong 3D perspective |

Use the mouse or keyboard to navigate menus. While riding, the bike moves forward on its own.

## Run the tests without a game window

```sh
cmake --preset simulation
cmake --build --preset simulation --parallel 4
ctest --preset simulation
```

The tests exercise movement, mission rules, traffic, scoring and record files.

## Source and AI assistance

`Simulation` updates movement, traffic and mission results. `Renderer` draws the scene, `Handbook` handles the in-game guide, and `Records` loads and saves local results. The source is based on commit `b8e099b`, which includes the corrected East Sports Field orientation.

The student team supplied the game concept, requirements, design choices and feedback. ChatGPT and Codex provided substantial assistance with C++ implementation, procedural art and animation, the interface, build setup, debugging, tests, replay verification and documentation. AI-generated and AI-modified code is included. Codex also assisted with the field correction and source packaging.
