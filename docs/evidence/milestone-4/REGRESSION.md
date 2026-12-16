# Milestone 4 regression and performance

The baseline and recovered evidence runs used the Intel MacBook Air with Intel UHD Graphics 617, macOS 14.8.9, Apple Clang 16, CMake 4.5.1 and Raylib 5.5. The clean Release build and standalone launch succeeded. [Baseline CTest](../../../build/m4-evidence/baseline-ctest.log) · [Release build](../../../build/m4-evidence/release-build.log) · [Standalone launch](../../../build/m4-evidence/standalone/launch.log)

## Gameplay and persistence

- CTest passed 1/1 in [Release](../../../build/m4-evidence/release-ctest.log), [graphical Debug](../../../build/m4-evidence/debug-ctest.log) and [Raylib-free Debug](../../../build/m4-evidence/simulation-ctest.log). The [existing suite](../../../tests/simulation_test.cpp) exercises steering, acceleration, braking, fixed simulation steps, health, collisions, score awards, rank thresholds, moving traffic, bump timing, both save formats and relock behavior.
- The two attentive policies finished each route. The three unattended policies failed each route. In the recorded finishes, Algebra took 40.308 s and scored 3,933, and Lunch took 54.458 s and scored 7,810. The postcard preserved the finish clock and score. The separate clean runs reached Algebra in 42.76 s for 8,724 and Lunch in 54.63 s for 9,887 with three hearts each. [Route log](../../../build/m4-evidence/final-rides/review.log) · [Clean runs](../../../build/m4-evidence/final-extras/review.log)
- The actual title and menu loop opened both briefings. The fresh run checked that R is ignored during active play, and retry from Pause starts a new countdown. The populated records run cancelled reset and then confirmed it. The isolated persisted save reloaded with neither mission's scores and Lunch locked. The finish replay saved the first Algebra success and later recorded Lunch. [Fresh menus](../../../build/m4-evidence/final-menus/screens) · [Reset/relock](../../../build/m4-evidence/final-unlocked/review.log) · [Finish log](../../../build/m4-evidence/final-rides/review.log)
- Staged timeout and three-hit scenarios reached their respective results in both missions. The Lunch car hit at 85 m and the shuttle hit at 205 m each completed a 5 s rescue with the mission clock held. Separate Algebra motor impact recovered with hearts remaining. The bump fixtures checked 18 and 36 km/h at both authored positions. In the fast fixture speed fell from 10 to 6.5 m/s and lift peaked at 0.694 m. Both bump speeds preserved hearts. [Failure and bump log](../../../build/m4-evidence/final-scenes/review.log) · [Algebra motor recovery sequence](../../../build/m4-evidence/recordings/G-07-algebra-motor.gif)
- The scripted handbook walkthrough used keyboard navigation once inside the handbook. One Q press turned back one lesson, held E did not add page turns, Right changed the native rider and traffic examples, and Escape exited. W during the guide left the riding simulation isolated. The guide runner captured automatically through every lesson with the example selector exercised on both applicable pages. [Scripted menu frames](../../../build/m4-evidence/final-menus/screens) · [Handbook sequence log](../../../build/m4-evidence/final-handbook/review.log)
- Native sizing evidence covers 1280×720 logical with the game-default menu framebuffer, 800×500 in the letterboxed handbook, and 1280×720 logical with 2560×1440 backing pixels in the HiDPI replay modes. Physical keyboard/mouse play, minimum-size HUD layout, Windows and Apple Silicon remain unverified. A direct visual comparison of 2.5D and 3D remains available in the [supplemental views](../../../build/m4-evidence/final-extras/screens), with 3D active by default.

## Frame timing

The baseline and final runs each used the dedicated uncapped benchmark, with 100 samples per scene after warm-up at 1280×720 logical and 2560×1440 backing pixels. Times include the renderer and present step. Targets are ≤16.7 ms median and ≤20 ms p95. [Baseline timing](../../../build/m4-evidence/baseline-benchmark-gui/review.log) · [Final timing](../../../build/m4-evidence/final-benchmark/review.log)

| Scene | Baseline median / p95 | Milestone 4 median / p95 |
| --- | ---: | ---: |
| Algebra ordinary | 13.75 / 23.69 ms | 11.56 / 17.43 ms |
| Algebra congested | 8.86 / 14.85 ms | 8.96 / 14.95 ms |
| Lunch ordinary | 11.71 / 17.50 ms | 10.36 / 17.19 ms |
| Lunch congested | 15.87 / 23.12 ms | 17.00 / 21.54 ms |

Lunch congestion missed the median target by 0.30 ms and the p95 target by 1.54 ms. The increased geometry uses the existing baked campus mesh path. The sampler captures repeated fixed-step segments. Long-session GPU thermals and intermittent shadow artifacts remain unverified.
