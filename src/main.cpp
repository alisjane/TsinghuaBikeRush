#include "Renderer.h"
#include "Records.h"
#include "RideClock.h"
#include "ArcadeUi.h"

#include <array>
#include <fstream>
#include <cmath>
#include <string>

namespace {
enum class Screen { Title, Missions, Brief, Ride, Controls };
constexpr Color ink = arcadeInk;
constexpr Color paper = arcadePaper;
constexpr Color accent = arcadeViolet;
constexpr char recordPath[] = "bike-rush-algebra-v07.txt";

void centered(const char* text, int y, int size, Color color = ink) {
    DrawText(text, (GetScreenWidth() - MeasureText(text, size)) / 2, y, size, color);
}

Rectangle row(int index) {
    return {GetScreenWidth() * 0.5f - 200, 227.0f + index * 48, 400, 37};
}

bool choose(int count, int& selected) {
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) selected = (selected + count - 1) % count;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) selected = (selected + 1) % count;
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        for (int i = 0; i < count; ++i) {
            if (CheckCollisionPointRec(GetMousePosition(), row(i))) {
                selected = i;
                return true;
            }
        }
    }
    return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
}

void miniMochi(float x, float y, float scale, float time) {
    const float bounce = std::sin(time * 3.9f) * 7 * scale;
    DrawEllipse(static_cast<int>(x), static_cast<int>(y + 48 * scale), 61 * scale, 11 * scale,
                Fade(ink, 0.19f));
    y += bounce;
    DrawEllipse(static_cast<int>(x), static_cast<int>(y + 5 * scale), 68 * scale, 52 * scale,
                {225, 205, 202, 255});
    DrawEllipse(static_cast<int>(x - 2 * scale), static_cast<int>(y - 2 * scale), 66 * scale,
                47 * scale, paper);
    DrawEllipse(static_cast<int>(x + 16 * scale), static_cast<int>(y - 39 * scale), 47 * scale,
                16 * scale, arcadeViolet);
    for (float sign : {-1.0f, 1.0f}) {
        DrawEllipse(static_cast<int>(x + sign * 21 * scale), static_cast<int>(y + 2 * scale), 4.2f * scale,
                    (std::fmod(time, 3) > 2.8f ? 1.2f : 6.3f) * scale, ink);
        DrawEllipse(static_cast<int>(x + sign * 38 * scale), static_cast<int>(y + 17 * scale), 9 * scale,
                    4 * scale, {239, 168, 173, 255});
    }
}

void menu(const char* title, const char* const items[], int count, int selected, const char* note) {
    const float center = GetScreenWidth() * 0.5f;
    arcadePanel({center - 278, 77, 556, 530}, paper);
    DrawRectangleRounded({center - 198, 108, 396, 55}, 0.55f, 10, arcadeMint);
    centered(title, 119, 31);
    for (int i = 0; i < count; ++i) {
        const bool highlighted = i == selected ||
            (selected >= 0 && CheckCollisionPointRec(GetMousePosition(), row(i)));
        if (highlighted) arcadePanel(row(i), accent);
        centered(items[i], 235 + i * 48, 22, highlighted ? WHITE : ink);
    }
    centered(note, 552, 17);
}

void drawBrief(RideMode mode, int selected, float time = 0) {
    const Route& route = campusRoute(mode);
    const float center = GetScreenWidth() * 0.5f;
    arcadePanel({center - 385, 82, 770, 514}, paper);
    arcadePanel({center - 351, 99, 702, 76}, arcadeViolet);
    centered("LATE FOR 早八!", 118, 39, WHITE);
    const char* items[]{"Start ride", "Back"};
    for (int i = 0; i < 2; ++i) {
        if (i == selected || CheckCollisionPointRec(GetMousePosition(), row(i)))
            arcadePanel(row(i), i == 0 ? arcadeMint : arcadeGold);
        centered(items[i], 235 + i * 48, 23);
    }
    miniMochi(center - 246, 427, 1.28f, time);
    arcadePanel({center - 122, 338, 448, 82}, arcadeGold);
    arcadeWord("ATTENDANCE HAS STARTED!", static_cast<int>(center - 105), 356, 23);
    DrawText("You're still at your dorm. You're going to miss the QR Code!", static_cast<int>(center - 104), 386, 19, ink);
    arcadeWord("REACH TEACHING BUILDING SIX", static_cast<int>(center - 113), 453, 24);
    DrawText(TextFormat("%d seconds     3 hits ends the ride", route.seconds),
             static_cast<int>(center - 112), 493, 20, ink);
}


}

int main(int argc, char** argv) {
    std::ofstream trafficLog;
    if (argc == 3 && std::string(argv[1]) == "--traffic-log") {
        trafficLog.open(argv[2]);
        trafficLog << "elapsed,event,id,x,z,spawn_z,visible,reason\n";
    }
    std::array<Rider, 128> observed{};
    std::array<bool, 128> wasVisible{};
    float nextTrace = 0;
    InitWindow(1280, 720, "Tsinghua Bike Rush | V0.7");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    Simulation simulation;
    Simulation background;
    background.startRoute();
    Renderer renderer;
    renderer.prepareCampus();
    CollisionAnimation collision;
    RideClock clock;
    Records records = Records::load(recordPath);
    Screen screen = Screen::Title;
    RideMode mode = RideMode::Class;
    bool drawIn3D = true;
    bool exit = false;
    bool recorded = false, personalBest = false, saveFailed = false;
    int selected = 0;
    float time = 0, backdrop = 0, goBanner = 0, arrival = -1;
    float perspective = 0.4f;

    const auto navigate = [&](Screen next) { screen = next; selected = 0; };
    const auto start = [&](RideMode ride) {
        mode = ride;
        simulation.startRide(mode);
        navigate(Screen::Ride);
        time = goBanner = 0;
        arrival = -1;
        recorded = personalBest = saveFailed = false;
        collision = {};
        clock = {};
        observed = {};
        wasVisible = {};
        nextTrace = 0;
    };

    while (!exit && !WindowShouldClose()) {
        const float dt = std::min(GetFrameTime(), 0.25f);
        const bool back = IsKeyPressed(KEY_ESCAPE);
        if (screen == Screen::Ride) {
            if (IsKeyPressed(KEY_F1)) drawIn3D = false;
            if (IsKeyPressed(KEY_F2)) drawIn3D = true;
            if (IsKeyPressed(KEY_ONE)) perspective = 0;
            if (IsKeyPressed(KEY_TWO)) perspective = 0.4f;
            if (IsKeyPressed(KEY_THREE)) perspective = 1;
            if (back) { clock.paused = !clock.paused; selected = 0; }
            else if (IsKeyPressed(KEY_M)) navigate(Screen::Title);
            else if (!clock.paused && IsKeyPressed(KEY_R)) start(mode);
            else if (clock.paused && choose(3, selected)) {
                if (selected == 0) clock.paused = false;
                else if (selected == 1) start(mode);
                else navigate(Screen::Title);
            }
            if (screen == Screen::Ride && !clock.paused) {
                const float previous = clock.countdown;
                const float activeTime = clock.advance(dt);
                if (previous > 0 && clock.countdown == 0) goBanner = 0.60f;
                else goBanner = std::max(0.0f, goBanner - dt);
                const bool right = IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT);
                const bool left = IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT);
                time += simulation.update(activeTime, {right - left, IsKeyDown(KEY_W) || IsKeyDown(KEY_UP),
                                                       IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)});
                if (trafficLog && simulation.elapsed() >= nextTrace) {
                    nextTrace = simulation.elapsed() + 0.05f;
                    for (int i = 0; i < simulation.trafficCount(); ++i) {
                        const Rider& rider = simulation.traffic[i];
                        const Rider& before = observed[i];
                        const bool visible = renderer.trafficVisible(simulation, rider, perspective);
                        const auto log = [&](const char* event, const Rider& current, bool onScreen, const char* reason) {
                            trafficLog << simulation.elapsed() << ',' << event << ',' << current.id << ','
                                       << current.x << ',' << current.z << ',' << current.spawnZ << ','
                                       << onScreen << ',' << reason << '\n';
                        };
                        if (before.id && before.active && (rider.id != before.id || !rider.active))
                            log("removed", before, wasVisible[i], rider.id != before.id ? "slot replaced" : rider.removal);
                        if (rider.id && rider.active && rider.id != before.id) log("spawn", rider, visible, "route placement");
                        if (rider.id && rider.active && visible != wasVisible[i])
                            log(visible ? "entered_view" : "left_view", rider, visible, "screen bounds");
                        observed[i] = rider;
                        wasVisible[i] = visible;
                    }
                }
                collision.update(simulation.impact(), dt);
                if (simulation.result() == RouteResult::Arrived) {
                    arrival = std::min(3.0f, std::max(0.0f, arrival) + dt);
                    time += dt;
                }
                if (!recorded && simulation.result() != RouteResult::Riding) {
                    personalBest = records.update(mode, simulation.result() == RouteResult::Arrived,
                                                   simulation.elapsed(), simulation.player.z);
                    saveFailed = personalBest && !records.save(recordPath);
                    recorded = true;
                }
            }
        } else if (screen == Screen::Title) {
            if (back) exit = true;
            else if (choose(3, selected)) {
                if (selected == 0) navigate(Screen::Missions);
                else if (selected == 1) navigate(Screen::Controls);
                else exit = true;
            }
        } else if (screen == Screen::Missions) {
            if (back) navigate(Screen::Title);
            else if (choose(2, selected)) {
                if (selected == 1) navigate(Screen::Title);
                else navigate(Screen::Brief);
            }
        } else if (screen == Screen::Brief) {
            if (back) navigate(Screen::Missions);
            else if (choose(2, selected)) {
                if (selected == 0) start(mode);
                else navigate(Screen::Missions);
            }
        } else if (back || IsKeyPressed(KEY_ENTER)) navigate(Screen::Title);

        if (screen != Screen::Ride) {
            backdrop += dt;
            background.update(dt, {0, false, false});
            if (background.result() != RouteResult::Riding || background.player.z > 29) background.startRoute();
        }
        BeginDrawing();
        if (screen == Screen::Ride) {
            if (drawIn3D) renderer.draw3D(simulation, simulation.cameraX(), time, perspective, collision, arrival);
            else renderer.draw2D(simulation, simulation.cameraX(), time);
            renderer.drawHud(simulation, collision, personalBest, saveFailed, arrival);
            if (clock.paused) {
                const char* items[]{"Resume", "Restart", "Main Menu"};
                menu("Paused", items, 3, selected, "Ride timer paused");
            } else if (clock.countdown > 0 || goBanner > 0) {
                arcadePanel({GetScreenWidth() / 2.0f - 80, 267, 160, 112}, arcadeGold);
                centered(clock.countdown > 0 ? TextFormat("%d", static_cast<int>(std::ceil(clock.countdown))) : "GO",
                         288, 60, accent);
            }
        } else {
            if (screen == Screen::Brief) {
                Simulation preview;
                preview.startRide(mode);
                preview.player.z = static_cast<float>(preview.definition().metres) - 6;
                renderer.draw3D(preview, 0, backdrop, perspective);
            } else renderer.draw3D(background, 0, backdrop, perspective);
            if (screen == Screen::Title) {
                const char* items[]{"Start Game", "How to Play", "Exit"};
                menu("TSINGHUA BIKE RUSH", items, 3, selected, "Don't be late to your 早八");
                miniMochi(GetScreenWidth() * 0.5f, 472, 1.11f, backdrop);
            } else if (screen == Screen::Missions) {
                const char* items[]{"Late for Linear Algebra!", "Back"};
                menu("MISSION SELECT", items, 2, selected, "Zijing Student Dormitory  /  55 seconds");
                miniMochi(GetScreenWidth() * 0.5f, 440, 1.11f, backdrop);
            } else if (screen == Screen::Brief) drawBrief(mode, selected, backdrop);
            else if (screen == Screen::Controls) {
                const char* items[]{"Arrow keys or WASD", "Tap or hold to steer", "Up accelerates / Down brakes",
                                    "Esc pauses / R retries", "Clean passes build your combo"};
                menu("How to Play", items, 5, -1, "ESC to return");

            }
        }
        EndDrawing();
    }

    renderer.releaseCampus();
    CloseWindow();
    return 0;
}
