# Revision 3.4 defense handoff

## Requirements analysis

Reach Sixth Teaching Building in 55 seconds to unlock the 65-second ride to Zijing Canteen. Both missions use automatic cycling, continuous steering, the same controls, and visible signals and traffic cues. The third ordinary collision ends a ride. A car or shuttle impact on Normal leaves a recoverable rider when hearts remain. The same contact on Hard ends the attempt and begins the rescue at the collision site. Successful attempts can improve high score and its associated rank, best time, or both.

The original project proposal, earlier checkpoint notes and design package are linked in the [academic status log](ACADEMIC_STATUS.md). Revision 3.4 specifies the current interface and preserves the two missions, C++17 architecture, procedural assets, silence and File I/O. The [implementation checklist](../../IMPLEMENTATION_CHECKLIST.md) records the source and evidence for each requirement.

## Class relationships

```mermaid
classDiagram
    class Simulation {
        +Rider player
        +startRide(mode, seed)
        +update(frameTime, input)
        +junctionSignal(position)
        +missionResult()
    }
    class RideClock {
        +countdown
        +paused
        +advance(frameTime)
    }
    class RidePresentation {
        +advance(simulation, records, input, dt)
        +showsResults(simulation)
    }
    class Renderer {
        +prepareCampus()
        +draw3D(simulation, cameraX, time)
        +drawHud(simulation)
        +releaseCampus()
    }
    class Handbook {
        +open()
        +update(dt)
        +draw(renderer)
    }
    class Records {
        +update(mode, arrived, seconds, metres, score, grade)
        +save(path)
        +load(path)
    }
    class CollisionAnimation {
        +event
        +update(impact, dt)
        +reaction()
    }
    RidePresentation *-- RideClock
    RidePresentation *-- CollisionAnimation
    RidePresentation --> Simulation
    RidePresentation --> Records
    Renderer --> Simulation
    Renderer --> CollisionAnimation
    Handbook *-- Simulation
    Handbook --> Renderer
```

`Simulation` owns clock ticks, traffic slots, driver input state, signals, collisions, and score. `Campus.h` supplies route data. `RideClock` limits the incoming frame step and hands gameplay time to the simulation after the countdown. `RidePresentation` controls the parking, postcard, result and unlock sequence and records a completed attempt once. `Renderer` reads gameplay state and draws shared procedural models. `Presentation.cpp` draws screen compositions using the controls in `ArcadeUi.h`. `Handbook` owns the preview simulations so its examples cannot affect a mission or a save. `Records` loads both save formats and writes scores and times to a temporary file before renaming it into place.

## Algorithms to demonstrate

| Topic | What to show |
| --- | --- |
| Fixed-step simulation | Hold Space. Movement stops and the 120 Hz mission clock advances. Press Esc. Both stop. Explain the frame-time cap and countdown. |
| Junction paths | Wait behind the zebra before red traffic. Walk through how the phase selects a deterministic path, why the amber lengths differ, and why a red light does not itself take a heart. |
| Bell and effects | Ring with a leisure rider ahead. Show the cooldown, predicted clearance check and the distracted rider's separate behavior. Then charge, brake to a stop and let the fixed-size dust pool drain. |
| Collision and rescue | Compare a mounted ordinary recoil with Normal motor knockback and the Hard rescue. Explain the oriented vehicle bounds, per-rider overlap and temporary protection. |
| Arrival and persistence | Finish Algebra, view the postcard and result, and continue to the unlock screen. Return to Records, cancel a reset, reopen the game and verify the stored values. Explain why high score and best time are independent. |
| Campus rendering | Compare the shared canteen asset in the carousel, ride and postcard. Explain how sampled curved sections form the walls and horizontal bands, and how the fixed logical canvas handles window resizing. |

## Verification and submission

The [manual](../../README.md) covers builds and controls. [Tests and demonstration video](../evidence/revision-3.4/MANIFEST.md) identify scripted native input, actual captured frames, fixed-step test coverage and limitations. The in-window recordings use repeatable input. Team demonstrations should include physical play and show the save file after a successful ride.

The course syllabus lists Raylib and multi-file project structure. The supplied project brief gives December 29, 2026 for submission and December 31, 2026 for individual demonstration and defense. The separately referenced original project PDF was unavailable in the local handoff. Use the checklist, manual, commented source, test cases, screenshots, demo recording and this handoff alongside the earlier proposal and design materials. Team member names, contributions and individual demonstration results await confirmation.

## AI assistance

Codex inspected Revision 3.4 and the historical design, implemented the interface and runtime changes in the shared C++ project, researched building references, built the game, ran the simulation suite, and scripted and captured native screenshots and recordings. Codex drafted the updated handoff and checklist. The owner supplied the visual decisions and rated the first native interface pass 3 out of 5. On December 16 the owner approved the 60° camera, combined junction pullback and charging zoom, and Canteen B. The owner rated the campus and gameplay visual milestone 3 out of 5. Mascot proportions, lighting, traffic tuning and overall visual sign-off remain review items. Team members should identify their own contributions and be prepared to explain and demonstrate the parts they submit.
