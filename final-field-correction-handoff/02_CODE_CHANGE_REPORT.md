# Code change report

Baseline `v1.0-course-submission` resolves to `5532e441da8e247c4575fa1aea124ba6b825b068`. This candidate uses branch `corrective/final-field-orientation`. The patch changes [Renderer.cpp](changed-files/src/Renderer.cpp). [Unified diff](changed-files/field-orientation.patch)

| Area | Implementation |
|---|---|
| Whole model | `drawFieldInterior()` draws the slab, grass, oval track, linework, goals, stands and runners in one coordinate frame. In production `eastSportsField()` translates and turns that frame 90° around Y. |
| Curve, lanes and runners | The existing `trackPoint()` samples the bowed ends and straight segments. `trackRing()` uses the same vertices for its rings. A runner interpolates between consecutive lane samples and points along the difference vector. Rotation applies to the path and heading together. The track stripes and pitch lines are 0.10 units wide in production to keep them readable after rotation. |
| Road connection | The field anchor moves from X = −23 to −20.65 and from block offset +11 to +7. The slab spans X = −34.45 to −6.85 and Z = −10.5 to +24.5 relative to the block start. `drawFieldEntrance()` spans X = −7.23 to −5.13 at the new center. The path overlaps the sidewalk’s outer edge at −5.20. The fence stands at X = −6.98, with its 2.8-unit opening aligned to the path and a 3-unit gap in the roadside stand. |
| Surrounding scenery | The adjacent Lunch rear building and its apron shift 8 units back along the corridor. The nearby basketball enclosure, C Building, road, crosswalks and sidewalk retain their placement. A tree crown overhangs a corner of the Lunch slab from above. |
| Visibility | The renderer checks a conservative screen-space box covering the full rotated foundation and gate, with an extra block considered ahead. The normal road-block range still controls roads and other scenery. |
| Comparison modes | `baselineScenery` uses the older field orientation, original five-lane outline and original gate coordinates. The F1 projected renderer has generic repeating roadside scenery and no dedicated field model. It required no source change. F2 and all three production lens settings still run through the native 3D view. |

The track and scenery are drawing operations. The correction is absent from the simulation, route, records, UI and build source files. 
