# TBR-DR-01 Revision 2.0 visual review

Captured from Raylib 5.5 on Intel macOS 14.8.9 with Intel UHD Graphics 617. The game ran at 1280×720 logical resolution, with a 2560×1440 Retina framebuffer. GIFs are 720 pixels wide. The screenshots show procedural game art. The [approved concept boards](../../../design/TBR-DR-01_Final/VISUAL_INDEX.md) are in the design package.

The menu runner drives the actual main loop with scripted keyboard and pointer input, including a fresh save and an isolated two-mission record fixture. The ride runner drives the actual simulation with deterministic input policies and renders the resulting states with the shipping renderer. The failure runner stages some encounters to exercise specific outcomes. In the vehicle cases it positions the player for the authored turning car and shuttle waves, then runs the simulation through contact and rescue. Three-hit, timeout and bump setups use isolated scenarios.

| Reference | Current captures | Comparison |
| --- | --- | --- |
| V09-A | [Title](screens/S01-title.png), [hover](screens/S01-hover.png), [pressed](screens/S01-pressed.png) | [Baseline title](baseline/title.png) |
| V09-B–D | [Algebra](screens/S02-algebra.png), [Lunch](screens/S02-lunch-unlocked.png), [locked](screens/S03-lunch-locked.png), [Algebra briefing](screens/S04-algebra.png), [Lunch briefing](screens/S04-lunch.png) | [Baseline selector](baseline/missions.png), [baseline briefing](baseline/lunch-brief.png) |
| V10-A | Guide pages [1](screens/S05-page-1.png), [2](screens/S05-page-2.png), [3](screens/S05-page-3.png), [4](screens/S05-page-4.png), [5](screens/S05-page-5.png), [6](screens/S05-page-6.png) | [Baseline models](baseline/guide-models.png) |
| V10-B–C | [Algebra pause](screens/S06-algebra-pause.png), [Lunch pause](screens/S06-lunch-pause.png), [retry](screens/S06-retry-countdown.png), [records](screens/S07-records.png), [empty](screens/S07-empty.png), [reset](screens/S07-reset.png), [cancelled](screens/S07-cancelled.png), [relocked](screens/S03-relocked.png) | [Baseline records](baseline/records.png) |
| V10-D–E | [Algebra success](screens/S08-algebra.png), [Lunch success](screens/S08-lunch.png), [Algebra third hit](screens/S09a-algebra-third-hit.png), [Lunch third hit](screens/S09a-lunch-third-hit.png), [Algebra timeout](screens/S09b-algebra-timeout.png), [Lunch timeout](screens/S09b-lunch-timeout.png), [car result](screens/S09c-car.png), [shuttle result](screens/S09c-shuttle.png), [Perfect Algebra](screens/S08b-algebra-perfect.png), [time-only record](screens/S08b-time-only.png) | [Baseline timeout](baseline/algebra-timeout.png) |
| V11-A | [Canteen approach](screens/ENV-lunch-223.png), [arrival](clips/lunch-arrival.gif), [carousel](screens/S02-lunch-unlocked.png) | [Baseline approach](baseline/canteen-approach.png), [baseline arrival](baseline/canteen-arrival.png) |
| V11-B | [Algebra canopy](screens/ENV-algebra-canopy.png), [Lunch canopy](screens/ENV-lunch-canopy.png), [sports and C Building](screens/ENV-lunch-105.png), [courts](screens/ENV-lunch-114.png), [parking bay](screens/ENV-lunch-128.png), [left T](screens/ENV-lunch-080.png), [right T](screens/ENV-lunch-165.png), [four-way approach](screens/ENV-lunch-199.png) | [Baseline bay](baseline/bicycle-bay.png), [baseline sports](baseline/c-building-field.png) |
| V12-A–B | Delivery in [Algebra](clips/algebra-delivery.gif) and [Lunch](clips/lunch-delivery.gif), [overlapping Lunch calls](screens/FX-calls-lunch.png) | [Baseline pass](baseline/delivery-pass.png), [baseline calls](baseline/concurrent-honk-ring.png) |
| V12-C | Ordinary hit in [Algebra](clips/algebra-hit1.gif) and [Lunch](clips/lunch-hit1.gif), third hit in [Algebra](clips/algebra-hit3.gif) and [Lunch](clips/lunch-hit3.gif), [car rescue](clips/rescue-car.gif), [shuttle rescue](clips/rescue-shuttle.gif) | [Baseline ordinary hit](baseline/ordinary-impact.png), [baseline rescue](baseline/rescue-300.png) |
| V12-D | At 156 m [slow](clips/bump-156-slow.gif) and [fast](clips/bump-156-fast.gif). At 190 m [slow](clips/bump-190-slow.gif) and [fast](clips/bump-190-fast.gif). | [Baseline bump](baseline/speed-bump.png) |

[Algebra full route](clips/algebra-route.gif) and [Lunch full route](clips/lunch-route.gif) show half-second samples from continuous fixed-step playthroughs. The [Algebra arrival](clips/algebra-arrival.gif) and [Lunch arrival](clips/lunch-arrival.gif) continue through the associated results. Effect clips show roughly 6 to 15 frames per simulated second. The sample-based clips document timing and animation stages with no desktop recording or physical input.

## Reproduce

Build the game and the optional review runner with the existing Raylib 5.5 dependency.

```sh
cmake -S . -B build/macos-v07-release -DCMAKE_BUILD_TYPE=Release -DBUILD_VISUAL_REVIEW=ON
cmake --build build/macos-v07-release --parallel 4
ctest --test-dir build/macos-v07-release --output-on-failure
```

Run the review executable in a separate fresh working directory for each argument. Supported runs are `--menus`, `--unlocked`, `--scenes`, and `--rides`. The runner refuses a directory with an existing game save. Use `--algebra` or `--lunch` to restrict the route replay. Use `--extras` for the clean ride, additional records, visibility audit and landmark views. Use `--benchmark` for timing without screenshot readbacks. The executable writes ordered PNGs under `screens/` and `clips/` inside that working directory. The [GIF encoder](../../../../tests/encode_review_frames.m) builds with macOS Clang and ImageIO.

Supplemental captures cover the [projected Algebra view](screens/2D-algebra.png), [projected Lunch view](screens/2D-lunch.png), [Auditorium](screens/ENV-landmark-10.png), [Second Gate](screens/ENV-landmark-16.png), [library](screens/ENV-landmark-19.png), and [Qingfen](screens/ENV-landmark-31.png).

The [runtime register](../../../design/TBR-DR-01_Runtime.md) lists the acceptance IDs, limitations, frame timings and command results. The [binary hashes](tests/binary-sha256.txt) identify the local Release game and capture runner.
