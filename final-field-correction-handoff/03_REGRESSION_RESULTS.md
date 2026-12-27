# Regression results

**Baseline** `5532e44`, accepted December 26. **Candidate** `b8e099b`. Intel macOS 14.8.9, Apple Clang 16, CMake 4 and Raylib 5.5. Native graphical work used the actual desktop and window framebuffer. Input was scripted.

## Build and deterministic results

| Configuration | Baseline | Candidate |
|---|---|---|
| Graphics Debug | Build and CTest pass | Build and CTest pass |
| Graphics Release | Build and CTest pass | Build and CTest pass |
| Headless Debug | Build and CTest pass | Build and CTest pass |
| Headless Release | Build and CTest pass | Build and CTest pass |
| Extracted candidate source, offline graphics Release | — | Build, CTest and native title launch pass |

The normal project builds and the separate `-Wall -Wextra -Wpedantic` pass produced no project compiler warnings. The dependency can emit CMake policy notices. The extracted package build used the shipped Raylib source with FetchContent disconnected. [Build, CTest and tool logs](logs/) · [Offline launch](visuals/candidate/offline-title.jpg)

The Debug and Release fixed-step comparisons each covered **50,678 simulation ticks across ten scenarios**. All state fingerprints, separate outcomes and V2 save bytes matched. This fixture covers both missions, unattended and alternate-seed runs, and four legacy modes. The production native replays below use a separate input recording. [Byte comparisons](logs/byte-comparisons.txt) · [Per-scenario outcomes](logs/candidate-tick-release-outcomes.log)

## Native production replays

| Mission | Baseline | Candidate | Evidence |
|---|---|---|---|
| Late for Linear Algebra! | Arrived in 39.21 s, 6,615 points, B, 2 hits | Identical | [Result before](visuals/baseline/native/algebra/algebra-result.jpg) · [Result after](visuals/candidate/native/algebra/algebra-result.jpg) · [Recording](demo/01-Algebra.mp4) |
| Lunch Frenzy | Arrived in 54.40 s, 6,672 points, B, 2 hits | Identical | [Result before](visuals/baseline/native/lunch/lunch-result.jpg) · [Result after](visuals/candidate/native/lunch/lunch-result.jpg) · [Recording](demo/02-Lunch.mp4) |

The Algebra replay starts from an empty save directory. Lunch starts with the replay-generated Algebra record so it exercises the regular unlock check. Traffic traces and saves match byte for byte, with zero visible traffic removals in either route. Separate scripted cases cover the recorded reload, cancellation and confirmed record reset/relock, F1/F2, three lenses, pause, resume and retry. The reset save matches byte for byte. The existing CTest suite also covers legacy and malformed records, record update eligibility and writing round trips. The repository’s two personal saves were hash-checked and were never used as test inputs. [Disposable save and trace comparisons](logs/byte-comparisons.txt) · [Reproduction](reproduce/README.md)

Two native failure cases blocked the temporary save path. The ride showed its successful outcome with a save error and left no save. Reset showed the save error and preserved both existing records and their file bytes. Both builds behaved the same. [Ride save error](visuals/candidate/native/ride-save-failure.jpg) · [Reset save error](visuals/candidate/native/reset-save-failure.jpg)

## Field visual regression

| Check | Actual |
|---|---|
| Long axis and model completeness | Both top-down views show parallel long sides and the rotated pitch, goals, track and stands. Footprint stays 35 × 27.6. The 0.10-unit line width keeps the pitch markings readable in plan. Fine pixel stair-steps remain visible on some distant curve pixels. |
| Entrance, foundation and fence | The pavement visibly joins the sidewalk and reaches the fence opening, with an aligned gap in the roadside stand. The path meets the 3D sidewalk outside the riding lane. Fence posts start at the slab surface. |
| Clearances | Inspected both field approaches, opposite C Building, court fence, building apron and trees. No ground geometry intrudes into the road at this site. A Lunch canopy overhangs the lawn and slab edge from above. |
| Track, runners and visibility | Sampled the runner positions at 8, 18, 32, 46 and 58 s and examined both ride replays. Runners follow the rotated lane with a tangent heading. The matched ride probes span 79–135 m. No premature field disappearance was observed in the inspected views. |
| View modes | Elevated and top-down inspection, all three 3D field lenses in both routes, and gameplay F1/F2. The three projected comparisons matched pixel-for-pixel. The historical field image differed in 3 of 921,600 pixels by one channel level, with the same geometry. |

[Matched views](01_FIELD_REFERENCE_VERIFICATION.md#model-discrepancy) · [Native candidate captures](visuals/candidate/) · [Pixel comparison](logs/comparison-mode-pixels.txt) · [Sports field board](comparison-boards/05-sports-field.md)

## Frame pacing

Native Release, uncapped, 1280×720 logical and 2560×1440 framebuffer. Builds ran in baseline–candidate–candidate–baseline order with the same fixture. Each cell shows the range across two runs of the median and p95, in milliseconds. The targets are median ≤16.7 ms and p95 ≤20 ms.

| Sample | Baseline median / p95 | Candidate median / p95 |
|---|---|---|
| Algebra ordinary | 14.07–16.88 / 23.50–23.57 | 14.73–17.50 / 43.16–47.24 |
| Algebra congested | 10.72–16.76 / 17.19–43.49 | 12.68–14.55 / 26.22–35.16 |
| Lunch ordinary | 11.72–16.49 / 20.61–23.18 | 12.65–16.28 / 20.36–26.40 |
| Lunch congested | 20.14–20.39 / 27.55–47.34 | 16.33–21.03 / 27.43–52.88 |
| Algebra field sweep | 8.26–8.60 / 17.20–22.69 | 7.89–9.95 / 15.36–17.65 |
| Lunch field sweep | 8.60–8.94 / 13.71–15.49 | 8.80–8.89 / 14.33–14.46 |

The first four rows use the existing 100-frame traffic benchmark. All four candidate regions had p95 target misses, and candidates were slower in the two Algebra ordinary p95 runs. Those regions are outside the field. The focused frame-time sweep renders 200 measured frames per mission at distances 89–126 m with comparable player and model states. Its candidate samples met both targets. These samples do not establish a universal performance guarantee. The benchmark is sensitive to host load, and the focused sweep is a rendering fixture without full live traffic evolution. [Timing logs](logs/)

## Verification limits

The macOS native tests use real graphics and scripted input. Windows, Apple Silicon, physical keyboard/mouse play and independent human playtesting of this specific candidate remain unverified. The demos were decoded and sampled at seven timestamps each. P95 fluctuations and target misses in the general benchmark remain documented.
