# Project summary

Tsinghua Bike Rush began with a choice among endless cycling, a crossing game and timed campus journeys. The student’s defined target was the feeling of rushing across campus with enough room to read the traffic and recognise the surroundings. A short, complete Algebra route helped the team settle the controls and collision rules first. Lunch Frenzy added a more demanding return trip once the first complete loop, arrival flow and records were in place.

| Stage | Decision visible in the evidence |
|---|---|
| December 10, early road and cycling | The first recoverable desktop captures compare projected scenery with native 3D. Both stayed available, with native 3D taking the main role. |
| Checkpoints A–C1 | Continuous steering, a short Algebra mission and emergency braking became the baseline. The team refined the lavender mascot, commuter bicycle, dormitories and Teaching Six courtyard. |
| December 11–18, two-mission expansion | The carousel and briefings gave each mission an entry point. Lunch introduced authored approach waves, speed bumps, separate records and rescue presentation. Comparisons included differently shaped mascots, a longer frame, canteen shapes, alternate cameras and several menus. |
| December 26 freeze | The release completed both mission paths with distinct arrivals, an eight-page handbook and working local records. The owner reviewed the accepted release. |
| December 27 field correction | The student reported that the long side should follow the road. The native geometry now aligns with the long-axis relationship confirmed in the map and satellite imagery. A separate gate layout resolves the smaller in-game sidewalk setback. |

[Chronological evidence and image credits](../04_DEVELOPMENT_HISTORY.md) · [Original concepts](../comparison-boards/01-original-concepts.md) · [Mascot](../comparison-boards/02-mascot.md) · [Bicycle](../comparison-boards/03-bicycle.md) · [Campus](../comparison-boards/04-campus.md) · [Field](../comparison-boards/05-sports-field.md) · [Interface](../comparison-boards/06-interface.md) · [Playable road to final](../comparison-boards/07-playable-to-final.md)

Earlier gameplay directions included a stand-alone crossing game and a main endless mode. The team selected authored timed journeys to give both rides a destination, completion test and explainable scope. Lane snapping gave way to smooth steering. The projected renderer was retained alongside 3D. Visual concepts helped compare layout and silhouette before selected ideas were evaluated with running models.

Three technical challenges mattered. First, the game needed the same traffic decisions even when frame time varied, so the simulation uses fixed time steps and repeatable input. Second, save records needed independent time and score updates, which led to separate stored values and tests for older file versions. Third, a whole field turn had to respect a sidewalk that stayed in place. The renderer turns the local geometry and independently fits the gate and culling box. Native before-and-after inspection caught thin markings that were easy to miss in a code review.

## AI assistance and understanding

The student provided the concept, requirements, visual and gameplay preferences, milestone decisions, feedback and the final field observation. The project used substantial AI assistance in C++ implementation, procedural modelling and animation, interface work, test fixtures, debugging, frame capture, source review and drafting documentation. For the final field correction, Codex implemented and checked the coordinate change, adjusted the pavement and stand gap, gathered sources, reran both native missions and prepared this material. The local archive distinguishes accepted code, concept illustrations, implemented captures and scripted verification. The team’s acceptance decisions and firsthand tests are credited to the people who performed them. AI-generated or AI-modified source is disclosed as such.

For the individual defense, each member should demonstrate their verified part and explain how the relevant state and files change. Examples include a fixed simulation step, mapping a ride block to scenery, transforming a track point, or loading and saving a record. Earlier assigned team roles appear in the proposal. Confirm each member’s actual work and course identifiers before submission.
