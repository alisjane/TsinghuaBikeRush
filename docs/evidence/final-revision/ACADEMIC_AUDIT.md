# Academic compliance audit

**Review basis.** I read the official course PDF supplied by the owner. It specifies the complete submission for December 29 and an individual demonstration for each group member on December 31. Groups have one to three people and must describe each person’s responsibilities in the proposal. Classes, File I/O and corresponding class headers and sources are mandatory. The brief caps scores at 60 when mandatory requirements are missed. The design, manual and implementation carry 30, 20 and 50 points. Screenshots, test cases, a complete recording and the summary are mandatory. The overview and detailed section state different maximum code-style deductions, so this audit does not assign a deduction cap. [Official course PDF](https://drive.google.com/file/d/1NOcteFmVef7PvYzo9TbIVdtXtWG0-Z1S/view) · [Existing course materials](../../academic/ACADEMIC_STATUS.md) · [Defense notes](../../academic/REVISION_3.4_HANDOFF.md)

## Course deliverables

| Official requirement | Current evidence | Audit result |
| --- | --- | --- |
| Proposal and requirements analysis | Design lock, up-to-date game rules and the requirements analysis in the academic handoff. | Present in the repo. Instructor format and any separately required original proposal need confirmation. |
| Design specification, 30 points | Locked spec, class diagram and prototypes, traffic/scoring/arrival explanations, this phase’s feature matrix. | Present. This audit records the implemented structural and visual changes. |
| User manual, 20 points | README covers setup, macOS and Windows builds, controls, mission conditions and records. | Present. Intel steps rerun. Windows and Apple Silicon native launch remain open. |
| Implementation, 50 points | C++17 core, Raylib GUI, corresponding headers and sources for Simulation, Renderer, Handbook and Records. The assignment permits library calls and support from other languages. `Records` uses file streams and writes through a sibling temporary file. | Observed build and real gameplay File I/O. Final marks are for the course team to determine. |
| Readable source with meaningful comments | Comments explain coordinate signs, two clocks, phase units, render cache, traffic snapshot, damage, scoring, record migration and handbook fixtures. The 2.5D draw code is expanded. | Comments and formatting reviewed. `Simulation::updateTraffic` and `Renderer::draw3D` now delegate their main responsibilities. The renderer source file and some procedural functions remain long. |
| Test cases with expected and observed results | Four CTest configurations, fixed-step state and native replay evidence, saved records. | Present for the final local build. Human play and additional platform coverage are pending. [Regression report](REGRESSION_REPORT.md) |
| Complete screen recording | Standalone native recordings cover both routes with ordinary interaction sequences. | Both baseline and final standalone runs are recorded. Course submission awaits the team’s selection of the accepted build. |
| Summary with team roles and detailed AI disclosure | Existing academic material records technical design and prior Codex use. This review lists new AI work below. | Team member names, actual task breakdown, and individual demonstrations remain for teammate confirmation. |

## Classes and source boundaries

| Module | Owns or reads | Example interface and explanation |
| --- | --- | --- |
| `Simulation` / `Rider` (`Simulation.h/.cpp`) | Player and fixed traffic arrays, stable IDs, collision/score/clock state. `Rider` records actor motion, phase, pass state and contact. | `startRide(mode, seed)` places route and actors. `update(frameTime, input)` advances fixed ticks. `Rider::roll(metres)` turns the wheel and crank by independent delta angles. |
| `Records` (`Records.h/.cpp`) | Four timed record slots, linked scores and ranks, two endless values. | `load(path)` validates V1 and V2. `update(...)` returns which records improved. `save(path)` writes V2. |
| `Renderer` (`Renderer.h/.cpp`) | Reads simulation state. Its module owns the native mesh and texture caches. Collision display age lives in `CollisionAnimation`. | `prepareCampus` and `releaseCampus` bracket OpenGL resources. `draw3D` and `draw2D` draw the view. `drawHud` shows the same simulation score and remaining time. |
| `Handbook` (`Handbook.h/.cpp`) | Page, focus and example state, plus an independent Simulation for its scoring example. | `open`, `update` and `draw` handle lessons and the logical screen. |
| `RideClock` and `RidePresentation` (`RideClock.h`, `main.cpp`) | Game state transitions, countdown, pause, camera/postcard/reveal ages, one record decision per finished ride. | `RideClock::advance` exposes only active frame time. `RidePresentation::advance` orchestrates simulation, collision display age and save checks. |
| `Campus.h`, `Presentation.h/.cpp` and inline art/UI headers | Immutable route maps, logical UI bounds, screen drawing, shared shapes and colors. | `worldBlock(mode, localBlock)` maps ride distance to a procedural scenery block. Menu bounds are reused for the pointer. |

```mermaid
classDiagram
    RidePresentation *-- RideClock
    RidePresentation *-- CollisionAnimation
    RidePresentation ..> Simulation
    RidePresentation ..> Records
    Simulation *-- Rider
    Simulation *-- CollisionEvent
    Simulation *-- ArcadeScore
    Simulation ..> Route
    Handbook *-- Simulation : isolated pass example
    Handbook ..> Renderer
    Renderer ..> Simulation
    Renderer ..> CollisionAnimation
```

Simulation can build without any Raylib headers. Renderer and presentation read simulation objects. File I/O depends on route indices, primitive record data and the standard library. Public `Simulation::player` and `traffic` are used by the renderer, traces, and representative fixtures. Changing their visibility would need a controlled fixture interface and a caller audit. The primary classes use the corresponding header/source organization. Internal helper types may be scoped to their owning file. The small, header-only `RideClock` and file-local `RidePresentation` are retained academic style review items. The PDF treats inheritance, polymorphism and templates as optional. The project's few templates avoid duplicating button and test utility code.

## Source readability

| Source | Lines baseline → final | Standalone comment lines baseline → final | Longest line baseline → final |
| --- | ---: | ---: | ---: |
| `Renderer.cpp` | 3,607 → 3,804 | 44 → 63 | 1,138 → 203 |
| `Simulation.cpp` | 1,292 → 1,332 | 29 → 43 | 148 → 148 |
| `Handbook.cpp` | 584 → 590 | 0 → 6 | 128 → 128 |
| `main.cpp` | 351 → 360 | 0 → 9 | 128 → 128 |
| `Presentation.cpp` | 349 → 352 | 0 → 3 | 131 → 131 |
| `Records.cpp` | 78 → 83 | 0 → 5 | 110 → 110 |

Metrics count physical lines and every standalone `//` comment line, including indented comments. The five largest production files appear first in the table. The extraction reduces `Simulation::updateTraffic` from 285 to 57 lines and `Renderer::draw3D` from 280 to 43. [Phase ledger](PHASES.md) · [Source metrics](logs/source-metrics.tsv)

| Five longest final production functions | Baseline → final lines | Why retained |
| --- | ---: | --- |
| `main` | 223 → 225 | The frame loop keeps input, screen state, render lifecycle and close handling visible together. Its timed ride presentation is already a separate class. |
| `Handbook::drawExample` | 194 → 194 | Each lesson owns its example in a single switch. Scene layout and clip positions retain their existing order. |
| `Renderer::draw2D` | 117 → 180 | The expanded fallback makes loops and projection geometry readable. It retains layer order and colors. |
| `roadSection` | 147 → 147 | Its adjoining route sections share block coordinates and drawing order. |
| `Renderer::drawHud` | 145 → 145 | Scoring, damage and arrival overlays use the existing immediate-mode layering. |

Function counts include the signature and closing brace. The opt-in `visual_review` compiles the production renderer, presentation, handbook and main sources in one translation unit under test input macros. A further renderer file split and deeper screen-loop extraction are deferred to preserve these shared paths. `ArcadeUi.h` is the largest production header.

## Algorithm notes after the extraction

- `Simulation::updateTraffic` ages protection and traffic feedback and samples crossing movements. It then copies the fixed rider array into `TrafficSnapshot`. Road riders observe that snapshot for leaders and lane clearance. They update in slot order and then check player contact. Legacy packets recycle last.
- `TrafficNeighbours` carries the nearest obstruction or leader, optional social partner and pass target, and a flag for oncoming traffic. A `PassTarget` points to the player or to a stable actor ID. `passingLaneClear` checks ahead/behind windows before a rider commits to a new lane or returns to its original lane.
- `RideClock` removes countdown time before passing the active remainder to `Simulation::update`. `Simulation` caps incoming frame time at 250 ms and consumes 120 Hz steps. `RidePresentation` drives arrival camera and score/record presentation after the simulation ends.
- `Renderer::draw3D` stages camera, world, traffic, player/arrival and local overlays. Raylib render targets, shaders and matrix scopes stay in their original order. The same renderer is compiled into the visual runner.
- `Records::load` reads times and the two legacy endless values before the optional V2 score/grade fields. `Records::save` writes the full V2 file to a sibling name before replacing the old file. A valid earlier Algebra time unlocks Lunch on startup.

## Individual defense and AI disclosure

- A teammate working on traffic can demonstrate Space priority, the 120 Hz accumulator, and how a passing rider reads the previous tick before choosing a clear gap.
- A teammate working on rendering can show why rider-right is negative world X, follow a pedal endpoint to its shoe, then demonstrate camera pan and the mesh cache lifetime.
- A teammate working on interface or records can demonstrate V1 loading and V2 saving, show one-time saving through `RidePresentation`, and replay reset and relock.

Each teammate should select the example that matches their actual responsibility. Codex assisted this phase with repository inspection, explanatory comments, formatting, traffic and renderer extraction, two rounds of mounted pose changes, approved track geometry and court paint, deterministic and native replay checks, photo research, and report preparation. Team members should record their actual contributions and confirm the demonstrations individually.
