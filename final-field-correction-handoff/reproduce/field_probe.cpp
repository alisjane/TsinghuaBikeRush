// Native visual regression fixture. Production app replays are evaluated separately.
#include "Renderer.h"
#include "rlgl.h"

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

bool capture(const std::string& name) {
    rlDrawRenderBatchActive();
    Image frame = LoadImageFromScreen();
    if (frame.width > 1280) ImageResize(&frame, 1280, 720);
    const bool saved = ExportImage(frame, name.c_str());
    UnloadImage(frame);
    return saved;
}

void benchmarkField(const Renderer& renderer) {
    for (RideMode mode : {RideMode::Class, RideMode::Lunch}) {
        Simulation ride;
        ride.startRide(mode, 2026);
        std::vector<double> samples;
        for (int frame = 0; frame < 220; ++frame) {
            ride.player.z = 89.f + 37.f * (frame % 100) / 99;
            const double start = GetTime();
            BeginDrawing();
            renderer.draw3D(ride, 0, 8.f + frame / 60.f);
            renderer.drawHud(ride);
            EndDrawing();
            if (frame >= 20) samples.push_back(1000 * (GetTime() - start));
        }
        std::sort(samples.begin(),samples.end());
        std::cout << (mode == RideMode::Class ? "Algebra" : "Lunch")
                  << " field " << samples.size() << " frames, median "
                  << (samples[99] + samples[100]) / 2 << " ms p95 " << samples[189] << " ms\n";
    }
}

int main(int argc, char** argv) {
    const bool timings = argc == 2 && std::string(argv[1]) == "--benchmark";
    if (timings) SetConfigFlags(FLAG_WINDOW_HIGHDPI);
    InitWindow(1280, 720, "Tsinghua Bike Rush field review");
    if (!IsWindowReady()) return 3;
    SetTargetFPS(0);
    Renderer renderer;
    renderer.prepareCampus();
    if (timings) {
        std::cout << "Logical " << GetScreenWidth() << 'x' << GetScreenHeight() << " framebuffer "
                  << GetRenderWidth() << 'x' << GetRenderHeight() << '\n';
        benchmarkField(renderer);
        renderer.releaseCampus();
        CloseWindow();
        return 0;
    }
    bool saved = true;
    for (RideMode mode : {RideMode::Class, RideMode::Lunch}) {
        Simulation ride;
        ride.startRide(mode, 2026);
        const std::string label = mode == RideMode::Class ? "algebra" : "lunch";
        ride.player.z = 104.f;
        const Camera3D elevated{{-2, 42, -31}, {-13.5f, 0, 5}, {0, 1, 0}, 54, CAMERA_ORTHOGRAPHIC};
        const Camera3D top{{-14, 58, 5}, {-14, 0, 5}, {0, 0, 1}, 52, CAMERA_ORTHOGRAPHIC};
        for (bool plan : {false, true}) {
            const Camera3D& camera = plan ? top : elevated;
            BeginDrawing();
            renderer.draw3D(ride, 0, 8, .4f, {}, -1, &camera, false);
            saved = capture(label + (plan ? "-top.png" : "-elevated.png")) && saved;
            EndDrawing();
        }
        if (mode == RideMode::Class) {
            WorldPreview historical;
            historical.baselineScenery = true;
            BeginDrawing();
            renderer.draw3D(ride, 0, 8, .4f, {}, -1, &top, false, historical);
            saved = capture("historical-top.png") && saved;
            EndDrawing();
            for (int time : {18, 32, 46, 58}) {
                BeginDrawing();
                renderer.draw3D(ride, 0, float(time), .4f, {}, -1, &top, false);
                saved = capture("runner-" + std::to_string(time) + ".png") && saved;
                EndDrawing();
            }
        }
        for (int distance : {79, 96, 105, 115, 128, 135}) {
            ride.player.z = float(distance);
            BeginDrawing();
            renderer.draw3D(ride, 0, 8);
            renderer.drawHud(ride);
            saved = capture(label + "-ride-" + std::to_string(distance) + ".png") && saved;
            EndDrawing();
        }
        ride.player.z = 104.f;
        for (float lens : {0.f,.4f,1.f}) {
            BeginDrawing();
            renderer.draw3D(ride, 0, 8, lens);
            renderer.drawHud(ride);
            saved = capture(label + "-field-lens-" + std::to_string(int(lens * 10)) + ".png") && saved;
            EndDrawing();
        }
        ride.player.z = 90.f;
        BeginDrawing();
        renderer.draw2D(ride, 0, 8);
        renderer.drawHud(ride);
        saved = capture(label + "-projected.png") && saved;
        EndDrawing();
    }
    renderer.releaseCampus();
    CloseWindow();
    std::cout << (saved ? "Field captures exported\n" : "Field capture failed\n");
    return saved ? 0 : 2;
}
