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
enum class Screen { Title, Missions, Brief, Ride, Controls, Records, ResetRecords };
constexpr Color ink = arcadeInk;
constexpr Color paper = arcadePaper;
constexpr Color accent = arcadeViolet;
constexpr float failureReactionSeconds = 1.35f;
constexpr char recordPath[] = "bike-rush-algebra-v07.txt";

void centered(const char* text, int y, int size, Color color = ink) {
    DrawText(text, (GetScreenWidth() - MeasureText(text, size)) / 2, y, size, color);
}

Rectangle titleChoice(int index) {
    return {GetScreenWidth() - 394.f, 276.f + index*68, 324, 53};
}

Rectangle pauseChoice(int index) {
    return {GetScreenWidth()*.5f - 143, 247.f + index*61, 286, 48};
}

Rectangle carouselChoice(int index) {
    const float c = GetScreenWidth()*.5f;
    constexpr float y = 310;
    switch (index) {
    case 0: return {c-330,y,52,52};
    case 1: return {c+278,y,52,52};
    case 2: return {c-165,613,330,52};
    default: return {50,614,143,48};
    }
}

Rectangle carouselDot(int index) {
    return {GetScreenWidth()*.5f-30+index*34,565,26,26};
}

Rectangle briefChoice(int index) {
    return index == 0 ? Rectangle{GetScreenWidth()*.5f+92,566,286,52}
                      : Rectangle{GetScreenWidth()*.5f-378,566,143,48};
}

bool choose(int count, int& selected, Rectangle (*bounds)(int), int disabled = -1) {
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

void drawTitle(int selected) {
    const float c = GetScreenWidth()*.29f;
    dimensionalWord("TSINGHUA",{c,112},80,paper);
    dimensionalWord("BIKE RUSH",{c,199},90,arcadeGold);
    arcadeRibbon({c-170,254,340,48},"You're probably late.",Color{248,231,255,255},24);
    constexpr const char* items[]{"START GAME","HOW TO PLAY","RECORDS","EXIT"};
    constexpr UiIcon icons[]{UiIcon::Play,UiIcon::Book,UiIcon::Trophy,UiIcon::Exit};
    for (int i=0;i<4;++i) arcadeButton(titleChoice(i),items[i],i==selected,icons[i],true,i==0);
}

void cardText(const char* label, Rectangle box, int offset, int size, Color color = ink) {
    DrawText(label,int(box.x+(box.width-MeasureText(label,size))/2),int(box.y+offset),size,color);
}

Color missionAccent(int index) {
    return index == 0 ? Color{248,231,255,255} : Color{220,246,228,255};
}

Rectangle recordAction(int index) {
    return index == 0 ? Rectangle{50,610,154,48} : Rectangle{GetScreenWidth()*.5f-118,610,236,48};
}

void drawRecords(const Renderer& renderer, const Records& records, int selected, bool resetFailed) {
    const float center = GetScreenWidth()*.5f;
    arcadeRibbon({center-217,72,434,56},"RECORDS",missionAccent(0),31);
    for (int i = 0; i < 2; ++i) {
        const RideMode mode = i == 0 ? RideMode::Class : RideMode::Lunch;
        const float y = 151.f+i*206.f;
        const float left = center-415;
        arcadePanel({left,y,830,174},missionAccent(i));
        renderer.drawDestination(mode,{left+7,y-2,282,176});
        const float details = left+310;
        DrawText(campusRoute(mode).title,int(details),int(y+28),24,ink);
        DrawText("HIGH SCORE",int(details),int(y+68),17,accent);
        DrawText(records.missionScores[i] ? TextFormat("%06d",records.missionScores[i]) : "--",
                 int(details),int(y+91),35,ink);
        DrawText(records.missionSeconds[i] > 0 ? TextFormat("BEST TIME   %.2f s",records.missionSeconds[i])
                                               : "BEST TIME   --",int(details),int(y+137),16,accent);
        const char rank[]{records.missionGrades[i],'\0'};
        dimensionalWord(rank,{left+730,y+86},83,records.missionGrades[i]=='S' ? arcadeGold : paper);
        if (i==1 && !records.lunchUnlocked()) DrawText("LOCKED",int(left+696),int(y+137),16,accent);
    }
    arcadeButton(recordAction(0),"MENU",selected==0,UiIcon::Home);
    arcadeButton(recordAction(1),"RESET RECORDS",selected==1);
    if (resetFailed) centered("Could not save. Your records are still available.",638,18);
}

Rectangle resetChoice(int index) {
    return {GetScreenWidth()*.5f - 205 + index*214,399,196,40};
}

void drawResetConfirmation(int selected) {
    const float x = GetScreenWidth()*.5f;
    arcadePanel({x-316,201,632,281},paper);
    centered("RESET RECORDS?",229,32);
    centered("Clear both missions' high scores and best times?",305,20);
    centered("Lunch Frenzy will be locked again.",341,21,accent);
    arcadeButton(resetChoice(0),"CANCEL",selected==0,UiIcon::Back);
    arcadeButton(resetChoice(1),"RESET RECORDS",selected==1,UiIcon::Retry,true,true);
}

void drawCarousel(const Renderer& renderer, const Records& records, int mission, int focus, float time) {
    const float c = GetScreenWidth()*.5f;
    const RideMode mode = mission == 0 ? RideMode::Class : RideMode::Lunch;
    const RideMode other = mission == 0 ? RideMode::Lunch : RideMode::Class;
    const Route& route = campusRoute(mode);
    const bool locked = mission == 1 && !records.lunchUnlocked();
    const bool otherLocked = mission == 0 && !records.lunchUnlocked();
    arcadeRibbon({c-264,36,528,53},"SELECT YOUR DIFFICULTY",paper,28);
    arcadeRibbon({c+342,220,245,38},campusRoute(other).title,missionAccent(1-mission),17);
    renderer.drawDestination(other,{c+327,255,275,192},otherLocked);
    if (otherLocked) arcadeIcon(UiIcon::Lock,{c+558,410},ink);
    renderer.drawDestination(mode,{c-319,141,638,412});
    DrawEllipse(180,541,61,11,Fade(ink,.14f));
    renderer.drawMochi({30,304,281,267},MochiPose::Cycling,time);
    arcadeRibbon({c-260,106,520,60},route.title,missionAccent(mission),29);
    arcadeButton(carouselChoice(0),"",focus==0,UiIcon::Back);
    arcadeButton(carouselChoice(1),"",focus==1,UiIcon::Next);
    if (locked) {
        arcadePanel({c-218,429,436,42},paper);
        arcadeIcon(UiIcon::Lock,{c-193,450},ink);
        DrawText("Complete Linear Algebra to unlock",int(c-174),441,20,ink);
    }
    arcadePanel({c-274,499,548,49},paper);
    arcadeIcon(UiIcon::Pin,{c-251,523},accent);
    DrawText(zoneName(route.destination),int(c-235),514,18,ink);
    arcadeIcon(UiIcon::Clock,{c+24,523},accent);
    DrawText(TextFormat("%d seconds",route.seconds),int(c+40),514,18,ink);
    const Rectangle badge{c+157,507,101,32};
    DrawRectangleRounded(badge,.34f,8,mission==0 ? arcadeMint : arcadeGold);
    cardText(mission==0 ? "NORMAL" : "HARD",badge,7,18);
    for (int i=0;i<2;++i) {
        const Rectangle dot = carouselDot(i);
        const Vector2 position{dot.x+dot.width/2,dot.y+dot.height/2};
        DrawCircleV(position,11,paper);
        DrawCircleV(position,i==mission ? 7.f : 4.f,accent);
    }
    arcadeButton(carouselChoice(2),"SELECT MISSION",focus==2,UiIcon::Play,!locked,true);
    arcadeButton(carouselChoice(3),"BACK",focus==3,UiIcon::Back);
}

void drawBrief(const Renderer& renderer, RideMode mode, int selected) {
    const float c = GetScreenWidth()*.5f;
    const bool lunch = mode == RideMode::Lunch;
    const Route& route = campusRoute(mode);
    arcadePanel({c-414,159,828,380},paper);
    arcadeRibbon({c-264,103,528,63},route.title,missionAccent(lunch ? 1 : 0),30);
    renderer.drawDestination(mode,{c-412,181,464,329});
    const int x = int(c+64);
    DrawText(lunch ? "Your friends are waiting\nat Zijing Canteen!" :
                    "You overslept. Your professor\nis going to start teaching soon!",x,214,21,ink);
    arcadeIcon(UiIcon::Pin,{float(x+8),294},accent);
    DrawText(zoneName(route.destination),x+28,284,20,ink);
    arcadeIcon(UiIcon::Clock,{float(x+8),334},accent);
    DrawText(TextFormat("%d seconds",route.seconds),x+28,324,20,ink);
    pixelHeart(x+1,373,2,{201,75,103,255});
    DrawText(lunch ? "Three hits, time out, or a car\nor shuttle crash end the ride." :
                    "Three hits or time out\nend the ride.",x+28,367,19,ink);
    if (lunch) DrawText("RELENTLESS CHALLENGE",x,454,17,accent);
    arcadeButton(briefChoice(0),"START RIDE",selected==0,UiIcon::Play,true,true);
    arcadeButton(briefChoice(1),"BACK",selected==1,UiIcon::Back);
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

void drawTutorial(int page,const Renderer& renderer,float time,int focus) {
    constexpr const char* titles[]{"STEER AND BRAKE","MAKE IT TO CLASS","READ THE RIDERS",
                                  "CROSSING TRAFFIC","PASS CLEANLY","WATCH THE JUNCTION"};
    const float x = GetScreenWidth() * .5f;
    arcadePanel({x-433,129,866,434}, paper);
    arcadeRibbon({x-252,80,504,55},"HOW TO PLAY",missionAccent(0),30);
    centered(titles[page],148,29);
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
        const auto label = [](const char* name,const char* detail,float cx,int y) {
            DrawText(name,int(cx-MeasureText(name,18)/2),y,18,ink);
            DrawText(detail,int(cx-MeasureText(detail,15)/2),y+23,15,accent);
        };
        renderer.drawTrafficGuide({x-370,173,740,124},time+.25f,0);
        renderer.drawTrafficGuide({x-370,316,740,116},time,1);
        label("Delivery  /  HONK!","Dashes past slower riders",x-242,280);
        label("Speed  /  RING!","Approaches fast",x,280);
        label("Late  /  RING!","Hurries through traffic",x+242,280);
        label("Distracted  /  RING!","Drifts side to side",x-242,415);
        label("Leisure  /  RING!","Keeps a steady pace",x,415);
        label("Social  /  RING!","Rides alongside friends",x+242,415);
    } else if (page == 3) {
        renderer.drawTrafficGuide({x-385,181,770,161},time,2);
        DrawText("Shuttle",int(x-315),324,19,ink);
        DrawText("Car",int(x-70),324,19,ink);
        DrawText("Controller",int(x+78),324,19,ink);
        DrawText("Walkers & groups",int(x+236),324,19,ink);
        centered("Cars and shuttles HONK. A vehicle hit ends Lunch Frenzy.",364,18);
        centered("Controllers raise a red paddle. Look both ways before crossing.",398,18);
        centered("Walkers cross in singles and groups.",432,18);
    } else if (page == 4) {
        renderer.drawTrafficGuide({x-384,182,768,134},time+.56f,3);
        centered("Safe overtakes and clean crossings build a combo.",333,19);
        centered("Close passes earn more points.",369,19);
        centered("A collision breaks your combo.",404,19);
    } else {
        renderer.drawBumpGuide(x-280,187,time);
        DrawText("18 km/h",int(x-184),289,18,accent);
        DrawText("36 km/h",int(x+111),289,18,accent);
        centered("Speed bumps lift and slow the bike. Your hearts stay intact.",331,17);
        centered("Brake for a gentler landing or before crossing traffic.",369,17);
        centered("Look both ways and read the natural gaps.",404,17);
    }
    centered(TextFormat("%d / %d",page+1,tutorialCount),462,18);
    if (page>0) arcadeButton(tutorialButton(0),"BACK",focus==0,UiIcon::Back);
    arcadeButton(tutorialButton(1),"MENU",focus==1,UiIcon::Home);
    arcadeButton(tutorialButton(2),page+1<tutorialCount ? "NEXT" : "DONE",focus==2,
                 page+1<tutorialCount ? UiIcon::Next : UiIcon::None,true,true);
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
    int mission = 0, carouselFocus = 2;
    bool pendingUnlock = false;
    float unlockTime = 0;
    float failureTime = 0;
    float time = 0, backdrop = 0, goBanner = 0, arrival = -1;
    float perspective = 0.4f;
    bool resetFailed = false;

    const auto navigate = [&](Screen next) {
        screen = next;
        selected = next==Screen::Controls ? 2 : 0;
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
            const bool results = !riding && !simulation.rescuing() && !unlocking && !clock.paused &&
                (simulation.result() == RouteResult::Arrived || failureTime >= failureReactionSeconds) &&
                !(collision.event.final && !collision.finished()) &&
                (simulation.result() != RouteResult::Arrived || arrival >= 2.9f);
            if (results) resultTime += dt;
            if (unlocking) {
                unlockTime += dt;
                if (unlockTime >= 4 || back || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) ||
                    arcadeClicked(arrivalSkip())) pendingUnlock = false;
            } else if (simulation.rescuing()) {
                // The crash presentation owns the scene until the ambulance leaves.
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
            else if (clock.paused && choose(3, selected, pauseChoice)) {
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
            else if (choose(4, selected, titleChoice)) {
                if (selected == 0) { mission = 0; carouselFocus = 2; navigate(Screen::Missions); }
                else if (selected == 1) { tutorialPage = 0; navigate(Screen::Controls); }
                else if (selected == 2) navigate(Screen::Records);
                else exit = true;
            }
        } else if (screen == Screen::Missions) {
            const bool enabled = mission == 0 || records.lunchUnlocked();
            const bool activate = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
            const int step = (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) -
                             (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A));
            if (step || arcadeClicked(carouselChoice(0)) || arcadeClicked(carouselChoice(1))) {
                mission = 1-mission;
                carouselFocus = 2;
                arcadePointerArmed = false;
            } else if (arcadeClicked(carouselDot(0)) || arcadeClicked(carouselDot(1))) {
                mission = arcadeClicked(carouselDot(0)) ? 0 : 1;
                carouselFocus = 2;
            } else if (back || arcadeClicked(carouselChoice(3)) || (activate && carouselFocus==3)) {
                navigate(Screen::Title);
            } else if (enabled && (arcadeClicked(carouselChoice(2)) || (activate && carouselFocus==2))) {
                mode = mission == 0 ? RideMode::Class : RideMode::Lunch;
                navigate(Screen::Brief);
            } else if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN) ||
                       IsKeyPressed(KEY_W) || IsKeyPressed(KEY_S) || IsKeyPressed(KEY_TAB)) {
                carouselFocus = carouselFocus==2 ? 3 : 2;
            }
        } else if (screen == Screen::Brief) {
            if (back) navigate(Screen::Missions);
            else if (choose(2, selected, briefChoice)) {
                if (selected == 0) start(mode);
                else navigate(Screen::Missions);
            }
        } else if (screen == Screen::Controls) {
            const bool activate = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
            if (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_UP)) {
                const int direction = IsKeyPressed(KEY_UP) ? 2 : 1;
                do { selected = (selected+direction)%3; } while (tutorialPage==0 && selected==0);
            }
            if (back || arcadeClicked(tutorialButton(1)) || (activate && selected==1)) navigate(Screen::Title);
            else if (tutorialPage > 0 && (IsKeyPressed(KEY_LEFT) || arcadeClicked(tutorialButton(0)) ||
                                         (activate && selected==0))) {
                --tutorialPage;
                if (tutorialPage==0 && selected==0) selected=2;
            } else if (IsKeyPressed(KEY_RIGHT) || (activate && selected==2) || arcadeClicked(tutorialButton(2))) {
                if (tutorialPage + 1 == tutorialCount) navigate(Screen::Title);
                else ++tutorialPage;
            }
        } else if (screen == Screen::Records) {
            if (back) navigate(Screen::Title);
            else if (choose(2,selected,recordAction)) {
                if (selected == 0) navigate(Screen::Title);
                else navigate(Screen::ResetRecords);
            }
        } else if (screen == Screen::ResetRecords) {
            if (back) navigate(Screen::Records);
            else if (choose(2,selected,resetChoice)) {
                if (selected == 1) {
                    Records cleared = records;
                    for (int i = 0; i < 2; ++i) {
                        cleared.missionSeconds[i] = 0;
                        cleared.missionScores[i] = 0;
                        cleared.missionGrades[i] = '-';
                    }
                    resetFailed = !cleared.save(recordPath);
                    if (!resetFailed) records = cleared;
                }
                navigate(Screen::Records);
            }
        }

        if (screen != Screen::Ride) {
            backdrop += dt;
            background.update(dt*.3f, {0, false, false});
            if (background.result() != RouteResult::Riding || background.player.z > 29) background.startRoute();
        }
        BeginDrawing();
        if (screen == Screen::Ride) {
            if (drawIn3D || arrival >= 0 || simulation.impact().kind == ImpactKind::MotorVehicle) renderer.draw3D(simulation, simulation.cameraX(), time, perspective, collision, arrival);
            else renderer.draw2D(simulation,simulation.cameraX(),time,collision);
            const bool unlocking = pendingUnlock && arrival >= 2.9f;
            const bool reacting = !simulation.rescuing() && simulation.impact().kind != ImpactKind::MotorVehicle &&
                                  simulation.result() != RouteResult::Riding &&
                                  simulation.result() != RouteResult::Arrived && failureTime < failureReactionSeconds;
            renderer.drawHud(simulation,collision,recordUpdate,saveFailed,arrival,resultTime,!unlocking && !reacting && !simulation.rescuing(),selected);
            if (!clock.paused) renderer.drawTrafficCalls(simulation,perspective,!drawIn3D);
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
                const float x = GetScreenWidth()*.5f;
                DrawRectangle(0,0,GetScreenWidth(),GetScreenHeight(),Fade(ink,.27f));
                arcadeRibbon({x-160,166,320,56},"PAUSED",missionAccent(0),32);
                arcadeButton(pauseChoice(0),"RESUME",selected==0,UiIcon::Play,true,true);
                arcadeButton(pauseChoice(1),"RETRY",selected==1,UiIcon::Retry);
                arcadeButton(pauseChoice(2),"MAIN MENU",selected==2,UiIcon::Home);
                arcadePanel({x-143,449,286,43},paper);
                DrawText("Esc  Resume     M  Main Menu",int(x-121),461,17,ink);
            } else if (clock.countdown > 0 || goBanner > 0) {
                arcadePanel({GetScreenWidth() / 2.0f - 80, 267, 160, 112}, arcadeGold);
                centered(clock.countdown > 0 ? TextFormat("%d", static_cast<int>(std::ceil(clock.countdown))) : "GO",
                         288, 60, accent);
            }
        } else {
            renderer.drawMenuCampus(background,backdrop,screen==Screen::Title);
            if (screen == Screen::Title) drawTitle(selected);
            else if (screen == Screen::Missions) drawCarousel(renderer,records,mission,carouselFocus,backdrop);
            else if (screen == Screen::Records || screen == Screen::ResetRecords) {
                drawRecords(renderer,records,selected,resetFailed);
                if (screen == Screen::ResetRecords) {
                    DrawRectangle(0,0,GetScreenWidth(),GetScreenHeight(),Fade(ink,.53f));
                    drawResetConfirmation(selected);
                }
            }
            else if (screen == Screen::Brief) drawBrief(renderer, mode, selected);
            else if (screen == Screen::Controls) drawTutorial(tutorialPage,renderer,backdrop,selected);
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) arcadePointerArmed = false;
        EndDrawing();
    }

    renderer.releaseCampus();
    CloseWindow();
    return 0;
}
