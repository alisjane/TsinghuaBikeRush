# Project proposal and requirements analysis

## Purpose and audience

Tsinghua Bike Rush is a C++17 arcade cycling game for students and casual players. It recreates the familiar pressure of rushing across campus with a readable, toy-like environment and short rides. The player balances pace with safe passing, slowing and waiting at crossings while the bicycle moves forward automatically.

## Original ideas and selection

| December 9 idea | Main activity | Outcome |
|---|---|---|
| Endless cycling | Ride through traffic and aim for distance or a high score | Kept in the underlying simulation. The main interface focusses on complete campus journeys. |
| Crossing game | Read gaps and cross paths with recurring traffic | Brought traffic anticipation into the main cycling missions. |
| Timed campus journeys | Reach a recognisable destination before the deadline | Became the main format, with a clear success condition, route and arrival scene. |

The proposal considered a wider hybrid of timed campus routes and endless play. It used Crossy Road for clear traffic patterns, Animal Crossing for a welcoming campus mood and Kirby’s Dream Buffet for playful presentation. The later art direction looked to A Short Hike, Smushi Come Home and Hirono collectible forms for the elevated view, rounded figures and matte surfaces. The original goal of a broad campus experience was reduced to a complete Algebra mission first. Lunch Frenzy then became the second fully developed mission once the team had a working route, collision rules, arrival and records. The smaller release scope made it possible to check traffic schedules, both mission endings and the save path. Currency and customisation are outside the submitted scope.

## Delivered requirements

- Start a ride from a title, mission picker and briefing. Algebra is available on a clean launch. A successful Algebra ride unlocks Lunch.
- Automatically move forward at a target cruise speed. Allow continuous steering, acceleration, normal braking and an emergency stop.
- Present traffic that can be anticipated. Rider types, timed side-road traffic, route-specific bumps and the bell influence the rider’s decisions.
- End rides on arrival, timeout or failure. Three ordinary hits exhaust the hearts. Lunch motor vehicle impacts can trigger a separate fatal rescue sequence.
- Explain play through an eight-page illustrated handbook and show time, health, distance progress, speed and points during the ride.
- Store best time and high score with rank independently in a local plain-text file. Confirm record reset.
- Draw the campus and models procedurally. Use the close elevated native 3D camera by default and keep the projected view available.
- Provide a C++ core with class/struct interfaces in headers and definitions in source files, platform build instructions, reproducible CTest cases and a recording.

## Group responsibilities

| Member | Assignment and evidence status |
|---|---|
| Alis | Project direction, gameplay and visual decisions, design feedback and acceptance coordination. The record documents owner selections, playtesting of an earlier accepted build and the report of the field discrepancy. |
| Peach | Assigned technical review, Windows compatibility and build instructions. Individual completed work awaits team confirmation. |
| Ing | Assigned usability and gameplay review, manual and demonstration support. Individual completed work awaits team confirmation. |

Supply the confirmed full names, student IDs and individual contributions before submission. Each team member prepares and gives their own demonstration. See the [chronology and evidence](../04_DEVELOPMENT_HISTORY.md) and [comparison boards](../comparison-boards/README.md).
