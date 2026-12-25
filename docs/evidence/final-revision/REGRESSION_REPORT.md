# Final revision regression report

Baseline `5c66b88b10b3e212654385059be7307687246017`. The checkout started clean on `corrective/two-mission`. The pre-existing ignored saves and builds were left in place. Fresh build directories are `build/final-revision/baseline` and `build/final-revision/phase1`. All replays used their own working directories and saves. Intel Mac, macOS 14.8.9 build 23J631, Apple Clang 16.0.0, CMake 4.5.1, Raylib 5.5 and Intel UHD 617. Production tests used the normal game `main` and renderer. A local macOS harness supplied keyboard and pointer events at the Raylib boundary and captured the native framebuffer. Launch shots use the default clock. Scripted play uses a fixed 60 Hz frame clock. Human physical play remains pending.

## Build and deterministic state

| Gate | Expected | Baseline | Phase 1 |
| --- | --- | --- | --- |
| Graphics-free Debug | C++17 build and all CTest cases pass. | 1/1 passed | 1/1 passed |
| Graphics-free Release | Same cases under optimization. | 1/1 passed | 1/1 passed |
| Native Debug and visual runner | Game, runner and CTest build. Game opens/closes a native window. | 1/1 passed. Native title and clean close | 1/1 passed. Native title and clean close |
| Native Release and visual runner | Game and runner build, CTest passes, and normal title and ride dispatch work. | 1/1 passed. Native title and both rides | 1/1 passed. Native title, fallback, 3D, pause and retry |
| Compiler token comparison | Source spelling identical after preprocessing, ignoring compiler-reported source locations and whitespace flags. | Frozen source snapshot | [Every project C++ source and header matched in raw compiler token spelling](logs/phase1-tokens.log). The preprocessed translation units matched as well. |
| Fixed-step replay | Exact per-tick match of controls, route state, positions, speeds, IDs, collision/recovery, score, calls, signals, phases and record output. Float bit fingerprints and exact hex-formatted player coordinates use zero tolerance. | [Trace outcomes](logs/baseline-tick-outcomes.log) | 50,678 state rows matched byte for byte. The isolated V2 trace save also matched. [Phase 1 outcomes](logs/phase1-tick-outcomes.log) |

The offline trace uses recorded controls for successful Algebra and Lunch, unattended variants, historical alternate inputs with a different seed, and controlled legacy paths through Preview, Crossing, Dinner and Endless. It writes every sampled tick, including repeated terminal states. Decisions during alternate-seed inputs can differ from their original seed. These trials characterize fixed inputs, so reaching the end of a short plan in riding state is a valid baseline outcome. Native replay timing differs from the offline trace because it goes through the real countdown, UI and frame dispatch. [Trace program and input plans](repro/)

CTest registers one executable containing many separate assertion groups. The result above applies to all these groups. Tests were preserved.

| Cases exercised | Expected assertions |
| --- | --- |
| Movement and emergency braking | Cruise at 24 km/h with a cap of 36. Test steering signs, continuous arcade steering and legacy lane behavior. Check brake priority, emergency stop at both speeds and smooth restart. |
| Fixed step and clocks | Equivalent 30/60 FPS simulations, ordinary frame hitches, 250 ms stall cap, countdown and pause, destination/time limits and freeze. |
| Routes and campus data | Stable landmark identities, destinations align with arrivals. Check Algebra’s seeded traffic and both Lunch T-arms, the bay, bump markers and final four-way. Exercise legacy maps and routes. |
| Traffic and contact | Leader/partner motion, following, left and right passing, player pass and blocked candidate, signals and crossing phases, crossing footprints, fade and retirement, overlap/protection, three-hit loss and fatal motor rescue. |
| Effects and scores | Bell/call cooldown and yields, wheels and crank phase wrapping/travel/stop, bump lift/wobble/speed and no heart loss, qualification, exact time bonus, combos, rank gates. |
| Records | V1 unlock, V2 round trip of independent best time and paired rank/score, invalid/trailing input, successful-only timed updates, reset data. |

## Native workflow and before/after comparison

| Test | Expected | Baseline observed | Phase 1 |
| --- | --- | --- | --- |
| GFX-01 Launch | Draw native Title and shut down cleanly in Debug and Release. | Native launches with Intel UHD 617. | Both standalone windows opened and closed normally. [Debug log](logs/phase1-native-debug-launch.log) · [Release log](logs/phase1-native-launch.log) |
| GFX-02 F1 / F2 | Follow the projected and 3D path in the same ride. | F1 shows projected buildings/actors and F2 re-enters the native view. [Projected](baseline/route/fallback.jpg) · [3D](baseline/route/3d.jpg) | All seven fixed-frame stills and the traffic CSV matched. [Projected](phase1/route/fallback.jpg) · [3D](phase1/route/3d.jpg) · [Pause](phase1/route/paused.jpg) · [Retry](phase1/route/retry-countdown.jpg) |
| GFX-03 Pause, Resume and Retry | The timer freezes, and Esc resumes the ride. Active R is ignored. Paused R starts a fresh countdown. | Pause/Resume/Retry captured in the game. [Pause](baseline/route/paused.jpg) · [Countdown](baseline/route/retry-countdown.jpg) | All seven fixed-frame stills and the traffic CSV matched. [Projected](phase1/route/fallback.jpg) · [3D](phase1/route/3d.jpg) · [Pause](phase1/route/paused.jpg) · [Retry](phase1/route/retry-countdown.jpg) |
| GFX-04 Locked Lunch, Algebra arrival and unlock | Locked Lunch remains unavailable. Algebra clears the entrance, freezes time, walks, shows a card and saves before revealing Lunch. | 39.2083 s, 6,615 B, one heart. Native park, walk, postcard, result and unlock. [Full replay](baseline/algebra-replay.mp4) | The phase 1 Release binary matched the baseline byte for byte. See the baseline replay and phase-specific native checks. |
| GFX-05 Saved unlock and Lunch arrival | Second game loads Algebra save. Lunch opens, both arrive and record correctly. | 54.4000 s, 6,672 B, one heart. Both scores visible in Records. [Full replay](baseline/lunch-replay.mp4) · [Records](baseline/route/records.jpg) | The phase 1 Release binary matched the baseline byte for byte. See the baseline replay and phase-specific native checks. |
| GFX-06 Distinct third hit | Unattended ride fails after separate contacts and can retry. | Ordinary failure and fresh countdown are captured. [Failure](baseline/route/failure.jpg) | The phase 1 Release binary matched the baseline byte for byte. See the baseline replay and phase-specific native checks. |
| GFX-07 Timeout | Space holds zero while time reaches zero and shows timeout result. | Stopped clock and timeout are separate native captures. [Timeout](baseline/route/timeout.jpg) | The phase 1 Release binary matched the baseline byte for byte. See the baseline replay and phase-specific native checks. |
| GFX-08 Pointer and keyboard | Main actions, handbook examples, pointer pause/resume/retry, and keyboard focus operate at shared targets. | Full pointer run and native keyboard fallback replay completed. | The phase 1 Release binary matched the baseline byte for byte. See the baseline replay and phase-specific native checks. |
| GFX-09 Reload, cancel reset, confirm reset | Two missions survive restart. Cancellation preserves them. Subsequent confirmation clears records and relocks Lunch. | Native reload/cancel/reset/relock sequence and V2 save. [Relocked](baseline/route/relocked.jpg) | The phase 1 Release binary matched the baseline byte for byte. See the baseline replay and phase-specific native checks. |
| GFX-10 Native runner | Draw representative phases for mechanics, screens, results, riders, both projections, rescue and destination. | Mechanics, menus, unlocked, and comparisons rendered. The combined high-volume `--rides` export hit the capture wrapper’s 400 s limit during Lunch. Standalone full route evidence completed. | The phase 1 optional visual runner is byte-identical to the baseline. |

Both compiled Release outputs have identical SHA-256 values across phases 0 and 1. Debug has changed source-line metadata. [Release binary identity](logs/phase1-release-identity.log) · [Source metrics](logs/source-metrics.tsv)

## Phase 2 · Refactor parity

| Check | Observed |
| --- | --- |
| CTest | Debug and Release with and without graphics all passed `simulation_test`. The optional visual runner built in both graphics configurations. |
| Fixed-step replay | All 50,678 state rows match `5c66b88` exactly. The terminal V2 fixture has the same bytes. [Outcomes](logs/phase2-tick-outcomes.log) |
| Native Release | Title loaded normally. The F1/F2, pause, resume and retry sequence replayed through the production app. Seven saved JPEGs and the traffic CSV match the native baseline byte for byte. [Image/CSV comparison](logs/phase2-native-comparison.log) · [Native log](logs/phase2-native-fallback.log) |
| Diff | Review isolated movement of existing code and the previous-rider lookup, slot iteration, contact sequence and graphics pass boundaries. [Phase ledger](PHASES.md) · [Patch](repro/phase2-refactor.patch) |

## Phase 3 · Mounted-motion verification

The production app completed the F1/F2, pause and retry script again. Title and the projected F1 image matched byte for byte. The 3D mounted poses changed, and the native traffic CSV matched exactly. Both simulation libraries are byte-identical to phase 2. Debug and Release with and without graphics passed CTest. The native 24 fps probe shows crank cycling while the high-frequency torso movement disappears at the fixed cruise camera. The standalone runner’s fourth pair of speed-bump checks still reported zero heart loss. The slow and fast peaks are 0.065 and 0.694 m, with minimum speeds of 5.00 and 6.50 m/s respectively, the same as the baseline. [Motion evidence](MOTION_REVIEW.html) · [Phase ledger](PHASES.md)

## Phases 3b and 4–4c · Integrated game

The later motion adjustment followed the owner’s request for clearer pedaling. The final scenery uses an eight-lane oval around the rectangular playing field and the owner-selected purple court palette. The owner rated the earlier campus version 1/5, then requested broad curved ends. The latest native Debug and Release build was rerun for launch, both renderers, both complete missions and reset. The pointer, timeout and rescue evidence comes from the prior integrated build, before the court tint update. All four Debug/Release graphics/headless configurations passed `simulation_test`, and the Debug and Release standalone windows both launched and closed. [Graphics Debug](logs/oval-debug-graphics.log) · [Graphics Release](logs/oval-release-graphics.log) · [Headless Debug](logs/oval-debug-headless.log) · [Headless Release](logs/oval-release-headless.log)

The final 50,678 state rows and V2 fixture match the baseline bytes. [Trace checksums](logs/tick-comparison.sha256) · [Final trace outcomes](logs/final-tick-outcomes.log)

| Native workflow | Integrated result |
| --- | --- |
| Algebra from empty records | Completed in 39.2083 s for 6,615 B, one heart. Clock froze, player parked and walked, postcard and result opened, and the reveal unlocked Lunch. The native traffic CSV and save are byte-identical to baseline. [Full ride](final/algebra-replay.mp4) · [Final save](logs/final-native-algebra-culling-records.txt) |
| Lunch with the saved Algebra unlock | Completed in 54.4000 s for 6,672 B, one heart. Verified both side arms, the bay, speed bumps, final junction, canteen walk and populated Records. The native traffic CSV and save are byte-identical to baseline. [Full ride](final/lunch-replay.mp4) · [Final save](logs/final-native-lunch-final-records.txt) |
| Keyboard and pointer, both renderers, pause and retry | Production fallback and pointer scripts completed, with F1/F2, pause, resume and fresh retry countdown. The same input sequences produce the same traffic data. [F1](final/route/fallback.jpg) · [F2](final/route/3d.jpg) · [Pause](final/route/paused.jpg) · [Retry](final/route/retry-countdown.jpg) |
| Failure and reset | Production unattended third-hit loss and timeout scenes completed, as did record reload, reset cancel and reset confirm. Reset save matches the baseline, and the zeroed file relocks Lunch. [Third hit](final/route/failure.jpg) · [Timeout](final/route/timeout.jpg) · [Relocked](final/route/relocked.jpg) |
| Records write failure | A directory at the temporary save path blocked the write in a disposable game directory. After confirming reset, the native Records screen displayed the error, and the two previous records and file bytes were intact. This specifically covered reset-write failure. [Error still](final/route/reset-save-error.jpg) · [Native log](logs/final-native-save-failure.log) |
| Handbook pages and examples | Latest production window showed all eight pages, selected six rider examples and four traffic examples, and returned to Title. Continuous full-length animation export reached a wrapper limit on the baseline. The page and selector checks cover sampled animation frames. [Baseline pages](baseline/handbook/) · [Revised pages and examples](final/handbook/) · [Native log](logs/final-native-handbook-pages.log) |
| Rare native scene fixtures and optional replays | Final car/shuttle rescue, ordinary hit and both low/high bump checks rendered. Fresh separate `--algebra` and `--lunch` exports completed with the phase 3 renderer after the baseline combined export reached its wrapper time limit. Both isolated runner missions had successful strategies. [Final scenes log](logs/final-native-scenes.log) · [Algebra runner](logs/phase3-native-algebra-runner.log) · [Lunch runner](logs/phase3-native-lunch-runner.log) |
| Legacy visual comparison runner | Final `visual_review --comparisons` produced the same 153 image paths as the baseline, then closed successfully. The Second Gate export is byte-identical. Eight decoded pairs were sampled for pixel differences. The static Canteen front differs in about 0.04% of pixels, which is compatible with the changed bicycle details in the scene. Other optional legacy graphics tasks have partial final coverage. [Runner log](logs/final-native-comparisons.log) · [Export manifest](logs/legacy-comparison-manifest.log) · [Sampled pixel comparison](logs/legacy-selected-pixel-comparison.log) |
| Camera, motion and scenery | In-game footage and paired native stills cover both mission cameras, arrival paths, the readable pedal stroke, the field and running oval, and the purple courts. The library, C Building, later street approaches and approved camera retain their authored layout. [Motion](MOTION_REVIEW.html) · [Campus](CAMPUS_CHANGE_REVIEW.html) |

The replay comparison lists every native CSV and record fixture with a digest, and counts visible actor retirements from the actual trace format. The Algebra and Lunch samples contain 17 and 23 actor removals respectively in each build. Zero in either ride had been visible at the previous sample. These counts apply to the sampled replays. [Native comparisons](logs/final-native-comparison.log) · [Traffic summary](logs/native-visible-traffic.csv) · [Patch ledger](PHASES.md)

## Native frame timing

The existing `visual_review --benchmark --hidpi` uses seed 2026, 100 measured frames per scene after 20 warm-up frames, at 1280×720 logical and 2560×1440 backing pixels. The values are median/p95 in milliseconds, including render submission and presentation. The targets are 16.7/20 ms. Both sets were measured outside build and video-export workloads. The oval-track build was measured in a later session on the same Intel Mac.

| Scene | Baseline 1 | Baseline 2 | Final 1 | Final 2 |
| --- | ---: | ---: | ---: | ---: |
| Algebra ordinary | 11.84 / 16.91 | 15.94 / 25.67 | 16.25 / 25.21 | 14.41 / 18.32 |
| Algebra congested | 9.31 / 20.18 | 11.25 / 21.64 | 11.76 / 30.12 | 10.78 / 20.10 |
| Lunch ordinary | 11.70 / 16.79 | 13.36 / 18.78 | 13.21 / 17.82 | 13.94 / 17.71 |
| Lunch congested | 15.25 / 18.14 | 17.15 / 41.64 | 17.10 / 25.95 | 16.89 / 19.24 |

[Baseline run 1](logs/baseline-dedicated-benchmark-1.log) · [Final run 1](logs/final-dedicated-benchmark-1.log) · [Baseline run 2](logs/baseline-dedicated-benchmark-2.log) · [Final run 2](logs/final-dedicated-benchmark-2.log)

Separate matched destination fixtures draw the native dismount camera with 100 measured frames after 20 warm-up frames. They use the arrival pose in the actual renderer. They do not advance a new gameplay ride.

| Destination fixture | Baseline | Final |
| --- | ---: | ---: |
| Algebra | 11.78 / 23.70 | 16.43 / 30.69 |
| Lunch | 9.40 / 17.14 | 12.19 / 17.20 |

[Baseline arrivals](logs/baseline-arrivals-timing.log) · [Final arrivals](logs/final-arrivals-timing.log)

The dedicated final runs met the 20 ms p95 target in both ordinary Lunch runs and one run each for ordinary Algebra and congested Lunch. Congested Algebra exceeded it in both runs. The Algebra arrival also exceeded it. The baseline misses the target in several runs and the measurements vary between repetitions. This leaves frame-pacing acceptance open on the tested Intel Mac.

The two final route recordings are 58.08 s and 67.92 s at 12 fps and 640×360. Seven frames from each were decoded and checked. Both video containers have zero audio tracks. [Algebra media check](logs/final-algebra-media-verification.log) · [Lunch media check](logs/final-lunch-media-verification.log)

## Commands and artifacts

The fresh builds used the already cached Raylib 5.5 source in `build/_deps/raylib-src`. Configure Debug and Release separately for each graphics setting. Set `-DBUILD_GRAPHICS=OFF` for headless, or `-DBUILD_VISUAL_REVIEW=ON -DFETCHCONTENT_SOURCE_DIR_RAYLIB="$PWD/build/_deps/raylib-src"` for native. Raw build logs include the exact commands. A standard fresh clone resolves the pinned URL and SHA-256 through CMake.

```sh
cmake -S . -B build/final-revision/check-debug -DCMAKE_BUILD_TYPE=Debug -DBUILD_GRAPHICS=OFF
cmake --build build/final-revision/check-debug --parallel 2
ctest --test-dir build/final-revision/check-debug --output-on-failure
cmake -S . -B build/final-revision/check-native -DCMAKE_BUILD_TYPE=Release -DBUILD_VISUAL_REVIEW=ON
cmake --build build/final-revision/check-native --parallel 2
ctest --test-dir build/final-revision/check-native --output-on-failure
```

- [Raw logs, save fixtures, frame manifests and checksums](logs/)
- [Reproduction notes, standalone inputs and fixed-step traces](repro/)
- [Baseline and phase 1 patch](repro/phase1-comments-format.patch)
- [Campus photo audit](CAMPUS_PHOTO_AUDIT.md)

## Open gates

- Human play, focus behavior under OS interruption, reading the bike at full speed, and the one-to-three-attempt difficulty target remain for owner playtest. Scripted strategy success does not establish the human difficulty target.
- Windows x64 and Apple Silicon were unavailable. Platform verification is limited to Intel macOS.
- The official course PDF was reviewed. Teammate contributions and individual defense results are pending. The owner rated the motion follow-up and updated oval 3/5 each. Human play and final visual acceptance remain open.
- No independent code reviewer was used in this phase. Preservation was reviewed against the baseline diff, compiler tokens, simulation trace and native outputs.
