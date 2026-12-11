#include "Renderer.h"
#include "Records.h"
#include "RideClock.h"
#include "ArcadeUi.h"

#include <array>
#include <fstream>
#include <cmath>
#include <string>

namespace {
enum class Screen { Title, Missions, Brief, Ride, Controls, Records };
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
        if (*items[i]) arcadeButton(row(i), items[i], i == selected);
    }
    centered(note, 552, 17);
}

void drawBrief(RideMode mode, int selected) {
    const char* items[]{"Start ride","Back"};
    const Route& route = campusRoute(mode);
    menu(route.title,items,2,selected,"");
    centered(route.story,371,17,accent);
    centered(TextFormat("Destination  %s",zoneName(route.destination)),415,20);
    centered(TextFormat("%d seconds  /  Three hearts",route.seconds),462,20);
    centered(mode == RideMode::Class ? "Zijing Residence to the academic district"
                                   : "Academic district to Zijing via the sports field",507,16);
}

constexpr int tutorialCount = 5;
Rectangle tutorialButton(int index) {
    return {GetScreenWidth() * .5f - 265 + index * 182, 509, 166, 40};
}

void arrowKey(Rectangle key,int dx,int dy) {
    keycap(key,"");
    const Vector2 c{key.x+key.width/2,key.y+key.height/2};
    const Vector2 tip{c.x+dx*8,c.y+dy*8};
    DrawLineEx({c.x-dx*8,c.y-dy*8},tip,2,ink);
    for (float side : {-1.f,1.f})
        DrawLineEx(tip,{tip.x-dx*6+dy*side*5,tip.y-dy*6+dx*side*5},2,ink);
}

void drawTutorial(int page,const Renderer& renderer,float time) {
    constexpr const char* titles[]{"Steer and brake","Make it to class","Read the riders",
                                  "Pass cleanly","Watch the junction"};
    const float x = GetScreenWidth() * .5f;
    arcadePanel({x-328,105,656,478}, paper);
    centered(titles[page],139,34);
    if (page == 0) {
        keycap({x-129,194,37,31},"W");
        arrowKey({x+91,194,37,31},0,-1);
        constexpr const char* letters[]{"A","S","D"};
        for (int i=0;i<3;++i) {
            keycap({x-170+i*41,231,37,31},letters[i]);
            arrowKey({x+50+i*41,231,37,31},i-1,i==1 ? 1 : 0);
        }
        centered("W / Up accelerates. S / Down slows.",279,18);
        centered("A / Left steers left. D / Right steers right.",304,18);
        keycap({x-192,338,137,30},"SPACE");
        DrawText("Hold to stop quickly. Release to cruise.",int(x-40),345,16,ink);
        keycap({x-192,389,65,30},"ESC");
        DrawText("Pause or resume the ride.",int(x-112),396,16,ink);
    } else if (page == 1) {
        centered("0:55",197,37,accent);
        for (int i=0;i<3;++i) pixelHeart(int(x)-55+i*42,254,4,{200,79,108,255});
        DrawRectangleRounded({x-170,304,340,9},.75f,8,Fade(arcadeInk,.20f));
        DrawRectangleRounded({x-170,304,213,9},.75f,8,arcadeMint);
        DrawCircle(int(x+170),308,7,accent);
        centered("Reach Sixth Teaching Building before time runs out.",354,19);
        centered("The third collision ends the ride.",391,19);
    } else if (page == 2) {
        renderer.drawTrafficGuide(x-280,181,time);
        constexpr const char* labels[]{"Courier","Speed cyclist","Distracted","Leisure","Controller"};
        for (int i=0;i<5;++i) {
            const int cx=int(x)+(i-2)*112;
            DrawText(labels[i],cx-MeasureText(labels[i],15)/2,280,15,accent);
        }
        centered("Couriers change pace quickly. Speed cyclists commit to fast passes.",315,16);
        centered("Distracted riders drift. Leisure riders keep a steady pace.",345,16);
        centered("Controllers raise a red paddle while crossing traffic moves.",375,16);
        centered("Watch for social riders traveling together.",405,16);
    } else if (page == 3) {
        centered("NICE OVERTAKE!    CLOSE CALL!    x3",221,25,accent);
        centered("Safe overtakes and clean crossings build a combo.",316,19);
        centered("Close passes earn more points.",353,19);
        centered("A collision breaks your combo.",390,19);
    } else {
        constexpr Color tones[]{Color{201,75,103,255},arcadeGold,arcadeMint};
        constexpr const char* signals[]{"STOP","WAIT","GO"};
        for (int i=0;i<3;++i) {
            const int cx=int(x)-108+i*108;
            DrawCircle(cx,229,19,tones[i]);
            DrawText(signals[i],cx-MeasureText(signals[i],17)/2,256,17,ink);
        }
        centered("Brake before the stripes when you see STOP or WAIT.",324,19);
        centered("Check both directions and ride through a clear gap.",360,19);
        centered("Keep the crossing clear while you wait.",396,19);
    }
    centered(TextFormat("%d / %d",page+1,tutorialCount),462,18);
    if (page>0) arcadeButton(tutorialButton(0),"Back");
    arcadeButton(tutorialButton(1),"Main menu");
    arcadeButton(tutorialButton(2),page+1<tutorialCount ? "Next" : "Done");
}

Rectangle arrivalSkip() { return {GetScreenWidth() - 164.f,GetScreenHeight() - 63.f,142,37}; }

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
    bool pendingUnlock = false;
    float unlockTime = 0;
    float failureTime = 0;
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
        pendingUnlock = false;
        unlockTime = failureTime = 0;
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
            const bool unlocking = pendingUnlock && arrival >= 2.9f;
            const bool results = !riding && !unlocking && !clock.paused &&
                (simulation.result() == RouteResult::Arrived || failureTime >= .75f) &&
                !(collision.event.final && !collision.finished()) &&
                (simulation.result() != RouteResult::Arrived || arrival >= 2.9f);
            if (unlocking) {
                unlockTime += dt;
                if (unlockTime >= 4 || back || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) ||
                    arcadeClicked(arrivalSkip())) pendingUnlock = false;
            } else if (!riding && simulation.result() != RouteResult::Arrived && failureTime < .75f &&
                       (back || IsKeyPressed(KEY_ENTER))) failureTime = .75f;
            else if (riding && (back || (!clock.paused && arcadeClicked(pauseButton())))) { clock.paused = !clock.paused; selected = 0; }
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
                    if (arrival < 2.9f && (IsKeyPressed(KEY_ENTER) || arcadeClicked(arrivalSkip()))) arrival = 3;
                    time += dt;
                }
                if (!riding && simulation.result() != RouteResult::Arrived) failureTime += dt;
                if (!recorded && simulation.result() != RouteResult::Riding) {
                    const bool wasUnlocked = records.lunchUnlocked();
                    personalBest = records.update(mode, simulation.result() == RouteResult::Arrived,
                                                   simulation.elapsed(), simulation.player.z);
                    saveFailed = personalBest && !records.save(recordPath);
                    pendingUnlock = !wasUnlocked && records.lunchUnlocked();
                    recorded = true;
                }
            }
        } else if (screen == Screen::Title) {
            if (back) exit = true;
            else if (choose(4, selected)) {
                if (selected == 0) navigate(Screen::Missions);
                else if (selected == 1) { tutorialPage = 0; navigate(Screen::Controls); }
                else if (selected == 2) navigate(Screen::Records);
                else exit = true;
            }
        } else if (screen == Screen::Missions) {
            if (back) navigate(Screen::Title);
            else if (choose(3, selected)) {
                if (selected == 2) navigate(Screen::Title);
                else if (selected == 0 || records.lunchUnlocked()) {
                    mode = selected == 0 ? RideMode::Class : RideMode::Lunch;
                    navigate(Screen::Brief);
                }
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
        } else if (screen == Screen::Records && (back || choose(1,selected))) navigate(Screen::Title);

        if (screen != Screen::Ride) {
            backdrop += dt;
            background.update(dt, {0, false, false});
            if (background.result() != RouteResult::Riding || background.player.z > 29) background.startRoute();
        }
        BeginDrawing();
        if (screen == Screen::Ride) {
            if (drawIn3D || arrival >= 0) renderer.draw3D(simulation, simulation.cameraX(), time, perspective, collision, arrival);
            else renderer.draw2D(simulation, simulation.cameraX(), time);
            const bool unlocking = pendingUnlock && arrival >= 2.9f;
            const bool reacting = simulation.result() != RouteResult::Riding &&
                                  simulation.result() != RouteResult::Arrived && failureTime < .75f;
            renderer.drawHud(simulation,collision,personalBest,saveFailed,arrival,
                             records.missionSeconds[static_cast<int>(mode)-1], !unlocking && !reacting);
            if (unlocking || reacting) {
                const float x=GetScreenWidth()*.5f;
                arcadePanel({x-280,246,560,153},unlocking ? arcadeMint : paper);
                centered(unlocking ? "LUNCH FRENZY UNLOCKED!" : "Mochi needs a moment.",269,27);
                centered(unlocking ? "Friends: We saved you a seat at Zijing Canteen." : "Even the bicycle looks disappointed.",315,18);
                if (unlocking) {
                    centered("Mochi: I just parked!",352,19);
                    arcadeButton(arrivalSkip(),"Skip  [Enter]");
                }
            }
            if (!clock.paused && simulation.result() == RouteResult::Riding) arcadeButton(pauseButton(),"II",false,false);
            if (arrival >= 0 && arrival < 2.9f) arcadeButton(arrivalSkip(),"Skip  [Enter]");
            if (clock.paused) {
                const char* items[]{"Resume", "Retry", "Main Menu"};
                menu("Paused", items, 3, selected, "");
                const float x = GetScreenWidth() * .5f;
                keycap({x-135,486,56,30},"ESC",14);
                DrawText("Resume",int(x-68),492,17,ink);
                keycap({x+32,486,34,30},"M",14);
                DrawText("Main Menu",int(x+78),492,17,ink);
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
            } else renderer.draw3D(background,0,backdrop,perspective,{},-1,nullptr,screen!=Screen::Title);
            if (screen == Screen::Title) {
                const char* items[]{"Start Game", "How to Play", "Records", "Exit"};
                menu("TSINGHUA BIKE RUSH", items, 4, selected, "You're probably late.");
            } else if (screen == Screen::Missions) {
                const char* items[]{"Late for Linear Algebra!", "", "Back"};
                menu("MISSION SELECT", items, 3, selected, "");
                if (records.lunchUnlocked()) arcadeButton(row(1),"Lunch Frenzy  [HARD]",selected==1);
                else {
                    const Rectangle locked=row(1);
                    arcadePanel(locked,{219,215,230,255});
                    DrawRectangleRounded({locked.x+22,locked.y+10,14,12},.45f,6,accent);
                    DrawRectangle(int(locked.x+20),int(locked.y+17),18,13,accent);
                    centered("Lunch Frenzy  [LOCKED]",int(locked.y+8),19);
                }
                centered("9:50 AM Race  /  NORMAL  /  Sixth Teaching Building",410,18);
                centered("Your friends left you for Zijing Canteen!",446,18);
                centered(records.lunchUnlocked() ? "HARD  /  Zijing Canteen" :
                         "Complete Late for Linear Algebra to unlock",479,18);
            } else if (screen == Screen::Brief) drawBrief(mode, selected);
            else if (screen == Screen::Controls) drawTutorial(tutorialPage,renderer,backdrop);
            else if (screen == Screen::Records) {
                const char* items[]{"Back"};
                menu("RECORDS",items,1,selected,"");
                centered("Late for Linear Algebra!",361,23);
                centered(records.missionSeconds[0]>0 ? TextFormat("Best time  %.2f s",records.missionSeconds[0])
                                                     : "Finish a ride to set your best time.",410,20);
                centered("Lunch Frenzy",463,23);
                centered(records.missionSeconds[1]>0 ? TextFormat("Best time  %.2f s",records.missionSeconds[1])
                                                     : "No successful Lunch ride yet.",505,20);
            }
        }
        EndDrawing();
    }

    renderer.releaseCampus();
    CloseWindow();
    return 0;
}
