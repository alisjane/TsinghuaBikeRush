# V0.7 vertical slice investigation

The V0.6 correction checkpoint is `eedddb8`. V0.7 presents Late for Linear Algebra as the sole selectable mission.

| V0.6 finding | Running code and V0.7 response |
| --- | --- |
| Cyclists disappeared | The 3D render loop dropped actors at fixed longitudinal bounds. Normal traffic packets could also replace an entire packet while members remained near the camera. The slice assigns stable IDs to an authored stream, retires road actors 24 m behind the player, and uses projected bounds for rendering. Junction walkers finish on the far curb. Use `--traffic-log PATH` to log original placements, visibility changes and retirement reasons. |
| Traffic was sparse | V0.6 generated distant packets and removed them by packet anchor. The slice instead places individual riders at known distances, including pairs, a congested sports-to-crossroads stretch, and a quieter section afterward. Counts come from a complete scripted ride using projected bounds. |
| The 75-second route was too hard in practice | V0.6 attentive replays completed only one of six Algebra runs. The 323 m slice uses a 55 s deadline and one controlled intersection. It retains braking, gaps and time pressure. Scripted comparisons do not establish human enjoyment. |
| Repetition and signs | Duplicate-looking frontage and generic signs weakened orientation. The selected blocks do not repeat. Two residential blocks use asymmetric courtyards, the sports and avenue sections include planted walks, and signs name places ahead on this route. The shared Library sits on its original block, and the arrival uses the Teaching Six entrance. |
| Expressions and interface | A close read was possible with the inspection camera, but dot eyes and small cue text were hard to read at gameplay scale. The player uses cream and violet with eyes placed higher on the body, larger cue text, and a stronger silhouette. The slice uses layered panels, a story brief, score ticks, and a distinct results card. |
| Environmental detail | The library and three functional junctions were implemented in V0.6. Landscaping, purposeful paths and asymmetry were partial. V0.7 improves the chosen route; facial nuance, fuller incidental activity, and procedural Chinese lettering remain limited. |
| Performance | V0.5's 120 s benchmark reported 29.08 ms p95 and its staged jam 70.66 ms p95 at Retina resolution. V0.7 retains cached dorm meshes, reduces wheel and distant-body tessellation, and measures uncapped frame times on the whole scripted slice. The workloads differ. |
| Incomplete proof | V0.6 shipped renderer captures and simulation tests. A manual keyboard and mouse playthrough, Windows and approved academic-document review were unverified. V0.7 supplies full scripted Raylib evidence separately from staged close-ups. |

The time limit advances with the same fixed simulation ticks as movement. Pause and the starting count hold both, and a long stall contributes at most 250 ms. The score treats a safe near pass as one event per rider ID, rewards clean crossing and sustained speed, resets combo on contact, and adds an arrival and remaining-time bonus. Arcade scoring is provisional and does not gate mission completion.

UI reference: [Nintendo's Kirby's Dream Buffet screenshots](https://www.nintendo.com/au/games/nintendo-switch/kirbys-dream-buffet/). The game draws its own panels, mascot art and cues.
