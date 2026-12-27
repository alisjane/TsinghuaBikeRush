# User manual

## Extract and build

Extract the submission ZIP. Inside it, extract `TsinghuaBikeRush-corrected-source.tar.gz`. In the instructions below, `TsinghuaBikeRush-source/` is the extracted source folder. CMake 3.25 or newer, a C++17 compiler and the platform graphics SDK are needed. Raylib 5.5 is included as a source archive in `vendor/`.

### macOS

Install or activate the Xcode command-line tools and make CMake available in your shell. From the extracted source folder:

```sh
tar -xzf vendor/raylib-5.5.tar.gz -C vendor
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release \
  -DFETCHCONTENT_SOURCE_DIR_RAYLIB="$PWD/vendor/raylib-5.5"
cmake --build build/release --parallel 4
ctest --test-dir build/release --output-on-failure
./build/release/TsinghuaBikeRush
```

### Windows x64

Use PowerShell in the extracted source folder. Install CMake 3.25 or newer and Visual Studio 2022 with Desktop development with C++. The following procedure uses the shipped Windows generator presets. Runtime verification was on Intel macOS.

```powershell
tar -xzf vendor/raylib-5.5.tar.gz -C vendor
cmake --preset windows "-DFETCHCONTENT_SOURCE_DIR_RAYLIB=$($PWD.Path)/vendor/raylib-5.5"
cmake --build --preset windows --parallel 4
ctest --preset windows
.\build\windows\Debug\TsinghuaBikeRush.exe
```

For a test-only build, use `cmake --preset simulation`, `cmake --build --preset simulation` and `ctest --preset simulation`. This preset needs no graphics dependency. Run the graphical executable from a writable directory that you can keep using for records.

## Start, ride and pause

1. Choose **Start Game** on the title. Use arrows or click the carousel buttons to browse. Use **Select Mission** to open the briefing, then **Start Ride**.
2. Algebra is available from a clean launch. Complete it once to unlock Lunch Frenzy. Follow the postcard and the first-time reveal after Algebra.
3. The countdown starts the ride. The HUD shows speed, remaining time, health, route progress and score. Steer around traffic, look for gaps and brake early when necessary.
4. **How to Play** at the title opens the handbook. Q and E turn pages, Left and Right browse examples, and Esc goes back. The handbook is also clickable.

| Control | Action |
|---|---|
| A/D or Left/Right | Hold to steer. Release to settle at the new lateral position. |
| W/S or Up/Down | Accelerate or slow while held. Default cruise is 24 km/h, maximum is 36 km/h. |
| Space | Emergency stop while held. Normal cruise recovery starts after release. |
| E | Ring the bell. The gauge refills over two seconds. |
| Esc | Pause or resume. The on-screen Pause button also works. |
| R | Retry from Pause or Results. |
| M | Return to the main menu from a ride, Pause or Results. |
| F1/F2 | Switch between projected 2.5D and native 3D. On some Macs use Fn with the function key. |
| 1/2/3 | Choose weak, default or strong perspective in 3D. |
| Tab, arrows and Enter | Navigate menus and activate the focused action. A click activates on release within the same button. |

| Mission | Destination and rules |
|---|---|
| Late for Linear Algebra! | Reach Sixth Teaching Building within **55 s** over **275 m**. Three distinct ordinary collisions end the ride. A motor hit costs a heart here and can recover if hearts remain. |
| Lunch Frenzy | Reach Zijing Canteen within **65 s** over **228 m**. It adds authored side crossings and two rubber speed bumps. Slow to about **18 km/h** or below for a gentler bump. A motor impact can end the mission and trigger the ambulance sequence. |

## Score and records

A qualifying clean overtake earns 100 base points or 160 for a close pass. Clean crossings can earn 280 points. Qualifying events build a multiplier up to ×5. Sustained fast riding can earn 90 points. An ordinary hit resets the combo. Completion adds 1,000 points, 20 points per remaining second calculated from the remaining ticks, and a collision bonus of 600 with zero hits or 300 with one hit. Your results show the breakdown and rank.

| Rank | Algebra | Lunch |
|---|---|---|
| S | At least 9,500 and three hearts | At least 6,800 and three hearts |
| A | At least 6,800 and two hearts | At least 4,200 and two hearts |
| B | At least 3,500 | At least 2,600 |
| C / F | Lower successful score / failed ride | Lower successful score / failed ride |

Records show the best time and the highest score with its associated rank. They can come from different rides. After a successful improvement, the executable writes `bike-rush-algebra-v07.txt` to its launch directory. The file is plain text. Older V1 times remain readable, and a valid Algebra record opens Lunch on launch. Use **Records → Reset Records** and confirm to clear the two playable missions and relock Lunch. A failed save shows a message on the results screen. If records appear missing, check that you are launching from the same writable directory before making another run.

| Candidate screen | Image |
|---|---|
| Title | [Main menu](../visuals/candidate/native/algebra/title.jpg) |
| Mission setup | [Algebra selection](../visuals/candidate/native/algebra/algebra-selection.jpg) · [Locked Lunch](../visuals/candidate/native/algebra/lunch-locked.jpg) · [Briefing](../visuals/candidate/native/lunch/lunch-brief.jpg) |
| Ride and controls | [Handbook](../visuals/candidate/native/algebra/guide.jpg) · [Lunch ride HUD](../visuals/candidate/native/lunch/lunch-field-gate.jpg) · [Pause](../visuals/candidate/native/lenses/paused.jpg) |
| Results and storage | [Algebra result](../visuals/candidate/native/algebra/algebra-result.jpg) · [Lunch result](../visuals/candidate/native/lunch/lunch-result.jpg) · [Records](../visuals/candidate/native/lunch/records.jpg) · [Reset confirmation](../visuals/candidate/native/reset/reset-confirm.jpg) |
