#include "Renderer.h"
#include "Records.h"
#include "RideClock.h"
#include "ArcadeUi.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <cmath>
#include <string>
#include <string_view>

namespace {
enum class Screen { Title, Missions, Brief, Ride, Controls, Records };
constexpr Color ink = arcadeInk;
constexpr Color paper = arcadePaper;
constexpr Color accent = arcadeViolet;
constexpr float failureReactionSeconds = 1.35f;
constexpr char recordPath[] = "bike-rush-algebra-v07.txt";

void centered(const char* text, int y, int size, Color color = ink) {
    DrawText(text, (GetScreenWidth() - MeasureText(text, size)) / 2, y, size, color);
}

Rectangle row(int index) {
    return {GetScreenWidth() * 0.5f - 200, 227.0f + index * 48, 400, 37};
}

Rectangle missionCard(int index) {
    return {GetScreenWidth() * .5f - 420 + index * 429, 193, 411, 352};
}

Rectangle missionChoice(int index) {
    return index == 2 ? Rectangle{GetScreenWidth() * .5f - 92, 570, 184, 39} : missionCard(index);
}

bool choose(int count, int& selected, Rectangle (*bounds)(int) = row, int disabled = -1) {
    const int direction = (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S) || IsKeyPressed(KEY_RIGHT)) -
                          (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_LEFT));
    if (direction) {
        do { selected = (selected + count + direction) % count; } while (selected == disabled);
    }
    for (int i = 0; i < count; ++i) {
        if (i != disabled && arcadeClicked(bounds(i))) {
            selected = i;
            return true;
        }
    }
    return selected != disabled && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE));
}

void menu(const char* title, const char* const items[], int count, int selected, const char* note) {
    const float center = GetScreenWidth() * 0.5f;
    arcadePanel({center - 278, 77, 556, 530}, paper);
    DrawRectangleRounded({center - 198, 108, 396, 55}, 0.55f, 10, arcadeMint);
    int titleSize = 31;
    while (MeasureText(title, titleSize) > 375 && titleSize > 18) --titleSize;
    centered(title, 135 - titleSize / 2, titleSize);
    for (int i = 0; i < count; ++i) {
        const std::string_view label = items[i];
        const UiIcon icon = label == "BACK" ? UiIcon::Back : label == "MENU" ? UiIcon::Home : UiIcon::None;
        arcadeButton(row(i), items[i], i == selected, icon);
    }
    centered(note, 552, 17);
}

void cardText(const char* label, Rectangle box, int offset, int size, Color color = ink) {
    DrawText(label,int(box.x+(box.width-MeasureText(label,size))/2),int(box.y+offset),size,color);
}

void routeDetails(const Route& route, Rectangle box, int offset, bool brief = false) {
    arcadeIcon(UiIcon::Pin,{box.x+25,box.y+offset+9},accent);
    DrawText(zoneName(route.destination),int(box.x+41),int(box.y+offset),18,ink);
    arcadeIcon(UiIcon::Clock,{box.x+25,box.y+offset+36},accent);
    DrawText(TextFormat("%d seconds",route.seconds),int(box.x+41),int(box.y+offset+27),18,ink);
    if (brief) {
        pixelHeart(int(box.x+19),int(box.y+offset+57),2,{201,75,103,255});
        DrawText("Three collisions end the ride.",int(box.x+41),int(box.y+offset+54),18,ink);
    }
}

void drawCards(const Renderer& renderer, const Records& records, int selected, bool recordScreen) {
    const float center = GetScreenWidth() * .5f;
    arcadePanel({center-248,91,496,61},paper);
    centered(recordScreen ? "RECORDS" : "SELECT YOUR DIFFICULTY",109,30);
    for (int i=0;i<2;++i) {
        const RideMode mode = i == 0 ? RideMode::Class : RideMode::Lunch;
        const Route& route = campusRoute(mode);
        const Rectangle card = missionCard(i);
        const bool locked = !recordScreen && i == 1 && !records.lunchUnlocked();
        const bool hover = !locked && !recordScreen && CheckCollisionPointRec(GetMousePosition(),card);
        const Color fill = locked ? Color{224,221,235,255} :
                           hover && arcadeHeld(card) ? Color{195,181,225,255} :
                           i == 0 ? Color{248,231,255,255} : Color{220,246,228,255};
        arcadePanel(card,fill);
        if ((!recordScreen && selected == i) || hover)
            DrawRectangleRoundedLinesEx(card,.26f,12,hover ? 4.f : 3.f,accent);
        renderer.drawDestination(mode,{card.x+19,card.y+67,373,169},locked);
        cardText(route.title,card,26,24);
        if (recordScreen) {
            const int score = records.missionScores[i];
            cardText("HIGH SCORE",card,250,17,accent);
            cardText(score ? TextFormat("%06d   /   %c",score,records.missionGrades[i]) : "--",card,273,29);
            cardText(records.missionSeconds[i] > 0 ? TextFormat("Best time   %.2f s",records.missionSeconds[i])
                                                   : "Best time   --",card,317,17);
        } else {
            routeDetails(route,card,252);
            const Rectangle badge{card.x+286,card.y+272,103,35};
            DrawRectangleRounded(badge,.3f,8,locked ? Fade(accent,.17f) : i == 0 ? arcadeMint : arcadeGold);
            cardText(i == 0 ? "NORMAL" : "HARD",badge,9,16);
            if (locked) {
                arcadeIcon(UiIcon::Lock,{card.x+28,card.y+329},accent);
                DrawText("Finish Algebra to unlock",int(card.x+43),int(card.y+321),16,accent);
            }
        }
    }
    arcadeButton(missionChoice(2),recordScreen ? "MENU" : "BACK",recordScreen || selected==2,
                 recordScreen ? UiIcon::Home : UiIcon::Back);
}

void drawBrief(RideMode mode, int selected) {
    const char* items[]{"Start ride","BACK"};
    const Route& route = campusRoute(mode);
    menu(route.title,items,2,selected,"");
    centered(route.story,351,17,accent);
    const Rectangle details{GetScreenWidth()*.5f-171,400,342,91};
    routeDetails(route,details,0,true);
    centered(mode == RideMode::Class ? "Zijing Student Dormitory to the Teaching Buildings"
                                   : "Teaching Buildings to Zijing Canteen via the sports field",510,16);
}

constexpr int tutorialCount = 6;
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
    constexpr const char* titles[]{"STEER AND BRAKE","MAKE IT TO CLASS","READ THE RIDERS",
                                  "CROSSING TRAFFIC","PASS CLEANLY","WATCH THE JUNCTION"};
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
        constexpr const char* labels[]{"Delivery rider","Speed cyclist","Distracted","Leisure","Controller"};
        for (int i=0;i<5;++i) {
            const int cx=int(x)+(i-2)*112;
            DrawText(labels[i],cx-MeasureText(labels[i],15)/2,280,15,accent);
        }
        centered("Delivery e-bikes merge diagonally. Fast cyclists commit to passes.",315,16);
        centered("Distracted riders drift. Leisure riders keep a steady pace.",345,16);
        centered("Controllers raise a red paddle while crossing traffic moves.",375,16);
        centered("Watch for social riders traveling together.",405,16);
    } else if (page == 3) {
        renderer.drawTrafficGuide(x-280,182,time,true);
        DrawText("Campus shuttle",int(x-196),291,18,accent);
        DrawText("Car",int(x+129),291,18,accent);
        centered("Shuttles take longer to clear the crossing.",343,18);
        centered("Cars can enter from either side. Look both ways.",377,18);
        centered("Give turning e-bikes and crossing walkers room.",411,18);
    } else if (page == 4) {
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
        centered("Brake before the stop line. A safe gap comes around again.",313,17);
        centered("Check both directions before you enter on green.",343,17);
        for (int i=0;i<12;++i) DrawRectangle(int(x)-126+i*21,378,20,9,i%2 ? arcadeGold : ink);
        centered("Slow to 18 km/h for the gentlest ride over a speed bump.",403,17);
        centered("At speed, the bike jumps, wobbles and slows. You keep your hearts.",431,16);
    }
    centered(TextFormat("%d / %d",page+1,tutorialCount),462,18);
    if (page>0) arcadeButton(tutorialButton(0),"BACK",false,UiIcon::Back);
    arcadeButton(tutorialButton(1),"MENU",false,UiIcon::Home);
    arcadeButton(tutorialButton(2),page+1<tutorialCount ? "NEXT" : "DONE",false,
                 page+1<tutorialCount ? UiIcon::Next : UiIcon::None);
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
    bool recorded = false, saveFailed = false;
    RecordUpdate recordUpdate;
    float resultTime = 0;
    int selected = 0;
    int tutorialPage = 0;
    bool pendingUnlock = false;
    float unlockTime = 0;
    float failureTime = 0;
    float time = 0, backdrop = 0, goBanner = 0, arrival = -1;
    float perspective = 0.4f;

    const auto navigate = [&](Screen next) {
        screen = next;
        selected = 0;
        arcadePointerArmed = false;
    };
    const auto start = [&](RideMode ride) {
        mode = ride;
        simulation.startRide(mode);
        navigate(Screen::Ride);
        time = goBanner = 0;
        arrival = -1;
        recorded = saveFailed = false;
        recordUpdate = {};
        resultTime = 0;
        collision = {};
        clock = {};
        pendingUnlock = false;
        unlockTime = failureTime = 0;
        observed = {};
        wasVisible = {};
        nextTrace = 0;
    };

    while (!exit && !WindowShouldClose()) {
        arcadeReadPointer();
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
                (simulation.result() == RouteResult::Arrived || failureTime >= failureReactionSeconds) &&
                !(collision.event.final && !collision.finished()) &&
                (simulation.result() != RouteResult::Arrived || arrival >= 2.9f);
            if (results) resultTime += dt;
            if (unlocking) {
                unlockTime += dt;
                if (unlockTime >= 4 || back || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) ||
                    arcadeClicked(arrivalSkip())) pendingUnlock = false;
            } else if (!riding && simulation.result() != RouteResult::Arrived && failureTime < failureReactionSeconds &&
                       (back || IsKeyPressed(KEY_ENTER) || arcadeClicked(arrivalSkip()))) {
                failureTime = failureReactionSeconds;
                collision.elapsed = 2;
            }
            else if (riding && (back || (!clock.paused && arcadeClicked(pauseButton())))) { clock.paused = !clock.paused; selected = 0; }
            else if (IsKeyPressed(KEY_M) || (!riding && back)) navigate(Screen::Title);
            else if (!clock.paused && IsKeyPressed(KEY_R)) start(mode);
            else if (results && choose(2,selected,resultButton)) {
                if (selected == 0) start(mode);
                else navigate(Screen::Title);
            }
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
                        if (rider.id && rider.active && (!before.active || rider.id != before.id)) log("spawn", rider, visible, "route placement");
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
                    const MissionResult score = simulation.missionResult();
                    recordUpdate = records.update(mode, simulation.result() == RouteResult::Arrived,
                                                  simulation.elapsed(), simulation.player.z, score.total(),
                                                  score.grade(3-simulation.collisions(),mode));
                    saveFailed = recordUpdate && !records.save(recordPath);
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
            else if (choose(3, selected, missionChoice, records.lunchUnlocked() ? -1 : 1)) {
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
        } else if (screen == Screen::Records &&
                   (back || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || arcadeClicked(missionChoice(2)))) {
            navigate(Screen::Title);
        }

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
                                  simulation.result() != RouteResult::Arrived && failureTime < failureReactionSeconds;
            renderer.drawHud(simulation,collision,recordUpdate,saveFailed,arrival,resultTime,!unlocking && !reacting,selected);
            if (unlocking || reacting) {
                const float x = GetScreenWidth()*.5f;
                arcadePanel({x-306,245,612,162},unlocking ? arcadeMint : paper);
                if (unlocking) {
                    centered(unlockTime < 1.2f ? "CLASS DISMISSED!" : "LUNCH FRENZY UNLOCKED!",270,30);
                    centered(unlockTime < 1.2f ? "Mochi: I survived eigenvalues." :
                             "Friends: We saved you a seat at Zijing Canteen!",321,19);
                    centered(unlockTime < 1.2f ? "Friends: Lunch?" : "Mochi: I just parked!",358,19);
                } else {
                    centered(simulation.result()==RouteResult::Timeout ? "TIME'S UP!" : "THREE COLLISIONS!",274,29);
                    centered(simulation.result()==RouteResult::Timeout ? "Mochi: Can I get an extension?" :
                             "Mochi: The pavement and I are very close now.",337,19);
                }
            }
            if (unlocking || reacting || (arrival >= 0 && arrival < 2.9f)) arcadeButton(arrivalSkip(),"Skip  [Enter]");
            if (!clock.paused && simulation.result() == RouteResult::Riding)
                arcadeButton(pauseButton(),"",false,UiIcon::Pause);
            if (clock.paused) {
                const char* items[]{"Resume", "Retry", "MENU"};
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
            renderer.draw3D(background,0,backdrop,perspective,{},-1,nullptr,screen!=Screen::Title);
            if (screen == Screen::Title) {
                const char* items[]{"Start Game", "How to Play", "Records", "Exit"};
                menu("TSINGHUA BIKE RUSH", items, 4, selected, "You're probably late.");
            } else if (screen == Screen::Missions || screen == Screen::Records)
                drawCards(renderer,records,selected,screen==Screen::Records);
            else if (screen == Screen::Brief) drawBrief(mode, selected);
            else if (screen == Screen::Controls) drawTutorial(tutorialPage,renderer,backdrop);
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) arcadePointerArmed = false;
        EndDrawing();
    }

    renderer.releaseCampus();
    CloseWindow();
    return 0;
}
