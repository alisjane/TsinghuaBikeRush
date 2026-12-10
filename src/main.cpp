#include "Renderer.h"
#include "Records.h"

#include <algorithm>

namespace {
enum class Screen { Menu, Missions, Ride, Controls, Records };
constexpr Color ink{72, 88, 109, 255};
constexpr Color paper{250, 239, 216, 250};
constexpr Color accent{75, 154, 140, 255};
constexpr char recordPath[] = "bike-rush-records.txt";

void centered(const char* text, int y, int size, Color color = ink) {
    DrawText(text, (GetScreenWidth() - MeasureText(text, size)) / 2, y, size, color);
}

void menu(const char* title, const char* const items[], int size, int selected, const char* help) {
    DrawRectangleRounded({GetScreenWidth() * 0.5f - 248, 83, 496, 530}, 0.10f, 12, paper);
    centered(title, 130, 37);
    for (int i = 0; i < size; ++i) {
        if (i == selected) {
            DrawRectangleRounded({GetScreenWidth() * 0.5f - 184, 224.0f + i * 48,
                                  368, 36}, 0.45f, 8, accent);
        }
        centered(items[i], 231 + i * 48, 22, i == selected ? WHITE : ink);
    }
    centered(help, 550, 17);
}
}

int main() {
    InitWindow(1280, 720, "Tsinghua Bike Rush | V0.4");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    Simulation simulation;
    Renderer renderer;
    renderer.prepareCampus();
    CollisionAnimation collision;
    Records records = Records::load(recordPath);
    Screen screen = Screen::Menu;
    RideMode mode = RideMode::Class;
    bool three = true;
    bool closed = false;
    bool recorded = false;
    bool personalBest = false;
    bool saveFailed = false;
    int selected = 0;
    float time = 0;
    float perspective = 0.4f;
    const auto start = [&](RideMode ride) {
        mode = ride;
        simulation.startRide(mode);
        screen = Screen::Ride;
        time = 0;
        recorded = personalBest = saveFailed = false;
        collision = {};
    };
    const auto back = [&] {
        screen = Screen::Menu;
        selected = 0;
    };

    while (!closed && !WindowShouldClose()) {
        const float dt = GetFrameTime();
        if (screen == Screen::Ride) {
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_M)) back();
            else if (IsKeyPressed(KEY_R)) start(mode);
            if (IsKeyPressed(KEY_F1)) three = false;
            if (IsKeyPressed(KEY_F2)) three = true;
            if (IsKeyPressed(KEY_ONE)) perspective = 0;
            if (IsKeyPressed(KEY_TWO)) perspective = 0.4f;
            if (IsKeyPressed(KEY_THREE)) perspective = 1;
            if (screen == Screen::Ride) {
                const bool right = IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT);
                const bool left = IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT);
                time += simulation.update(dt, {right - left, IsKeyDown(KEY_W) || IsKeyDown(KEY_UP),
                                               IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)});
                collision.update(simulation.impact(), dt);
                if (!recorded && simulation.result() != RouteResult::Riding && collision.finished()) {
                    personalBest = records.update(mode, simulation.result() == RouteResult::Arrived,
                                                  simulation.elapsed(), simulation.player.z);
                    saveFailed = personalBest && !records.save(recordPath);
                    recorded = true;
                }
            }
        } else if (screen == Screen::Menu || screen == Screen::Missions) {
            const int count = 5;
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) selected = (selected + count - 1) % count;
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) selected = (selected + 1) % count;
            if (IsKeyPressed(KEY_ESCAPE)) {
                if (screen == Screen::Menu) closed = true;
                else back();
            } else if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                if (screen == Screen::Missions) {
                    if (selected == 4) back();
                    else start(static_cast<RideMode>(selected + 1));
                } else {
                    switch (selected) {
                    case 0: screen = Screen::Missions; selected = 0; break;
                    case 1: start(RideMode::Endless); break;
                    case 2: screen = Screen::Controls; break;
                    case 3: screen = Screen::Records; break;
                    case 4: closed = true; break;
                    }
                }
            }
        } else if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)) back();

        BeginDrawing();
        if (three || screen != Screen::Ride)
            renderer.draw3D(simulation, simulation.cameraX(), time, perspective, collision);
        else renderer.draw2D(simulation, simulation.cameraX(), time);
        if (screen == Screen::Ride) renderer.drawHud(simulation, collision, personalBest, saveFailed);
        else if (screen == Screen::Menu) {
            const char* items[]{"Destination Missions", "Endless Mode", "Controls", "Records", "Exit"};
            menu("Tsinghua Bike Rush", items, 5, selected, "UP / DOWN to select   ENTER to confirm");
        } else if (screen == Screen::Missions) {
            const char* items[]{"Late for Class  /  90 s", "Lunch Rush  /  100 s",
                                "Campus Crossing  /  120 s", "Dinner Rush  /  100 s", "Back"};
            menu("Destination Missions", items, 5, selected, "UP / DOWN to select   ENTER to ride");
        } else if (screen == Screen::Controls) {
            const char* items[]{"Arrow keys or WASD", "Left / Right to steer", "Up to accelerate   Down to brake",
                                "R to retry   M for menu", "F1 / F2 to switch views"};
            menu("Controls", items, 5, -1, "ESC to return");
        } else {
            const char* items[5]{};
            for (int i = 0; i < 4; ++i) {
                items[i] = records.missionSeconds[i] > 0
                    ? TextFormat("%s  %.2f s", campusRoutes[i + 1].title, records.missionSeconds[i])
                    : TextFormat("%s  --", campusRoutes[i + 1].title);
            }
            // Raylib's TextFormat uses rotating buffers. Display the fifth row separately.
            items[4] = " ";
            menu("Records", items, 5, -1, "ESC to return");
            centered(TextFormat("Endless  %.0f m  /  %.1f s", records.endlessMetres, records.endlessSeconds), 423, 22);
        }
        EndDrawing();
    }
    renderer.releaseCampus();
    CloseWindow();
}
