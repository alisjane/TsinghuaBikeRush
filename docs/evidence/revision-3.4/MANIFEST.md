# Revision 3.4 native verification

The baseline is `afcfa09` on `corrective/two-mission`. The revised captures are from the working tree on that commit. The approved-build captures use the December 16 selections of 60°, combined junction pullback and charging zoom, and Canteen B. [Executable hashes](../../../build/revision-3.4/evidence/approved/binary-sha256.txt)

The six named attachments were accessible as standalone files. The exact `TBR_Codex_Handoff` directory and the separately referenced project PDF were unavailable in the supplied locations. The named 3.4 specification and workshop govern this implementation. The 2.5 workshop, 2.7 delta, older handoff archive and repository design records supply earlier decisions and context. There are no workshop controls or external assets in the game.

## Build and run

- Intel MacBook Air, 1.6 GHz Core i5, 8 GB, Intel UHD Graphics 617, macOS 14.8.9, Apple Clang and Raylib 5.5. Matched captures and benchmark use 1280×720 logical and 2560×1440 physical pixels unless labeled otherwise. [Release build and CTest](../../../build/revision-3.4/evidence/approved/release-ctest.log) · [Debug CTest](../../../build/revision-3.4/evidence/approved/debug-ctest.log) · [Raylib-free Debug CTest](../../../build/revision-3.4/evidence/approved/simulation-ctest.log)
- Opened the standalone Release executable and captured the OpenGL initialization log. The optional review target then drove the actual menu, simulation and renderers with repeatable input, in isolated save directories. Windows x64, Apple Silicon and physical controller or keyboard play sessions remain unverified. [Standalone launch](../../../build/revision-3.4/evidence/approved/standalone/launch.log) · [Native job results](../../../build/revision-3.4/evidence/approved/native-exit-codes.txt)
- The baseline build and simulation passed before edits. The baseline review captured title states, both briefings, the former six pages, records, both failures and both bumps. [Baseline CTest](../../../build/revision-3.4/evidence/baseline/ctest.log) · [Baseline stills](../../../build/revision-3.4/evidence/baseline/native-menus/screens) · [Baseline rescue and bump frames](../../../build/revision-3.4/evidence/baseline/native-scenes/clips)

## Screens, motion and regression coverage

The 49.20-second demo assembles the native capture sequence from the approved build. The route GIFs retain their original replay pace, and the shorter demo condenses those rides. Decoding verified a 1280×720, 15 FPS file with no audio track. [Submission MP4](../../../submission/evidence/revision-3.4/Tsinghua-Bike-Rush-Revision-3.4.mp4) · [Algebra recording](../../../build/revision-3.4/evidence/approved/recordings/algebra-route.gif) · [Lunch recording](../../../build/revision-3.4/evidence/approved/recordings/lunch-route.gif) · [Decode verification](../../../build/revision-3.4/evidence/approved/video-verify.log)

| Scope | Actual native evidence | What to check |
| --- | --- | --- |
| UI-01 through UI-08 | [Approved-build sheet](../../../submission/evidence/revision-3.4/approved-build.jpg) · [Workshop beside game](../../../build/revision-3.4/evidence/final/sheets/workshop-interface.jpg) · [Menus and eight chapters](../../../build/revision-3.4/evidence/approved/menus/screens) · [Unlocked, populated and reset](../../../build/revision-3.4/evidence/approved/unlocked/screens) | Title hover and press, locked and unlocked carousel, both distinct story scenes, all lessons, active retry binding, pause and countdown, 800×500 window, empty and populated scores, cancel and relock. |
| UI-07, G-03 and G-04 | [Both HUDs, bell comparison and four junctions](../../../build/revision-3.4/evidence/approved/mechanics/screens) · [Signal, bell and HUD recordings](../../../build/revision-3.4/evidence/recordings) | Match approach positions and input. Cruising, charge, brake and recharge use gameplay data. In matched bell scenes, the leisure rider moved from 0.080 m to 1.019 m laterally. The distracted rider finished at −0.999 m with either input. Green, amber and red use the movement schedule. |
| UI-09 through UI-11 | [Prior endings comparison](../../../build/revision-3.4/evidence/final/sheets/endings.jpg) · [Route finishes and unlock frames](../../../build/revision-3.4/evidence/approved/rides/clips) · [Connected finish recording](../../../build/revision-3.4/evidence/recordings/finish-and-unlock.gif) | Postcard follows the dismount and walk. Result keeps the exact finish clock and score. First Algebra result shows Continue, then the crowd rises and reveals the Lunch unlock. Saved progress determines whether another unlock is offered. |
| G-01, G-02, G-05, G-06 | [Both full route replays](../../../build/revision-3.4/evidence/approved/rides/review.log) · [Route and delivery frames](../../../build/revision-3.4/evidence/approved/rides/clips) · [Clean runs and supplemental checks](../../../build/revision-3.4/evidence/approved/extras/review.log) | Authored delivery overtakes kick up lingering dust during movement. The three unattended strategies fail in both missions. Two attentive strategies finish both. Additional clean input policies finish Algebra in 42.76 s with 8,724 points and Lunch in 54.63 s with 9,887 points. Both preserve all three hearts. The earlier no-hit fixture was revised and rerun after the new traffic changed its outcome. These are scripted results. Player difficulty remains for owner review. |
| G-07 and failure screens | [All failure stills and clips](../../../build/revision-3.4/evidence/approved/scenes) · [Normal motor recoil and recovery](../../../build/revision-3.4/evidence/recordings/normal-motor.gif) · [Hard shuttle rescue](../../../build/revision-3.4/evidence/recordings/shuttle-rescue.gif) | Car rescue at 85.00 m and shuttle rescue at 205.00 m each lasted 5.00 s with a frozen mission clock. Slow bumps peaked at 0.065 m and retained 5.00 m/s. Fast bumps peaked at 0.694 m and fell from 10.00 m/s to 6.50 m/s at both locations. Bumps preserved all hearts. |
| Save and progression | [CTest](../../../build/revision-3.4/evidence/approved/release-ctest.log) · [Reset/relock run](../../../build/revision-3.4/evidence/approved/unlocked/review.log) · [Finish register](../../../build/revision-3.4/evidence/approved/rides/review.log) | Both save formats, pairing score and rank, independent time, failure rejection, reset protection and persisted relock. The replay builds use their own files. |
| Simulation regressions | [Test source](../../../tests/simulation_test.cpp) | Controls, zero-speed braking and dust expiry, pause and fixed clocks, stable route patterns, active crossings, amber durations, yielding/non-yielding and occupied gaps, ordinary and motor impacts, bumps, score, ranks and File I/O. |

The paired workshop images use the final HTML with its approved variants. Illustrative 2D design figures, fonts and sample scores differ from the rendered procedural assets and real score. A 3 out of 5 owner rating applied to the first interface pass. The final pass adjusted title scale and tickets, motif scale, the timer and score, success placement, and unlock crowd density. The owner also rated the campus and gameplay milestone 3 out of 5. Overall visual sign-off remains open.

## Approved choices and remaining review

- **Canteen.** The owner selected B on December 16. It is rounder and slightly taller at the piers. The working build uses B for the approach, dioramas, records and postcards. Both use the same procedural construction of continuous bands, glazing, center feature and entrance sign. The photo supports the frontage and symmetry. The rear, depth and roof outline are modeled candidates. At the very close gameplay angle, the roof edge and some upper facade details leave the frame. [Photo comparison](../../../build/revision-3.4/evidence/final/sheets/canteen.jpg) · [University-authored renovation](https://www.thepaper.cn/newsDetail_forward_15485032) · [Front photograph](https://news.sina.com.cn/c/2021-11-21/doc-iktzqtyu8578667.shtml)
- **Camera.** The owner selected 60° and the combined camera behavior on December 16. The active camera smoothly gains up to 2 m of height near junctions while charging can narrow the field of view by up to 6.5%. The matching comparison shots use the same player position and starting lens at 65°, 60° and 55°. Projected horizontal scale and height are in the comparison log. The approved playback records approach, full pullback, and return. [Camera sheet](../../../build/revision-3.4/evidence/final/sheets/cameras.jpg) · [Measurements](../../../build/revision-3.4/evidence/final/comparisons/review.log) · [Approved camera recordings](../../../build/revision-3.4/evidence/approved/recordings) · [Pullback and return measurements](../../../build/revision-3.4/evidence/approved/approved-camera/review.log)
- **Mascot and lighting.** Current bodies and lighting remain live. The matched review compares a more compact body and a warm directional, rim and exponential-fog treatment. The lighting candidate runs in the existing pass. It was timed at matched views. The shots show a subtle color shift. The mascot and lighting choices remain open. [Close-ups and matched lighting](../../../build/revision-3.4/evidence/final/sheets/light-and-mascots.jpg)
- **Traffic.** Confirm the added Normal crossing waves and Hard near-zebra crowds in play. The signal cycles, side-arm paths and bell range are specified and testable. Final gap timing, comic cadence and perceived difficulty still need owner playtesting. [Signals and traffic review](../../../build/revision-3.4/evidence/approved/mechanics/screens)
- **Landmarks.** The Second Gate has a joined three-arch stone facade and its procedural plaque. The title shows an avenue. Teaching Six and Zijing share assets between the carousel, route, records and postcard. [Second Gate reference](https://www.tsinghua.edu.cn/info/1360/1397.htm) · [Native gate frame](../../../build/revision-3.4/evidence/final/comparisons/screens/W-01-second-gate.png)

## Frame timing

Release, uncapped native frames, 20 warm-up frames and 100 measured frames per section. The comparison uses the same logical and backing resolutions and ordinary/congested route sections. Traffic behavior affects the set of visible actors, and these samples do not isolate GPU cost.

| Scene | Baseline median / p95 | Revision 3.4 median / p95 |
| --- | --- | --- |
| Algebra ordinary | 16.53 / 39.71 ms | 11.84 / 17.01 ms |
| Algebra congested | 13.75 / 57.22 ms | 8.73 / 13.39 ms |
| Lunch ordinary | 12.09 / 18.59 ms | 10.69 / 17.91 ms |
| Lunch congested | 16.68 / 21.62 ms | 14.86 / 20.13 ms |

All four median samples meet 16.7 ms. Lunch congestion missed the 20 ms p95 target by 0.13 ms in the approved-build sample. Candidate-lighting timings use a separate fixed pose and should be compared within that run. [Baseline timing log](../../../build/revision-3.4/evidence/baseline/native-benchmark/review.log) · [Revision 3.4 timing log](../../../build/revision-3.4/evidence/approved/benchmark/review.log)

## Reproduce

Configure the existing CMake project with `-DBUILD_VISUAL_REVIEW=ON`. From a fresh evidence directory, run its `visual_review` executable with `--menus`, `--unlocked`, `--rides`, `--scenes`, `--mechanics`, `--comparisons`, `--approved-camera`, `--benchmark` or `--extras`. Each invocation should have its own working directory. The optional review program uses the production screen drawing and simulation. The workshop screenshots are labeled separately.

## Changed files

| Area | Files |
| --- | --- |
| Build and app flow | `CMakeLists.txt`, `src/main.cpp` |
| Menus and handbook | `include/ArcadeUi.h`, `include/Presentation.h`, `src/Presentation.cpp`, `include/Handbook.h`, `src/Handbook.cpp` |
| World, models, camera and effects | `include/Renderer.h`, `src/Renderer.cpp` |
| Traffic and player mechanics | `include/Simulation.h`, `src/Simulation.cpp` |
| Verification | `tests/simulation_test.cpp`, `tests/visual_review.cpp` |
| Requirements and defense | `IMPLEMENTATION_CHECKLIST.md`, `README.md`, `docs/README.md`, `docs/specifications/DESIGN_LOCK.md`, `GAME_RULES.md`, `VISUAL_SPEC.md`, `PROGRESS.md`, `docs/academic/ACADEMIC_STATUS.md`, `docs/academic/REVISION_3.4_HANDOFF.md`, this register |
| Submission evidence | `submission/evidence/revision-3.4/approved-build.jpg` and `Tsinghua-Bike-Rush-Revision-3.4.mp4` |
