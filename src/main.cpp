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

void menu(const char* title, const char* const items[], int count, int selected, const char* note) {
    const float center = GetScreenWidth() * 0.5f;
    arcadePanel({center - 278, 77, 556, 530}, paper);
    DrawRectangleRounded({center - 198, 108, 396, 55}, 0.55f, 10, arcadeMint);
    int titleSize = 31;
    while (MeasureText(title, titleSize) > 375 && titleSize > 18) --titleSize;
    centered(title, 135 - titleSize / 2, titleSize);
    for (int i = 0; i < count; ++i) {
        arcadeButton(row(i), items[i], i == selected);
    }
    centered(note, 552, 17);
}

void drawBrief(RideMode mode, int selected) {
    const char* items[]{"Start ride","Back"};
    menu("LATE FOR LINEAR ALGEBRA!",items,2,selected,"");
    centered("Attendance has started.",371,25,accent);
    centered("Ride from Zijing Residence to Teaching Building Six.",415,20);
    centered(TextFormat("%d seconds  /  Three hearts",campusRoute(mode).seconds),462,20);
}

constexpr int tutorialCount = 5;
Rectangle tutorialButton(int index) {
    return {GetScreenWidth() * .5f - 265 + index * 182, 509, 166, 40};
}

void drawTutorial(int page) {
    struct Card { const char* title; const char* first; const char* second; };
    constexpr Card cards[]{
        {"Steer and brake", "Arrow keys or WASD steer, accelerate and slow down.",
         "Hold Space to stop. Release it to return to cruise."},
        {"Make it to class", "Reach Teaching Building Six within 55 seconds.",
         "You have three hearts. A third collision ends the ride."},
        {"Read the riders", "Racers move quickly. Distracted students drift.",
         "Delivery riders carry a rear box. Leave space for groups."},
        {"Pass cleanly", "Safe overtakes and clean crossings build a combo.",
         "Close passes earn more. A collision resets the combo."},
        {"Watch the junction", "STOP and WAIT signals warn of crossing traffic.",
         "Brake early. Cross when you can see a safe gap."}
    };
    const float x = GetScreenWidth() * .5f;
    arcadePanel({x-328,105,656,478}, paper);
    centered(cards[page].title, 139, 34);
    if (page == 0) {
        arcadeButton({x-135,232,128,45},"ARROWS");
        arcadeButton({x+8,232,128,45},"SPACE");
    } else if (page == 1) {
        centered("0:55",204,32);
        for (int i=0;i<3;++i) pixelHeart(int(x)-49+i*34,255,4,{200,79,108,255});
    } else if (page == 2) {
        const Color colors[]{SKYBLUE, {177,157,221,255}, GOLD};
        for (int i=0;i<3;++i) {
            const int cx=int(x)-105+i*105;
            DrawCircle(cx-17,272,12,ink);
            DrawCircle(cx+17,272,12,ink);
            DrawEllipse(cx,242,29,22,colors[i]);
            DrawCircle(cx-7,239,3,ink);
            DrawCircle(cx+7,239,3,ink);
            if (i==2) DrawRectangle(cx-34,245,18,14,ORANGE);
            if (i==1) DrawRectangle(cx+20,244,10,13,ink);
        }
        centered("Racer       Distracted       Delivery",298,19);
    } else if (page == 3) {
        centered("CLOSE CALL!   x3",235,34,accent);
    } else {
        for (int i=0;i<3;++i)
            DrawCircle(int(x)-62+i*62,257,19,i==0 ? RED : i==1 ? GOLD : arcadeMint);
    }
    centered(cards[page].first,365,21);
    centered(cards[page].second,402,21);
    centered(TextFormat("%d / %d",page+1,tutorialCount),462,18);
    if (page>0) arcadeButton(tutorialButton(0),"Previous");
    arcadeButton(tutorialButton(1),"Main menu");
    arcadeButton(tutorialButton(2),page+1<tutorialCount ? "Next" : "Done");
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
    int tutorialPage = 0;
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
            const bool riding = simulation.result() == RouteResult::Riding;
            const bool results = !riding && !clock.paused &&
                !(collision.event.final && !collision.finished()) &&
                (simulation.result() != RouteResult::Arrived || arrival >= 2.9f);
            if (riding && (back || (!clock.paused && arcadeClicked(pauseButton())))) { clock.paused = !clock.paused; selected = 0; }
            else if (IsKeyPressed(KEY_M) || (!riding && back) || (results && arcadeClicked(resultButton(1)))) navigate(Screen::Title);
            else if (!clock.paused && (IsKeyPressed(KEY_R) || (results && arcadeClicked(resultButton(0))))) start(mode);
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
                                                       IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN), IsKeyDown(KEY_SPACE)});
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
                else if (selected == 1) { tutorialPage = 0; navigate(Screen::Controls); }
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
        } else if (screen == Screen::Controls) {
            if (back || arcadeClicked(tutorialButton(1))) navigate(Screen::Title);
            else if (tutorialPage > 0 && (IsKeyPressed(KEY_LEFT) || arcadeClicked(tutorialButton(0)))) --tutorialPage;
            else if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_ENTER) || arcadeClicked(tutorialButton(2))) {
                if (tutorialPage + 1 == tutorialCount) navigate(Screen::Title);
                else ++tutorialPage;
            }
        }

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
            if (!clock.paused && simulation.result() == RouteResult::Riding) arcadeButton(pauseButton(), "Pause");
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
                menu("TSINGHUA BIKE RUSH", items, 3, selected, "You're probably late.");
            } else if (screen == Screen::Missions) {
                const char* items[]{"Late for Linear Algebra!", "Back"};
                menu("MISSION SELECT", items, 2, selected, "Zijing Student Dormitory  /  55 seconds");
            } else if (screen == Screen::Brief) drawBrief(mode, selected);
            else if (screen == Screen::Controls) drawTutorial(tutorialPage);
        }
        EndDrawing();
    }

    renderer.releaseCampus();
    CloseWindow();
    return 0;
}
