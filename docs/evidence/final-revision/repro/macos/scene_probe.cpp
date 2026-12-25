// Isolated native camera and motion fixtures. The production app is run separately.
#include "Renderer.h"
#include "rlgl.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <string>

namespace {
bool writeFrame(const std::string& path) {
    rlDrawRenderBatchActive();
    Image pixels = LoadImageFromScreen();
    if (pixels.width > 960) ImageResize(&pixels, 960, 540);
    const bool saved = ExportImage(pixels, path.c_str());
    UnloadImage(pixels);
    return saved;
}

bool campusProbe(const Renderer& renderer) {
    struct Site { RideMode mode; float distance; float landmarkX; const char* label; };
    const std::array<Site, 4> sites{{
        {RideMode::Class, 105.f, -23.f, "A05-field"},
        {RideMode::Lunch, 108.f, -23.f, "L05-field"},
        {RideMode::Class, 82.f, 19.25f, "A04-courts"},
        {RideMode::Lunch, 132.f, -19.25f, "L06-courts"},
    }};
    bool saved = true;
    for (const Site& site : sites) {
        Simulation ride;
        ride.startRide(site.mode, 2026);
        ride.player.z = site.distance;
        const Camera3D oblique{{site.landmarkX * .08f, 34, -26}, {site.landmarkX * .55f, 0, 2},
                               {0, 1, 0}, 48, CAMERA_ORTHOGRAPHIC};
        for (bool context : {false, true}) {
            BeginDrawing();
            renderer.draw3D(ride, 0, 8.f, .4f, {}, -1, context ? &oblique : nullptr, !context);
            if (!context) renderer.drawHud(ride);
            const std::string name = std::string(site.label) + (context ? "-oblique.jpg" : "-ride.jpg");
            saved = writeFrame(name) && saved;
            EndDrawing();
        }
    }
    return saved;
}

bool arrivalTimings(const Renderer& renderer) {
    std::cout << "Logical " << GetScreenWidth() << 'x' << GetScreenHeight()
              << " framebuffer " << GetRenderWidth() << 'x' << GetRenderHeight() << '\n';
    for (RideMode mode : {RideMode::Class, RideMode::Lunch}) {
        Simulation ride;
        ride.startRide(mode, 2026);
        ride.player.z = static_cast<float>(ride.definition().metres);
        std::array<double, 100> milliseconds{};
        for (int frame = 0; frame < 120; ++frame) {
            const double begin = GetTime();
            BeginDrawing();
            renderer.draw3D(ride, 0, 48.f + frame / 60.f, .4f, {}, 1.f + frame / 100.f);
            renderer.drawHud(ride, {}, {}, false, 1.f + frame / 100.f);
            rlDrawRenderBatchActive();
            EndDrawing();
            if (frame >= 20) milliseconds[frame - 20] = (GetTime() - begin) * 1000;
        }
        std::sort(milliseconds.begin(), milliseconds.end());
        std::cout << (mode == RideMode::Class ? "Algebra" : "Lunch") << " arrival median "
                  << milliseconds[50] << " ms p95 " << milliseconds[95] << " ms\n";
    }
    return true;
}

float speedForFrame(int frame) {
    // About one second at each requested speed and a final stop/restart.
    if (frame < 12) return 0;
    if (frame < 27) return 2.5f;
    if (frame < 42) return 5.f;
    if (frame < 57) return 24.f / 3.6f;
    if (frame < 73) return 10.f;
    if (frame < 79) return 0;
    return 5.f;
}

bool motionProbe(const Renderer& renderer, bool comparison) {
    constexpr float dt = 1.f / 24;
    constexpr Camera3D camera{{5, 1.57f, 1.55f}, {0, .70f, 0}, {0, 1, 0}, 2.18f, CAMERA_ORTHOGRAPHIC};
    constexpr Camera3D gameplay{{.26f, 5.2f, -3}, {0, .35f, .65f}, {0, 1, 0}, 31.f, CAMERA_PERSPECTIVE};
    const std::array<Personality, 8> roles{{Personality::Leisure, Personality::Late, Personality::Distracted,
                                           Personality::Social, Personality::Racer, Personality::Leisure,
                                           Personality::Delivery, Personality::WalkGroup}};
    const std::array<const char*, 8> labels{{"Mochi", "Late", "Distracted", "Social", "Racer", "Leisure",
                                            "Scooter", "Walker"}};
    bool saved = true;
    WorldPreview preview;
    preview.baselineCycling = comparison;
    for (std::size_t role = 0; role < roles.size(); ++role) {
        Rider rider;
        rider.personality = roles[role];
        for (int frame = 0; frame < 192; ++frame) {
            const int segment = frame / 2;
            const float requested = speedForFrame(segment);
            rider.speed = role + 1 == roles.size() && requested > 0 ? 1.6f : requested;
            if (role + 1 == roles.size()) rider.wheel += dt * rider.speed * 5.3f;
            else rider.roll(rider.speed * dt);
            rider.lean = segment >= 82 ? .16f * std::sin((frame - 164) * .21f) : 0.f;
            // Detailed clip for Mochi; sampled controls for every other moving role.
            if (role != 0 && (frame % 2 || (segment != 0 && segment != 18 && segment != 33 && segment != 48 &&
                segment != 65 && segment != 76 && segment != 90))) continue;
            const auto unit = segment >= 85 && role == 0 ? gameplay : camera;
            BeginDrawing();
            renderer.drawCyclistReview(unit, rider, role == 0, preview);
            DrawText(TextFormat("%s   %.0f km/h", labels[role], rider.speed * 3.6f), 24, 22, 24, DARKBLUE);
            const std::string path = TextFormat("%s-%03d.jpg", labels[role], frame);
            saved = writeFrame(path) && saved;
            EndDrawing();
        }
    }
    return saved;
}
}

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    const std::string task = argv[1];
    if (task == "arrivals") SetConfigFlags(FLAG_WINDOW_HIGHDPI);
    InitWindow(1280, 720, "Tsinghua Bike Rush native evidence fixture");
    if (!IsWindowReady()) return 3;
    SetTargetFPS(0);
    Renderer renderer;
    renderer.prepareCampus();
    const bool success = task == "campus" ? campusProbe(renderer) :
                         task == "arrivals" ? arrivalTimings(renderer) : motionProbe(renderer, task == "historical");
    renderer.releaseCampus();
    CloseWindow();
    return success ? 0 : 1;
}
