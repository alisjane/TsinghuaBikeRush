# Code and storage review

## Runtime and compatibility

| Source | Reachability and disposition |
| --- | --- |
| `main.cpp`, `Presentation.cpp`, `Handbook.cpp` and shared `ArcadeUi.h` | Normal title, selector, brief, handbook, records, pause and endings. One keyboard and pointer release model replaced local title and pause selection treatments. The shared geometry retains ticket and capsule shapes. |
| `RiderArt.h`, `Simulation.cpp` and `Renderer.cpp` | The app and handbook share palettes and role identities. Travel phases, lane clearance, signal clocks and collision events are simulation state. Visuals consume that state. The canteen shell joins the cached dorm and canopy models. |
| `Campus.h::campusRoutes`, `Simulation::startRoute`, `placeGroup`, and `updateJunctions` | `main` selects only Class and Lunch. Preview fixtures and tests still use `startRoute` and shared campus zones. Crossing, Dinner and Endless remain valid simulation values with renderer and records branches. Removing them would require a caller survey and save migration review. |
| `Renderer::draw2D`, `comparisonCamera`, `reviewRideCamera`, and the `WorldPreview` alternatives | F1 uses the projected renderer. The review target uses the comparison views for owner choices and historical comparisons. Candidate geometry and historical toggles stay reachable for this purpose. |
| `Records::load`, `save`, and `update` | Both `BIKERUSH` formats load. Historic mission slots and endless fields persist. The separate `bike-rush-records.txt` predates this executable’s active save path and remains user data. |
| `Renderer::drawMenuCampus` | Missions and briefing use this background. Its unused `Simulation` argument and legacy `title` switch can be removed together with the idle background in `main` in a later small diff. |

## Storage preview

The project originally held about 4.4 GB, with about 4.1 GB in ignored build outputs. The review snapshot measured about 4.17 GiB in `build/`, 132 MiB in `docs/`, 19 MiB in `submission/`, and 146 MiB in `.git`. The repository held 195 tracked files at preflight. Git reported 548 loose objects and 145.95 MiB of object storage. Disk allocation varies with captures and local filesystem accounting. [Measured path inventory and checksums](../../../build/m5.2-evidence/preflight/storage-candidates.tsv)

| Path | Measured allocation | Preview action |
| --- | ---: | --- |
| `build/revision-3.4` | 1,653,148 KiB | Archive candidate. Preserve the historical program and recording, and verify links used by the 3.4 handoff. |
| `build/m4-evidence` | 1,351,264 KiB | Archive candidate. Keep the review index, representative stills and logs that support prior acceptance. The folder includes raw capture sequences. |
| `build/tbr-v2-final` and `build/tbr-v2-review` | 469,440 KiB combined | Archive candidates. Keep the available historical records and evidence summaries from each run. |
| `build/mac-visual-rides`, `build/mac-visual-hidpi`, and `build/mac-visual-scenes` | 277,024 KiB combined | The HiDPI and scenes manifests match byte for byte by relative filename. Verify linked captures before choosing which copy to retain. |
| `build/macos/_deps/raylib-src`, `build/m52-*`, and `build/m5.2-evidence` | Current local build and review data | Keep the verified Raylib cache, current and baseline binaries, and the working evidence for owner review. |
| `docs`, `submission`, `.git`, and both local save files | Source, historical evidence, history and user data | Keep. These paths are outside the reclaim estimate. |

The listed, non-overlapping archive candidates total about 3.58 GiB of allocated disk space before keeping representative evidence. Proposed destination is a local sibling folder such as `~/Downloads/TBR-archive/Milestone-5.2-history`. Before any later move, compare the SHA-256 manifests and open the archived media, then preserve the list of former contents and retain the same relative paths when restoring a folder. The inventory records both allocated estimates and exact logical bytes. This pass was preview-only.

## Shipped footprint

The Intel Release executable went from 1,843,640 to 992,760 bytes, a 46.2% reduction. Apple’s linker drops unused code from the pinned static library. The game generates its geometry, lettering and preview textures in memory. It needs zero shipped media files. The active save is writable state in the launch directory. [Executable identities and system dependencies](../../../build/m5.2-evidence/preflight/binaries.log)
