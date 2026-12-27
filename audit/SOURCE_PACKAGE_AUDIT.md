# Tsinghua Bike Rush source package audit

## Source used

The package uses `corrective/final-field-orientation` at `b8e099ba2a2abd7732301243d7110310faa323c7`. The working tree was on `main` at `5532e441da8e247c4575fa1aea124ba6b825b068`. In the retained game source, the working-tree `src/Renderer.cpp` matched the earlier `main` renderer and lacked the field rotation. The local edit to `include/Campus.h` said “East Sports Courts,” while the pinned commit says “East Sports Field.” The corrected renderer in the existing handoff matched the pinned renderer by SHA-256. The package took both files from the pinned commit.

The pinned field code rotates the track and its surrounding geometry to follow the road, positions the entrance in world coordinates, and culls the longer footprint using the field’s bounds. This packaging task made only comment edits in that renderer. Before and after checks matched the original Git refs, tracked diff, worktree status and hashes of the two local saves.

## Retained files and package changes

| Category | Allowlist | Reason |
| --- | --- | --- |
| Game implementation | `src/Handbook.cpp`, `src/Presentation.cpp`, `src/Records.cpp`, `src/Renderer.cpp`, `src/RendererHud.cpp`, `src/RendererProjected.cpp`, `src/Simulation.cpp`, `src/main.cpp` | The graphical game’s entry point, simulation, file I/O and presentation. |
| Drawing helpers and headers | `src/RenderDrawing.h`, `include/ArcadeUi.h`, `include/Campus.h`, `include/Handbook.h`, `include/Presentation.h`, `include/Records.h`, `include/Renderer.h`, `include/RideClock.h`, `include/RiderArt.h`, `include/Simulation.h`, `include/SoftText.h` | Interfaces, data tables, timing, procedural lettering and rendering helpers. |
| Build configuration | `CMakeLists.txt`, `CMakePresets.json` | C++17, graphical and headless targets, and CTest registration. The ZIP uses a local Raylib subdirectory and the existing presets. The optional `BUILD_VISUAL_REVIEW` option and target were removed. |
| Functional test | `tests/simulation_test.cpp` | The registered gameplay and file-I/O regression test. |
| Submission instructions and disclosure | `README.md` | A new short guide to set up, compile, run and test the game. It discloses substantial ChatGPT and Codex assistance and credits the team’s design and feedback. |
| Offline dependency | `vendor/raylib-5.5/` | 176 byte-identical files selected from the Raylib 5.5 release. Includes the build files, library source, bundled GLFW and supporting headers, platform resources, Raylib and GLFW licenses, and licenses in bundled source headers. Raylib’s README is retained because its CMake invokes CPack with that file. |

The vendor allowlist includes Raylib’s root CMake files, package metadata, license and CPack README, its `cmake/` modules, its library source and headers (including platform files), and GLFW’s CMake, build support, sources, headers, and license/credit files. The package excludes Raylib examples and their media, upstream CI, parser tools, project templates, logos and other release extras. The input Raylib tarball matched the existing pin `aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e`. GLFW’s upstream, explicitly invoked `update_mappings` maintenance target retains its own download script. The game build used the bundled mapping header.

Of 23 first-party files, 19 matched the pinned commit byte for byte. The four differences were `CMakeLists.txt`, `README.md`, and four comment lines across `src/Renderer.cpp` and `include/Renderer.h`. The comment edits describe the actual camera, court markings, alternate field slabs and appearance defaults. The audit verified that reversing those four substitutions restores the two files exactly. Classes, interfaces, gameplay, camera options and file format are preserved from the pin.

## Recursive repository inventory and exclusions

The inventory walked regular files and symlinks, including hidden and ignored paths, without following symlinks. It accounted for all pinned paths and found 92,656 entries in the working repository. It classified each entry before checking outcomes against the allowlist. Repository archives were recorded as existing artifacts and excluded as units. The Raylib input archive was examined separately, member by member.

| Repository category | Entries | Disposition or reason |
| --- | ---: | --- |
| Game source | 8 | All retained from the pin. |
| Headers and dependencies | 12 | The 11 project headers were retained. One verified cached Raylib release archive supplied the individually allowlisted vendor files. |
| Build configuration | 2 | Both retained, with source-package changes only to `CMakeLists.txt`. |
| Relevant functional tests | 17 | The CTest source was retained. The prior handoff’s replay trace, controls and native scripts supported verification in scratch directories. They depend on an external verification setup. |
| Academic submission instructions | 19 | The in-package README replaced the internal README. Academic status, course guidance, submission preparation notes and the six draft deliverables stay available separately. |
| Historical prototypes | 8 | Standalone `build/tbr-early-*` and `build/tbr-original*` source/binary pairs are historical. |
| Unused experimental material | 6 | `tests/visual_review.cpp` and the standalone `build/tbr-clean-search*`, `build/tbr-pass-results.cpp` and `build/tbr-pass-verify*` tools have no gameplay or CTest dependency. |
| Internal communications, prompts and handoffs | 17 | Includes `AGENTS.md`, `IMPLEMENTATION_CHECKLIST.md`, `CODEX_IMPLEMENTATION_PROMPT.md`, the revision handoff, internal chronology and AI working notes, and the earlier field handoff reports and patch. Required disclosure survives in the README. |
| Development evidence and design archives | 1,059 | The design and specification archives, evidence, comparison boards, photos, screenshots, recordings, evidence encoder and prior submissions live in `docs/`, `submission/`, `out/`, the field handoff and the older packaged artifacts. |
| Generated files, caches and personal data | 91,508 | Includes `.git/`, Git ignore rules, OS/editor metadata, personal record files, and the bulk of `build/`. Build-workspace files, binary and source caches, generated captures and scratch saves were excluded. |

The ZIP contains 199 regular files under a single `TsinghuaBikeRush_Source/` root. Its member names, lengths and bytes matched the standalone directory and a fresh extraction. Path and first-party text checks found no internal prompts, Git history, editor metadata, unrelated documents, old archives, captured media, builds or player saves. The package audit and manifest sit next to the ZIP. The ZIP is 2,592,364 bytes and its SHA-256 is `7bd72425ee83c80381f7bf08b36ec8bf39a085560bf463798fc372a0a9d5c175`. The manifest gives the hash and size of every shipped file relative to that root.

## Embedded gameplay and renderer audit

| Item | Dependencies and proposed action |
| --- | --- |
| `RideMode::Crossing`, `Dinner`, `Endless` | The menu selects only Class and Lunch. Existing CTest cases exercise non-menu modes, route mapping and seeded traffic. Crossing and Dinner have stored timed slots and arrival branches. Endless has separate stored distance/survival values and uses the shared campus map. Removal would require test redesign and a save migration decision. Retain. |
| `RideMode::Preview` / Residence Ride | The entry labelled Residence Ride is absent from the mission carousel. The Preview enum and route data still support simulation initialization/reset, legacy traffic behavior, replay and CTest. Removing the label and route would still require an explicit replacement for those uses. Retain. |
| `Renderer::drawPlayerPreview` | Declaration and definition were the only references found in the game, CTest, and the reviewed visual tools. Candidate for future removal if changing the public `Renderer` interface is approved. |
| `comparisonCamera`, `reviewRideCamera`, `drawCanteenReview`, `drawTeachingReview`, `drawCyclistReview` | The old visual runner calls these public entry points. The game does not call them. Future removal requires approval to change the public interface and retire or adapt the old tools. `trackRide` and its `Combine` zoom also serve the live camera. |
| `WorldPreview` variants, historical field and alternate landmark compositions | The non-default branches support earlier visual comparisons in `tests/visual_review.cpp` and the separate field probe. The same draw entry points and geometry are shared with gameplay. The game still calls `drawTitleLandmark` for the Auditorium and the Second Gate still appears in the campus. Any proposal to retire comparison options needs a review of those tools and of the production defaults. |
| F1 projected renderer, F2 native 3D, and the three 3D perspectives | Accessible during play and supported by live simulation and camera state. Retain. The projected view uses representative procedural scenery. |
| `--traffic-log` and ride visibility query | Used by the normal game executable to write optional traffic traces and by native verification. Retain the diagnostic path. |

A Clang pass over the project’s translation units found no additional unused private fields or unused internal functions under the enabled diagnostics. The public call-site findings above use source inspection. No embedded legacy code was removed.

## Verification

Platform was Intel macOS 14.8.9 (x86-64) with Apple Clang 16.0.0 and CMake 4.5.1. All package builds used a fresh extraction of the final ZIP and fresh build folders outside the repository. The README’s macOS and simulation preset commands also passed on a separate extraction.

| Build | Build and CTest |
| --- | --- |
| Graphical Debug | Passed, 1/1 |
| Graphical Release | Passed, 1/1 |
| Headless Debug | Passed, 1/1 |
| Headless Release | Passed, 1/1 |
| Offline graphical Release | Passed, 1/1. Bundled sources only, fresh cache, `FETCHCONTENT_FULLY_DISCONNECTED=ON` and a sandbox that denied the network socket probe. |

The ten deterministic scenarios ran against the package, the original corrected commit and its `5532e44` predecessor in both Debug and Release. The same replay driver compiled against each separately built simulation library. All six generated identical state logs (50,678 tick rows plus 10 scenario headers), outcome summaries and V2 record files. The state log SHA-256 was `bddf3034e0d79f93f47f6d452544b036fae448dba435584cf96a9679d0bc41be`. The scenarios include both mission completions, failures after three hits, alternate seeds and non-menu modes. CTest also verified V1 migration, independent time/score updates and rejection of malformed data.

Native replays ran the extracted Release executable in fresh launch folders with an external fixed-clock keyboard script. The sandbox blocked access to macOS window services during the first attempt. The native runs succeeded with desktop access.

| Native check | Result |
| --- | --- |
| Fresh start and Algebra | Lunch began locked. Algebra completed in 39.21 s with 6,615 points and rank B. The result created a V2 record and the reveal unlocked Lunch. |
| Restart, reload and Lunch | A new process loaded the Algebra save. Lunch completed in 54.40 s with 6,672 points and rank B. Records displayed both results. |
| Reset cancellation | Reopening Records showed both missions. Canceling kept the save byte-identical. |
| Reset confirmation and restart | Both playable records cleared. Lunch relocked in the current process and remained locked after reopening the game. |
| Camera controls | The replay captured F1 projected 2.5D, F2 native 3D and all three 3D perspectives. |

The new Algebra and Lunch traffic logs and saves matched the corresponding earlier corrected native runs byte for byte. Both field-gate screenshots matched the earlier corrected frames byte for byte. The verification harness, screenshots and disposable saves stayed outside the ZIP.

## Coursework consistency and actions for the team

The source ZIP supplies commented source and executable test cases. The runtime matches the corrected design draft for the class relationships, fixed-step update, two mission objectives, V1/V2 records and East Sports Field geometry. The formal course materials remain separate.

| Existing deliverable | Change or approval needed |
| --- | --- |
| User manual and commented-source guide | Replace the earlier nested tarball path and dependency extraction steps with the new ZIP/README instructions. Remove statements that the visual-review executable and encoder are shipped. |
| Design specification | Point to `b8e099b` as the packaged source and use the corrected field figures when assembling the formal output. Describe `RideClock::advance` as returning active time in seconds. The draft currently calls that value a fraction. |
| Test cases and results | Cite this package’s five build checks and scripted native results. Keep any prior comparison screenshots or recordings in the separate evidence submission. |
| Proposal, summary and individual defense | Confirm names, IDs, actual contributions, and demo roles. Preserve the detailed AI disclosure in the formal summary. The README contains the shorter source-package disclosure. |
| Demo recording | The handoff has separate Algebra and Lunch recordings. The team must confirm whether their combined coverage satisfies the complete operation recording requirement and supply the recording with the coursework. |
| Platform and human verification | Windows, Apple Silicon, Linux, independent human playtesting and individual defenses were outside the verified runs. Consider any future embedded-code removals separately. |

No formal academic document or external submission was edited during source packaging.
