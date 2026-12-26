// Owns the native window, screen transitions, ride presentation and record writes.
#include "ArcadeUi.h"
#include "Handbook.h"
#include "Presentation.h"
#include "Records.h"
#include "RideClock.h"

#include <array>
#include <fstream>
#include <string>

namespace {
// Ride includes countdown, pause, arrival, results and reveal. RidePresentation tracks those stages.
enum class Screen { Title, Missions, Brief, Ride, Controls, Records, ResetRecords };
constexpr float arrivalSeconds = 2.90f;
constexpr float failureReactionSeconds = 1.35f;
constexpr char recordPath[] = "bike-rush-algebra-v07.txt";

// Bounds are shared with drawing. Keyboard focus and pointer release use the same choices.
template <typename Bounds>
bool choose(int count, int& selected, Bounds bounds) {
    const int direction = (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S) || IsKeyPressed(KEY_RIGHT) ||
                           IsKeyPressed(KEY_TAB)) -
                          (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_LEFT));
    if (direction) {
        selected = (selected+count+direction)%count;
        arcadeCancelPress();
    }
    for (int i=0;i<count;++i) {
        if (!direction && arcadePointerMoved && i!=selected && CheckCollisionPointRec(arcadePointer(),bounds(i))) {
            if (arcadePressedKey != KEY_NULL) arcadeCancelPress();
            selected=i;
        }
        if (arcadeClicked(bounds(i))) {
            selected=i;
            return true;
        }
    }
    return arcadeKeyCommitted;
}

// Optional diagnostics match visible actors by ID even when a traffic slot is recycled.
struct TrafficTrace {
    std::array<Rider,128> observed{};
    std::array<bool,128> wasVisible{};
    float next = 0;

    void update(std::ofstream& log,const Simulation& simulation,const Renderer& renderer,float perspective) {
        if (!log.is_open() || !log || simulation.elapsed()<next) return;
        next=simulation.elapsed()+.05f;
        log << simulation.elapsed() << ",player,0," << simulation.player.x << ',' << simulation.player.z
            << ",0,1," << simulation.definition().title << '\n';
        for (int i=0;i<simulation.trafficCount();++i) {
            const Rider& rider=simulation.traffic[i];
            const Rider& before=observed[i];
            const bool visible=renderer.trafficVisible(simulation,rider,perspective);
            const auto entry=[&](const char* event,const Rider& current,bool onScreen,const char* reason) {
                log << simulation.elapsed() << ',' << event << ',' << current.id << ',' << current.x << ','
                    << current.z << ',' << current.spawnZ << ',' << onScreen << ',' << reason << '\n';
            };
            if (before.id && before.active && (rider.id!=before.id || !rider.active))
                entry("removed",before,wasVisible[i],rider.id!=before.id ? "slot replaced" : rider.removal);
            if (rider.id && rider.active && (!before.active || rider.id!=before.id))
                entry("spawn",rider,visible,"route placement");
            if (rider.id && rider.active && visible!=wasVisible[i])
                entry(visible ? "entered_view" : "left_view",rider,visible,"screen bounds");
            observed[i]=rider;
            wasVisible[i]=visible;
        }
    }
};

struct RidePresentation {
    CollisionAnimation collision;
    RideClock clock;
    RecordUpdate recordUpdate;
    bool recorded = false, saveFailed = false;
    bool pendingUnlock = false, unlockStarted = false, postcardSeen = false;
    float time = 0, go = 0, arrival = -1, failure = 0;
    float postcard = 0, unlock = 0, results = 0;

    bool lookingAtPostcard() const { return arrival >= arrivalSeconds && !postcardSeen; }
    bool unlocking() const { return pendingUnlock && unlockStarted; }
    bool showsResults(const Simulation& s) const {
        if (s.result()==RouteResult::Arrived) return postcardSeen && !unlocking();
        return s.result()!=RouteResult::Riding && !s.rescuing() && failure>=failureReactionSeconds &&
               (!collision.event.final || collision.finished());
    }

    void advance(Simulation& simulation,Records& records,Input input,float dt) {
        if (clock.paused) return;
        const float before=clock.countdown;
        // Only the portion after the countdown reaches zero can advance the ride.
        const float active=clock.advance(dt);
        if (before>0 && clock.countdown==0) go=.60f;
        else go=std::max(0.f,go-dt);
        time+=simulation.update(active,input);
        collision.update(simulation.impact(),dt);
        switch (simulation.result()) {
        case RouteResult::Arrived:
            if (arrival<arrivalSeconds) {
                arrival=std::min(arrivalSeconds,std::max(0.f,arrival)+dt);
                time+=dt;
            } else if (lookingAtPostcard()) postcard+=dt;
            break;
        case RouteResult::Collision:
        case RouteResult::Timeout:
            failure+=dt;
            break;
        default: break;
        }
        if (unlocking()) unlock+=dt;
        if (showsResults(simulation)) results+=dt;
        // Resolve a result once, even though arrival and results can draw for many frames.
        // Report a save failure in the UI and keep the updated results for this session.
        if (recorded || simulation.result()==RouteResult::Riding) return;
        const bool previouslyUnlocked=records.lunchUnlocked();
        const MissionResult total=simulation.missionResult();
        recordUpdate=records.update(simulation.mode(),simulation.result()==RouteResult::Arrived,
                                    simulation.elapsed(),simulation.player.z,total.total(),
                                    total.grade(3-simulation.collisions(),simulation.mode()));
        saveFailed=recordUpdate && !records.save(recordPath);
        pendingUnlock=!previouslyUnlocked && records.lunchUnlocked();
        recorded=true;
    }
};

Input currentRideInput() {
    const bool right=IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT);
    const bool left=IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT);
    return {right-left,IsKeyDown(KEY_W)||IsKeyDown(KEY_UP),IsKeyDown(KEY_S)||IsKeyDown(KEY_DOWN),
            IsKeyDown(KEY_SPACE),IsKeyDown(KEY_E)};
}

Screen updateMissionSelection(const Records& records,int& mission,int& focus,float& age,bool back) {
    using namespace Presentation;
    const bool enabled=mission==0 || records.lunchUnlocked();
    if (arcadePointerMoved) {
        for (int i=0;i<5;++i) {
            if (i==2 && !enabled) continue;
            if (i==focus || !CheckCollisionPointRec(arcadePointer(),carouselChoice(i))) continue;
            if (arcadePressedKey!=KEY_NULL) arcadeCancelPress();
            focus=i;
        }
    }
    const bool browse=IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) ||
                      IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A);
    const bool neighbor=arcadeClicked(carouselChoice(4)) ||
                        (arcadeKeyCommitted && (focus<2 || focus==4));
    if (browse || arcadeClicked(carouselChoice(0)) || arcadeClicked(carouselChoice(1)) || neighbor) {
        mission=1-mission;
        focus=2;
        age=0;
        arcadeCancelPress();
    } else if (arcadeClicked(carouselDot(0)) || arcadeClicked(carouselDot(1))) {
        mission=arcadeClicked(carouselDot(0)) ? 0 : 1;
        focus=2;
        age=0;
        arcadeCancelPress();
    } else if (back || arcadeClicked(carouselChoice(3)) || (arcadeKeyCommitted && focus==3)) {
        return Screen::Title;
    } else if (enabled && (arcadeClicked(carouselChoice(2)) || (arcadeKeyCommitted && focus==2))) {
        return Screen::Brief;
    } else {
        const bool up=IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
        const bool down=IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S) || IsKeyPressed(KEY_TAB);
        if (up || down) {
            const int direction=up ? -1 : 1;
            do focus=(focus+5+direction)%5;
            while (!enabled && focus==2);
            arcadeCancelPress();
        }
    }
    return Screen::Missions;
}

void drawRideScreen(const Renderer& renderer,const Simulation& simulation,const RidePresentation& ride,
                    float perspective,bool drawIn3D,int selected) {
    using namespace Presentation;
    if (ride.unlocking()) {
        drawUnlock(renderer,ride.unlock);
        return;
    }
    const bool scene3D=drawIn3D || ride.arrival>=0 || simulation.impact().kind==ImpactKind::MotorVehicle;
    if (scene3D) renderer.draw3D(simulation,simulation.cameraX(),ride.time,perspective,ride.collision,ride.arrival);
    else renderer.draw2D(simulation,simulation.cameraX(),ride.time,ride.collision);
    if (ride.lookingAtPostcard()) {
        drawPostcard(renderer,simulation.mode(),ride.postcard);
        return;
    }
    renderer.drawHud(simulation,ride.collision,ride.recordUpdate,ride.saveFailed,ride.arrival,
                     ride.results,ride.showsResults(simulation),selected,ride.pendingUnlock);
    renderer.drawTrafficCalls(simulation,perspective,!scene3D);
    if (ride.clock.paused) {
        drawPause(selected);
    } else if (simulation.result()==RouteResult::Riding) {
        arcadeButton(pauseButton(),"",false,UiIcon::Pause);
        if (ride.clock.countdown>0 || ride.go>0) drawCountdown(ride.clock.countdown,ride.go);
    }
}

}

int main(int argc,char** argv) {
    using namespace Presentation;
    std::ofstream trafficLog;
    if (argc==3 && std::string(argv[1])=="--traffic-log") {
        trafficLog.open(argv[2]);
        trafficLog << "elapsed,event,id,x,z,spawn_z,visible,reason\n";
    }
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(arcadeWidth,arcadeHeight,"Tsinghua Bike Rush");
    SetWindowMinSize(640,360);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    Simulation simulation;
    Renderer renderer;
    renderer.prepareCampus();
    Records records=Records::load(recordPath);
    Handbook handbook;
    RidePresentation ride;
    TrafficTrace trace;
    Screen screen=Screen::Title;
    RideMode mode=RideMode::Class;
    int selected=0,mission=0,carouselFocus=2;
    float screenAge=0,menuTime=0;
    float perspective=.4f;
    bool drawIn3D=true,exit=false,resetFailed=false;

    // Reset focus and cancel any press begun on a previous screen.
    const auto navigate=[&](Screen next) {
        screen=next;
        screenAge=0;
        selected=0;
        arcadeCancelPress();
    };
    const auto start=[&] {
        simulation.startRide(mode);
        ride={};
        trace={};
        navigate(Screen::Ride);
    };

    while (!exit && !WindowShouldClose()) {
        arcadeReadPointer();
        const float dt=std::clamp(GetFrameTime(),0.f,.25f);
        const bool back=IsKeyPressed(KEY_ESCAPE);
        const bool activate=arcadeKeyCommitted;
        screenAge+=dt;
        if (screen==Screen::Ride) {
            if (IsKeyPressed(KEY_F1)) drawIn3D=false;
            if (IsKeyPressed(KEY_F2)) drawIn3D=true;
            if (IsKeyPressed(KEY_ONE)) perspective=0;
            if (IsKeyPressed(KEY_TWO)) perspective=.4f;
            if (IsKeyPressed(KEY_THREE)) perspective=1;

            if (ride.lookingAtPostcard() && (activate || arcadeClicked(continueChoice()))) {
                ride.postcardSeen=true;
                selected=ride.pendingUnlock ? 2 : 0;
                arcadeCancelPress();
            } else if (ride.unlocking() && ride.unlock>=unlockContinueTime && (activate || arcadeClicked(continueChoice()))) {
                mission=1;
                carouselFocus=2;
                navigate(Screen::Missions);
            } else if (ride.showsResults(simulation)) {
                const bool rescue=simulation.impact().kind==ImpactKind::MotorVehicle;
                const bool picked=choose(ride.pendingUnlock ? 3 : 2,selected,[&](int index) {
                    return resultButton(index,rescue,ride.pendingUnlock);
                });
                if (IsKeyPressed(KEY_R) || (picked && selected==0)) start();
                else if (IsKeyPressed(KEY_M) || back || (picked && selected==1)) navigate(Screen::Title);
                else if (picked && selected==2) {
                    ride.unlockStarted=true;
                    arcadeCancelPress();
                }
            } else if (simulation.result()==RouteResult::Riding) {
                if (back || (!ride.clock.paused && arcadeClicked(pauseButton()))) {
                    ride.clock.paused=!ride.clock.paused;
                    selected=0;
                    arcadeCancelPress();
                } else if (ride.clock.paused) {
                    const bool picked=choose(3,selected,pauseChoice);
                    if (IsKeyPressed(KEY_R) || (picked && selected==1)) start();
                    else if (IsKeyPressed(KEY_M) || (picked && selected==2)) navigate(Screen::Title);
                    else if (picked && selected==0) {
                        ride.clock.paused=false;
                        arcadeCancelPress();
                    }
                } else if (IsKeyPressed(KEY_M)) navigate(Screen::Title);
            }
            if (screen==Screen::Ride) {
                const bool hadPostcard=ride.lookingAtPostcard();
                const bool hadResults=ride.showsResults(simulation);
                ride.advance(simulation,records,currentRideInput(),dt);
                if ((!hadPostcard && ride.lookingAtPostcard()) || (!hadResults && ride.showsResults(simulation)))
                    arcadeCancelPress();
                trace.update(trafficLog,simulation,renderer,perspective);
            }
        } else if (screen==Screen::Title) {
            if (back) exit=true;
            else if (choose(4,selected,titleChoice)) {
                if (selected==0) {
                    mission=0;
                    carouselFocus=2;
                    navigate(Screen::Missions);
                } else if (selected==1) {
                    handbook.open();
                    navigate(Screen::Controls);
                } else if (selected==2) navigate(Screen::Records);
                else exit=true;
            }
        } else if (screen==Screen::Missions) {
            const Screen next=updateMissionSelection(records,mission,carouselFocus,screenAge,back);
            if (next==Screen::Brief) mode=mission==0 ? RideMode::Class : RideMode::Lunch;
            if (next!=Screen::Missions) navigate(next);
        } else if (screen==Screen::Brief) {
            if (back) navigate(Screen::Missions);
            else if (choose(2,selected,briefChoice)) {
                if (selected==0) start();
                else navigate(Screen::Missions);
            }
        } else if (screen==Screen::Controls) {
            if (handbook.update(dt)) navigate(Screen::Title);
        } else if (screen==Screen::Records) {
            if (back) navigate(Screen::Title);
            else if (choose(2,selected,recordAction))
                navigate(selected==0 ? Screen::Title : Screen::ResetRecords);
        } else if (screen==Screen::ResetRecords) {
            if (back) {
                navigate(Screen::Records);
                screenAge=1.2f;
            }
            else if (choose(2,selected,resetChoice)) {
                if (selected==1) {
                    Records cleared=records;
                    cleared.clearPlayableMissions();
                    resetFailed=!cleared.save(recordPath);
                    if (!resetFailed) records=cleared;
                }
                navigate(Screen::Records);
                screenAge=1.2f;
            }
        }

        // Draw after handling transitions. Trailing presentation effects have their own clocks.
        if (screen!=Screen::Ride) menuTime+=dt;
        BeginDrawing();
        beginArcadeCanvas();
        if (screen==Screen::Ride) {
            drawRideScreen(renderer,simulation,ride,perspective,drawIn3D,selected);
        } else if (screen==Screen::Controls) handbook.draw();
        else if (screen==Screen::Records || screen==Screen::ResetRecords) {
            drawRecords(renderer,records,screen==Screen::Records ? selected : -1,resetFailed,
                        screen==Screen::Records ? screenAge : 1.2f);
            if (screen==Screen::ResetRecords) drawResetConfirmation(selected);
        } else {
            if (screen==Screen::Title) {
                renderer.drawTitleLandmark(TitleLandmark::Auditorium);
                drawTitle(selected,screenAge);
            } else {
                renderer.drawMenuCampus(menuTime,false);
                if (screen==Screen::Missions) drawCarousel(renderer,records,mission,carouselFocus,screenAge);
                else if (screen==Screen::Brief) drawBrief(renderer,mode,selected,menuTime);
            }
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) arcadePointerArmed=false;
        endArcadeCanvas();
        EndDrawing();
    }
    if (arcadeCanvas.id) {
        UnloadRenderTexture(arcadeCanvas);
        arcadeCanvas={};
    }
    renderer.releaseCampus();
    CloseWindow();
    return 0;
}
