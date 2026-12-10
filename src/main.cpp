#include "Renderer.h"
#include "Records.h"
#include "RideClock.h"

#include <array>
#include <cmath>
#include <string>

namespace {
enum class Screen { Title, Missions, Brief, Ride, Controls, Records };
constexpr Color ink{72, 88, 109, 255};
constexpr Color paper{250, 239, 216, 250};
constexpr Color accent{75, 154, 140, 255};
constexpr char recordPath[] = "bike-rush-records.txt";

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

void menu(const char* title, const char* const items[], int count, int selected, const char* note) {
    const float center = GetScreenWidth() * 0.5f;
    DrawRectangleRounded({center - 272, 86, 544, 524}, 0.10f, 12, paper);
    DrawRectangleRounded({center - 43, 110, 86, 6}, 0.6f, 6, accent);
    centered(title, 132, 35);
    for (int i = 0; i < count; ++i) {
        const bool highlighted = i == selected;
        if (highlighted) DrawRectangleRounded(row(i), 0.45f, 8, accent);
        centered(items[i], 235 + i * 48, 21, highlighted ? WHITE : ink);
    }
    centered(note, 555, 17);
}

void drawBrief(RideMode mode, int selected) {
    const Route& route = campusRoute(mode);
    const float center = GetScreenWidth() * 0.5f;
    DrawRectangleRounded({center - 340, 85, 680, 485}, 0.10f, 12, paper);
    centered(route.title, 111, 35);
    centered(zoneName(route.destination), 157, 21, accent);
    const char* items[]{"Start ride", "Back"};
    for (int i = 0; i < 2; ++i) {
        if (i == selected) DrawRectangleRounded(row(i), 0.45f, 8, accent);
        centered(items[i], 235 + i * 48, 21, i == selected ? WHITE : ink);
    }
    centered(route.story, 353, 17);
    centered(TextFormat("Reach the entrance  /  %d seconds  /  fewer than 3 hits", route.seconds), 386, 19);
    constexpr float segment = 600.0f / campusBlocks.size();
    const float start = center - 300;
    for (int block = 0; block < static_cast<int>(campusBlocks.size()); ++block) {
        const bool ridesHere = campusIndex(block - route.startBlock) <= route.metres / campusBlockMetres;
        const Color tone = ridesHere ? accent : Color{194, 194, 174, 255};
        DrawRectangle(static_cast<int>(start + block * segment), 453, static_cast<int>(segment) - 1, 12, tone);
    }
    const float end = start + worldBlock(mode, route.metres / campusBlockMetres) * segment + segment / 2;
    DrawCircle(static_cast<int>(end), 459, 8.2f, Color{192, 131, 118, 255});
    centered("SHARED CAMPUS CIRCUIT", 492, 15);
}

std::string bestLabel(const Records& records, int mission) {
    const float best = records.missionSeconds[mission];
    return std::string(campusRoutes[mission + 1].title) +
           (best == 0 ? "  --" : TextFormat("  %.2f s", best));
}
}

int main() {
    InitWindow(1280, 720, "Tsinghua Bike Rush | V0.6");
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
            else if (!clock.paused && simulation.result() == RouteResult::Arrived &&
                     arrival >= 2.9f && mode >= RideMode::Class && mode < RideMode::Dinner &&
                     IsKeyPressed(KEY_ENTER)) {
                mode = static_cast<RideMode>(static_cast<int>(mode) + 1);
                navigate(Screen::Brief);
            } else if (clock.paused && choose(3, selected)) {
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
            if (IsKeyPressed(KEY_F4)) start(RideMode::Preview);
            else if (back) exit = true;
            else if (choose(5, selected)) {
                switch (selected) {
                case 0: navigate(Screen::Missions); break;
                case 1: start(RideMode::Endless); break;
                case 2: navigate(Screen::Controls); break;
                case 3: navigate(Screen::Records); break;
                case 4: exit = true; break;
                }
            }
        } else if (screen == Screen::Missions) {
            if (back) navigate(Screen::Title);
            else if (choose(5, selected)) {
                if (selected == 4) navigate(Screen::Title);
                else { mode = static_cast<RideMode>(selected + 1); navigate(Screen::Brief); }
            }
        } else if (screen == Screen::Brief) {
            if (back) navigate(Screen::Missions);
            else if (choose(2, selected)) {
                if (selected == 0) start(mode);
                else navigate(Screen::Missions);
            }
        } else if (back || IsKeyPressed(KEY_ENTER)) navigate(Screen::Title);

        backdrop += dt;
        background.update(dt, {0, false, false});
        if (background.result() != RouteResult::Riding || background.player.z > 29) background.startRoute();
        BeginDrawing();
        if (screen == Screen::Ride) {
            if (drawIn3D) renderer.draw3D(simulation, simulation.cameraX(), time, perspective, collision, arrival);
            else renderer.draw2D(simulation, simulation.cameraX(), time);
            renderer.drawHud(simulation, collision, personalBest, saveFailed, arrival);
            if (clock.paused) {
                const char* items[]{"Resume", "Restart", "Main Menu"};
                menu("Paused", items, 3, selected, "Ride timer paused");
            } else if (clock.countdown > 0 || goBanner > 0) {
                DrawRectangleRounded({GetScreenWidth() / 2.0f - 60, 276, 120, 96}, 0.25f, 8, paper);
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
                const char* items[]{"Start Game", "Endless Mode", "How to Play", "Records", "Exit"};
                menu("TSINGHUA BIKE RUSH", items, 5, selected, "You're probably late.");
            } else if (screen == Screen::Missions) {
                const char* items[]{campusRoutes[1].title, campusRoutes[2].title,
                                    campusRoutes[3].title, campusRoutes[4].title, "Back"};
                menu("Destination Missions", items, 5, selected, "Choose a ride");
            } else if (screen == Screen::Brief) drawBrief(mode, selected);
            else if (screen == Screen::Controls) {
                const char* items[]{"Arrow keys or WASD", "Tap or hold to steer", "Up accelerates / Down brakes",
                                    "Esc pauses / R retries", "F1/F2 change view / F4 practice from title"};
                menu("How to Play", items, 5, -1, "ESC to return");
            } else if (screen == Screen::Records) {
                std::array<std::string, 5> labels{};
                for (int i = 0; i < 4; ++i) labels[i] = bestLabel(records, i);
                labels[4] = TextFormat("Endless  %.0f m / %.1f s", records.endlessMetres, records.endlessSeconds);
                const char* items[]{labels[0].c_str(), labels[1].c_str(), labels[2].c_str(),
                                    labels[3].c_str(), labels[4].c_str()};
                menu("Records", items, 5, -1, "ESC to return");
            }
        }
        EndDrawing();
    }

    renderer.releaseCampus();
    CloseWindow();
    return 0;
}
