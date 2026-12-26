// Opt-in Raylib acceptance runner. Run from an isolated working directory.
#include "raylib.h"
#include "rlgl.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <vector>

namespace {
int menuFrame = 0;
bool menuUnlocked = false;
int handbookKey = KEY_NULL;
bool handbookLoop = false;
const char* const reviewSave = "bike-rush-algebra-v07.txt";

int scriptedKey() {
    if (handbookLoop) return handbookKey;
    if (menuUnlocked) {
        switch (menuFrame) {
        case 13: case 133: case 151: return KEY_RIGHT;
        case 18: case 24: case 51: case 124: case 130: case 134: case 147: return KEY_ENTER;
        case 28: case 128: case 141: return KEY_ESCAPE;
        case 35: return KEY_M;
        case 44: case 46: case 122: case 129: return KEY_DOWN;
        default: return KEY_NULL;
        }
    }
    switch (menuFrame) {
    case 12: return KEY_RIGHT;
    case 15: case 22: case 28: case 59: case 244: return KEY_ENTER;
    case 19: return KEY_LEFT;
    case 33: case 45: return KEY_R;
    case 37: case 48: case 233: return KEY_ESCAPE;
    case 50: return KEY_M;
    case 42: case 56: case 239: case 241: return KEY_DOWN;
    case 92: case 111: case 128: case 145: case 160: case 174: case 195: case 217: return KEY_E;
    case 151: case 168: return KEY_RIGHT;
    case 187: return KEY_LEFT;
    case 213: return KEY_Q;
    case 224: case 229: return KEY_TAB;
    default: return KEY_NULL;
    }
}
bool scriptedPressed(int key) { return key!=KEY_NULL && key==scriptedKey(); }
bool scriptedFocused() { return true; }
bool scriptedDown(int key) {
    return (!menuUnlocked && key==KEY_E && menuFrame>=92 && menuFrame<=101) ||
           (key==KEY_W && menuFrame>=73 && menuFrame<84) ||
           ((key==KEY_ENTER || key==KEY_SPACE) && scriptedPressed(key));
}
bool scriptedMousePressed(int button) { return button==MOUSE_BUTTON_LEFT && menuFrame==7; }
bool scriptedMouseReleased(int button) { return button==MOUSE_BUTTON_LEFT && menuFrame==8; }
Vector2 scriptedMouse() {
    return menuFrame>=3 && menuFrame<=8 ? Vector2{635,325} : Vector2{-20,-20};
}
float scriptedDt() { return !menuUnlocked && menuFrame>=174 && menuFrame<195 ? .14f : 1.f/50; }
bool scriptedClose() { return menuFrame >= (menuUnlocked ? 157 : 253); }

void capture(const char* path) {
    rlDrawRenderBatchActive();
    Image frame=LoadImageFromScreen();
    if (!ExportImage(frame,path)) std::fprintf(stderr,"Capture failed: %s\n",path);
    UnloadImage(frame);
}

void scriptedEnd() {
    const char* shot=nullptr;
    if (!menuUnlocked) {
        switch (menuFrame) {
        case 0: shot="UI-01-title"; break;
        case 6: shot="UI-01-hover"; break;
        case 7: shot="UI-01-pressed"; break;
        case 11: shot="UI-02-algebra"; break;
        case 17: shot="UI-02-lunch-locked"; break;
        case 26: shot="UI-03-algebra"; break;
        case 32: shot="UI-08-countdown"; break;
        case 35: shot="UI-08-active-R-ignored"; break;
        case 40: shot="UI-06-algebra-pause"; break;
        case 46: shot="UI-06-retry-countdown"; break;
        case 69: shot="UI-04-page-1"; break;
        case 80: shot="UI-04-gameplay-input-isolated"; break;
        case 95: shot="UI-04-page-2"; break;
        case 103: shot="UI-04-hello-held-E"; break;
        case 113: shot="UI-04-page-3"; break;
        case 130: shot="UI-04-page-4"; break;

        case 146: shot="UI-04-page-5"; break;
        case 157: shot="UI-04-role-selected"; break;
        case 163: shot="UI-04-page-6"; break;
        case 172: shot="UI-04-walkers-selected"; break;
        case 193: shot="UI-04-page-7"; break;
        case 227: shot="UI-04-small-window"; break;
        case 196: shot="UI-04-page-8"; break;
        case 215: shot="UI-04-previous-page-Q"; break;
        case 181: shot="UI-04-pass-in-motion"; break;
        case 251: shot="UI-05-empty"; break;
        }
        // Visit the eighth spread and exercise a true 16:10 resize.
        if (menuFrame==225) SetWindowSize(800,500);
        if (menuFrame==230) SetWindowSize(1280,720);
    } else {
        switch (menuFrame) {
        case 17: shot="UI-02-lunch-unlocked"; break;
        case 22: shot="UI-03-lunch"; break;
        case 33: shot="UI-06-lunch-pause"; break;
        case 54: shot="UI-05-records-sweep"; break;
        case 111: shot="UI-05-records"; break;
        case 126: shot="UI-05-reset"; break;
        case 129: shot="UI-05-cancelled"; break;
        case 155: shot="UI-02-relocked"; break;
        }
    }
    if (shot) capture(TextFormat("screens/%s.png",shot));
    ++menuFrame;
    EndDrawing();
}
}

#define main reviewGameMain
#define IsKeyPressed scriptedPressed
#define IsKeyDown scriptedDown
#define IsMouseButtonPressed scriptedMousePressed
#define IsMouseButtonDown scriptedMousePressed
#define IsMouseButtonReleased scriptedMouseReleased
#define GetMousePosition scriptedMouse
#define GetFrameTime scriptedDt
#define WindowShouldClose scriptedClose
#define IsWindowFocused scriptedFocused
#define EndDrawing scriptedEnd
#include "../src/Renderer.cpp"
#include "../src/RendererProjected.cpp"
#include "../src/RendererHud.cpp"
#include "../src/Presentation.cpp"
#include "../src/Handbook.cpp"
#include "../src/main.cpp"
#undef main
#undef IsKeyPressed
#undef IsKeyDown
#undef IsMouseButtonPressed
#undef IsMouseButtonDown
#undef IsMouseButtonReleased
#undef GetMousePosition
#undef GetFrameTime
#undef WindowShouldClose
#undef IsWindowFocused
#undef EndDrawing

namespace {
struct Driver {
    float targetX=0, targetSpeed=7.4f;
    bool wait=false;
    float algebraPace=7.7f, lunchPace=7.5f;
    float normalStopBefore=4.f, normalCheckDistance=11.f;
    float laneChangeCost=.18f, lanePreferenceCost=.035f, preferredLane=0, desiredClearance=1.2f;

    void useCleanReviewPolicy(RideMode mode) {
        // These paces and lane preferences complete the default traffic seed
        // with no hits. They only affect the supplemental clean-record fixture.
        if (mode==RideMode::Class) {
            algebraPace=7.74f;
            normalStopBefore=3.4f;
            normalCheckDistance=14.7f;
            laneChangeCost=.15f;
            lanePreferenceCost=.13f;
            preferredLane=-2.1f;
            desiredClearance=1.07f;
        } else {
            lunchPace=8.80f;
            laneChangeCost=.23f;
            lanePreferenceCost=.14f;
            preferredLane=-1.3f;
            desiredClearance=.90f;
        }
    }

    Input update(const Simulation& ride,int frame,int strategy) {
        if (strategy<3) return {strategy==2 && frame<23 ? -1 : 0,strategy!=0,false,false};
        const bool lunch=ride.mode()==RideMode::Lunch;
        if (frame%8==0) {
            float best=1e6f;
            wait=false;
            const float horizon=strategy==4 ? 2.7f : 1.95f;
            for (float path : {-2.61f,-1.25f,0.f,1.25f,2.61f}) {
                float risk=laneChangeCost*std::abs(path-ride.player.x)+lanePreferenceCost*std::abs(path-preferredLane);
                for (const Rider& rider : ride.traffic) {
                    if (!rider.active || rider.personality==Personality::Controller) continue;
                    const float gap=rider.z-ride.player.z;
                    if (gap>20 || gap<-2) continue;
                    if (gap<0 && strategy==4) {
                        const float clearance=std::abs(rider.x-path);
                        if(clearance<1.12f) risk+=(1.12f-clearance)*6*(1+gap/2);
                        continue;
                    }
                    const bool lateral=rider.junctionMotion!=JunctionMotion::Road;
                    const float pace=rider.pace<0 ? rider.speed : rider.pace;
                    const float relative=std::max(4.f,ride.player.speed)-(lateral ? 0 : rider.direction*pace);
                    if (relative<=.2f) continue;
                    const float t=std::max(0.f,gap/relative);
                    if (t>horizon) continue;
                    float x=rider.x;
                    if (lateral && rider.state==TrafficState::Crossing)
                        x+=std::sin(rider.heading*DEG2RAD)*rider.speed*t;
                    if (rider.personality==Personality::Distracted) x+=(rider.homeX-rider.x)*-.15f;
                    const float playerX=ride.player.x+std::clamp(path-ride.player.x,-4.5f*t,4.5f*t);
                    const float clearance=std::abs(x-playerX);
                    if (clearance<desiredClearance) risk+=(desiredClearance-clearance)*(horizon+1-t)*2.8f;
                }
                if (risk<best) { best=risk; targetX=path; }
            }
            wait=best>3.2f && ride.player.speed>4.9f;
            targetSpeed=best>1.55f ? 4.4f : lunch ? lunchPace : strategy==4 ? algebraPace : 7.35f;
        }
        const float z=ride.player.z;
        const float junction=firstJunctionPosition(ride.mode(),campusJunctions[0])-z;
        if (!lunch && strategy==4 && junction<normalCheckDistance && junction>normalStopBefore &&
            ride.junctionSignal(z+junction)!=Signal::Go) wait=true;
        if (lunch) {
            for (float crossing : {lunchEarlyCrossing,lunchSecondCrossing,lunchJunction})
                if (crossing-z>=2.f && crossing-z<5.f && ride.junctionSignal(crossing)!=Signal::Go) wait=true;
        }
        const float path=lunch && z>147 && z<173 ? -1.3f : targetX;
        const float error=ride.player.x-path;
        const int steer=std::abs(error)>(lunch?.27f:.33f) ? (error>0 ? 1 : -1) : 0;
        Input input{steer,ride.player.speed<targetSpeed-.08f,ride.player.speed>targetSpeed+.14f,wait};
        if (lunch) {
            for(float bump : lunchBumps) if (bump-z>=0 && bump-z<8.f) {
                input.accelerate=false;
                input.brake=ride.player.speed>4.75f;
            }
        }
        return input;
    }
};

constexpr float reviewStep = 1.f/60;
void reviewFrame(Renderer& renderer,const Simulation& ride,const CollisionAnimation& impact,
                 float arrival,bool results,const char* path=nullptr,RecordUpdate record={},
                 const Camera3D* camera=nullptr,WorldPreview preview={}) {
    const std::string destination = path ? path : "";
    BeginDrawing();
    renderer.draw3D(ride,ride.cameraX(),ride.elapsed()+ride.rescueTime(),.4f,impact,arrival,camera,true,preview);
    renderer.drawHud(ride,impact,record,false,arrival,.8f,results);
    renderer.drawTrafficCalls(ride,.4f,false,camera);
    if (path) capture(destination.c_str());
    EndDrawing();
}

void recordSamples(const char* key,std::vector<double>& frames) {
    if (frames.empty()) return;
    std::sort(frames.begin(),frames.end());
    std::printf("%s %zu frames median %.2f ms p95 %.2f ms\n",key,frames.size(),
                frames[frames.size()/2],frames[frames.size()*95/100]);
}

void recordedFinish(Renderer& renderer,Simulation& ride);

int replay(Renderer& renderer,RideMode mode,bool sequence) {
    const char* which = mode==RideMode::Class ? "algebra" : "lunch";
    int successes=0;
    for (int strategy=0;strategy<5;++strategy) {
        Simulation ride;
        ride.startRide(mode);
        Driver driver;
        CollisionAnimation impact;
        std::vector<double> ordinary,congested;
        bool delivery=false,canopy=false,overlap=false;
        int passFrames=0, tumbleFrames=0;
        const bool inspect=strategy==(mode==RideMode::Class ? 3 : 4);
        const std::array<float,8> landmarks = mode==RideMode::Lunch ?
            std::array<float,8>{42,80,105,114,128,165,199,223} :
            std::array<float,8>{13,35,78,102,139,163,203,265};
        std::size_t next=0;
        for (int frame=0;ride.result()==RouteResult::Riding;++frame) {
            const int hits=ride.collisions();
            ride.update(reviewStep,driver.update(ride,frame,strategy));
            impact.update(ride.impact(),reviewStep);
            if (!inspect) continue;
            const float z=ride.player.z;
            if (next<landmarks.size() && z>=landmarks[next]) {
                reviewFrame(renderer,ride,impact,-1,false,TextFormat("screens/ENV-%s-%03d.png",which,int(landmarks[next])));
                ++next;
            }
            if (!canopy && z>(mode==RideMode::Lunch ? 65.f : 125.f)) {
                reviewFrame(renderer,ride,impact,-1,false,TextFormat("screens/ENV-%s-canopy.png",which));
                canopy=true;
            }
            if (!delivery) {
                for (const Rider& rider : ride.traffic) {
                    const float gap=rider.z-z;
                    if (!rider.active || rider.personality!=Personality::Delivery || gap<-.8f || gap>11.f ||
                        std::abs(rider.x)>3.f || rider.state!=TrafficState::Passing || rider.deliveryBurst<.30f) continue;
                    if (std::any_of(rider.dust.begin(),rider.dust.end(),[](const auto& puff){return puff.remaining>.2f;})) {
                        std::printf("%s authored pass rider %u at %.2f m\n",which,rider.id,z);
                        delivery=true;
                        passFrames=61;
                        break;
                    }
                }
            }
            if (passFrames>0) {
                if (passFrames%4==1)
                    reviewFrame(renderer,ride,impact,-1,false,TextFormat("clips/%s-delivery-%02d.png",which,61-passFrames));
                --passFrames;
            }
            const auto& calls=ride.trafficCalls();
            if (!overlap && std::count_if(calls.begin(),calls.end(),[](const TrafficCall& call){return call.remaining>0;})>=2) {
                overlap=true;
                reviewFrame(renderer,ride,impact,-1,false,TextFormat("screens/FX-calls-%s.png",which));
            }
            if (ride.collisions()>hits && !tumbleFrames) tumbleFrames=59;
            if (tumbleFrames>0) {
                if(tumbleFrames%7==3)
                    reviewFrame(renderer,ride,impact,-1,false,
                                TextFormat("clips/%s-tumble-%d-%02d.png",which,ride.collisions(),59-tumbleFrames));
                --tumbleFrames;
            }
            if (sequence && frame%30==0)
                reviewFrame(renderer,ride,impact,-1,false,TextFormat("clips/%s-route-%04d.png",which,frame));
            auto* sample = z>30 && z<44 ? &ordinary :
                           mode==RideMode::Lunch ? (z>195 && z<208 ? &congested : nullptr) :
                                                   (z>146 && z<160 ? &congested : nullptr);
            if (sample && sample->size()<100) {
                const double start=GetTime();
                reviewFrame(renderer,ride,impact,-1,false);
                sample->push_back((GetTime()-start)*1000);
            }
        }
        const bool arrived = ride.result()==RouteResult::Arrived;
        successes+=arrived;
        const MissionResult result=ride.missionResult();
        std::printf("%s strategy %d: result %d time %.2f distance %.2f hits %d score %d rank %c\n",
                    which,strategy,int(ride.result()),ride.elapsed(),ride.player.z,ride.collisions(),result.total(),
                    result.grade(3-ride.collisions(),mode));
        if (inspect) {
            recordSamples(TextFormat("%s ordinary",which),ordinary);
            recordSamples(TextFormat("%s congested",which),congested);
            if (arrived) {
                Records sessionRecords;
                const auto update=sessionRecords.update(mode,true,ride.elapsed(),ride.player.z,result.total(),
                                                        result.grade(3-ride.collisions(),mode));
                for (int i=0;i<=6;++i) reviewFrame(renderer,ride,{},i*.50f,i==6,
                    TextFormat("clips/%s-arrival-%02d.png",which,i),update);
                reviewFrame(renderer,ride,{},3,true,TextFormat("screens/S08-%s.png",which),update);
                recordedFinish(renderer,ride);
            }
        }
    }
    return successes;
}

void benchmarkReview(Renderer& renderer) {
    for (RideMode mode : {RideMode::Class,RideMode::Lunch}) {
        const char* name=mode==RideMode::Class ? "Algebra" : "Lunch";
        Simulation ride;
        ride.startRide(mode);
        Driver driver;
        int tick=0;
        for (bool congested : {false,true}) {
            const float region=congested ? (mode==RideMode::Lunch ? 195.f : 146.f) : 30.f;
            while (ride.player.z<region && ride.result()==RouteResult::Riding)
                ride.update(reviewStep,driver.update(ride,tick++,4));
            std::vector<double> total, submit, present;
            for (int frame=0;frame<120;++frame) {
                ride.update(reviewStep,driver.update(ride,tick++,4));
                const double start=GetTime();
                BeginDrawing();
                renderer.draw3D(ride,ride.cameraX(),ride.elapsed());
                renderer.drawHud(ride,{}, {},false,-1);
                renderer.drawTrafficCalls(ride,.4f,false);
                rlDrawRenderBatchActive();
                const double submitted=GetTime();
                EndDrawing();
                const double end=GetTime();
                if (frame>=20) {
                    total.push_back((end-start)*1000);
                    submit.push_back((submitted-start)*1000);
                    present.push_back((end-submitted)*1000);
                }
            }
            const char* regionName=congested ? "congested" : "ordinary";
            recordSamples(TextFormat("%s %s total",name,regionName),total);
            recordSamples(TextFormat("%s %s submit",name,regionName),submit);
            recordSamples(TextFormat("%s %s present",name,regionName),present);
        }
    }
}

bool supplementalReview(Renderer& renderer) {
    Simulation ride;
    ride.startRide(RideMode::Class);
    Driver driver;
    driver.useCleanReviewPolicy(RideMode::Class);
    for (int frame=0;ride.result()==RouteResult::Riding;++frame)
        ride.update(reviewStep,driver.update(ride,frame,4));
    const MissionResult score=ride.missionResult();
    const bool perfect=ride.result()==RouteResult::Arrived && ride.collisions()==0;
    bool timeOnlyRecord=false;
    if (perfect) {
        Records records;
        auto record=records.update(RideMode::Class,true,ride.elapsed(),ride.player.z,score.total(),score.grade(3));
        reviewFrame(renderer,ride,{},3,true,"screens/S08b-algebra-perfect.png",record);
        Records priorRide;
        priorRide.update(RideMode::Class,true,ride.elapsed()+1.f,275.f,score.total()+250,'A');
        const auto faster=priorRide.update(RideMode::Class,true,ride.elapsed(),ride.player.z,
                                           score.total(),score.grade(3));
        timeOnlyRecord=faster.bestTime && !faster.highScore;
        if (timeOnlyRecord)
            reviewFrame(renderer,ride,{},3,true,"screens/S08b-time-only.png",faster);
    }
    std::printf("Algebra clean supplemental ride: %d hits, %.2f s, score %d\n",
                ride.collisions(),ride.elapsed(),score.total());
    Simulation lunchRide;
    lunchRide.startRide(RideMode::Lunch);
    Driver lunchDriver;
    lunchDriver.useCleanReviewPolicy(RideMode::Lunch);
    for (int frame=0;lunchRide.result()==RouteResult::Riding;++frame)
        lunchRide.update(reviewStep,lunchDriver.update(lunchRide,frame,4));
    const auto lunchScore=lunchRide.missionResult();
    const bool lunchPerfect=lunchRide.result()==RouteResult::Arrived && lunchRide.collisions()==0;
    if (lunchPerfect) {
        Records records;
        const auto record=records.update(RideMode::Lunch,true,lunchRide.elapsed(),lunchRide.player.z,
                                         lunchScore.total(),lunchScore.grade(3,RideMode::Lunch));
        reviewFrame(renderer,lunchRide,{},3,true,"screens/UI-10-lunch-perfect.png",record);
    }
    std::printf("Lunch clean supplemental ride: %d hits, %.2f s, score %d\n",
                lunchRide.collisions(),lunchRide.elapsed(),lunchScore.total());
    for (RideMode mode : {RideMode::Class,RideMode::Lunch}) {
        ride.startRide(mode);
        ride.player.z=mode==RideMode::Class ? 127.f : 67.f;
        BeginDrawing();
        renderer.draw2D(ride,0,0);
        renderer.drawHud(ride,{}, {},false,-1);
        capture(mode==RideMode::Class ? "screens/2D-algebra.png" : "screens/2D-lunch.png");
        EndDrawing();
    }
    for (RideMode mode : {RideMode::Class,RideMode::Lunch}) {
        ride.startRide(mode);
        Driver routeDriver;
        int removals=0, visibleRemovals=0;
        for (int frame=0;ride.result()==RouteResult::Riding;++frame) {
            const auto before=ride.traffic;
            ride.update(reviewStep,routeDriver.update(ride,frame,4));
            for(int slot=0;slot<ride.trafficCount();++slot) {
                const auto& previous=before[slot];
                const auto& current=ride.traffic[slot];
                if (!previous.active || (current.active && previous.id==current.id)) continue;
                ++removals;
                if (renderer.trafficVisible(ride,previous)) {
                    ++visibleRemovals;
                    std::printf("Visible transition mode %d rider %u at %.2f m: %s\n",
                                int(mode),previous.id,ride.player.z,current.removal);
                }
            }
        }
        std::printf("Mode %d route removals %d; visible on prior pose %d\n",int(mode),removals,visibleRemovals);
    }
    ride.startRoute();
    constexpr std::array<int,4> blocks{10,16,19,31};
    for (int block : blocks) {
        ride.player.z=block*campusBlockMetres+4.f;
        Camera3D camera=renderer.comparisonCamera(0,58.f);
        camera.target.z+=5.f;
        BeginDrawing();
        renderer.draw3D(ride,0,0,.4f,{},-1,&camera,false);
        capture(TextFormat("screens/ENV-landmark-%02d.png",block));
        EndDrawing();
    }
    return perfect && lunchPerfect && timeOnlyRecord;
}

void isolate(Simulation& ride) {
    for (Rider& rider : ride.traffic) {
        rider.active=false;
        rider.id=7000;
    }
}

void specialScenes(Renderer& renderer) {
    for (RideMode mode : {RideMode::Class,RideMode::Lunch}) {
        const char* which=mode==RideMode::Class ? "algebra" : "lunch";
        Simulation ride;
        ride.startRide(mode);
        isolate(ride);
        while (ride.result()==RouteResult::Riding) ride.update(.25f,{0,false,false,true});
        reviewFrame(renderer,ride,{},-1,true,TextFormat("screens/S09b-%s-timeout.png",which));

        ride.startRide(mode);
        isolate(ride);
        CollisionAnimation impact;
        for (int hit=1;hit<=3;++hit) {
            Rider& obstacle=ride.traffic[hit];
            obstacle=Rider{ride.player.x+(hit%2 ? .14f : -.14f),ride.player.z+.66f};
            obstacle.obstacle=true;
            obstacle.id=7800+hit;
            for(int i=0;i<=78;++i) {
                ride.update(reviewStep,{0,false,false,true});
                impact.update(ride.impact(),reviewStep);
                if(i==5) obstacle.active=false;
                if ((i%8==0 && i<=56) || i==78)
                    reviewFrame(renderer,ride,impact,-1,i==78,
                                TextFormat("clips/%s-hit%d-%02d.png",which,hit,i));
            }
        }
        std::printf("%s isolated contacts %d, outcome %d\n",which,ride.collisions(),int(ride.result()));
        reviewFrame(renderer,ride,impact,-1,true,TextFormat("screens/S09a-%s-third-hit.png",which));
    }

    for (Vehicle vehicle : {Vehicle::Car,Vehicle::Shuttle}) {
        const char* name=vehicle==Vehicle::Car ? "car" : "shuttle";
        Simulation ride;
        ride.startRide(RideMode::Lunch);
        ride.player.speed=0;
        const float start = vehicle==Vehicle::Car ? lunchEarlyCrossing+1.f : lunchJunction;
        if (vehicle==Vehicle::Car) {
            for(int i=0;i<24*60;++i) ride.update(reviewStep,{0,false,false,true});
        }
        ride.player.z=start;
        for(int i=0;i<4*60 && ride.result()==RouteResult::Riding;++i)
            ride.update(reviewStep,{vehicle==Vehicle::Car && i<32 ? -1 : 0,false,false,true});
        if (ride.impact().kind!=ImpactKind::MotorVehicle || ride.traffic[ride.impact().rider].vehicle!=vehicle) {
            std::fprintf(stderr,"No authored %s contact\n",name);
            continue;
        }
        CollisionAnimation impact;
        for(int i=0;i<312;++i) {
            impact.update(ride.impact(),reviewStep);
            if (i%10==0)
                reviewFrame(renderer,ride,impact,-1,!ride.rescuing(),TextFormat("clips/rescue-%s-%03d.png",name,i));
            ride.update(reviewStep,{0,false,false,true});
        }
        reviewFrame(renderer,ride,impact,-1,true,TextFormat("screens/S09c-%s.png",name));
        std::printf("%s impact %.2f m rescue %.2f s, elapsed %.3f, reason %d\n",
                    name,ride.player.z,ride.rescueTime(),ride.elapsed(),int(ride.impact().kind));
    }

    for(float bump : lunchBumps) for (bool fast : {false,true}) {
        Simulation ride;
        ride.startRide(RideMode::Lunch);
        isolate(ride);
        ride.player.z=bump-.10f;
        ride.player.speed=fast ? 10.f : 5.f;
        float peak=0, min=ride.player.speed;
        for (int i=0;i<49;++i) {
            ride.update(reviewStep,{0,fast,false,false});
            peak=std::max(peak,ride.bumpLift());
            min=std::min(min,ride.player.speed);
            if (i%5==0)
                reviewFrame(renderer,ride,{},-1,false,TextFormat("clips/bump-%d-%s-%02d.png",int(bump),fast?"fast":"slow",i));
        }
        std::printf("Bump %.0f %s peak %.3f m min speed %.3f m/s hits %d\n",bump,fast?"fast":"slow",peak,min,ride.collisions());
    }
}

void recordedFinish(Renderer& renderer,Simulation& ride) {
    if (ride.result()!=RouteResult::Arrived) return;
    const char* which=ride.mode()==RideMode::Lunch ? "lunch" : "algebra";
    const float finished=ride.elapsed();
    const int score=ride.missionResult().total();
    Records records=Records::load(reviewSave);
    RidePresentation flow;
    flow.clock.countdown=0;
    for (int frame=0;frame<240;++frame) {
        flow.advance(ride,records,{},reviewStep);
        if (frame%8!=0) continue;
        BeginDrawing();
        renderer.draw3D(ride,ride.cameraX(),flow.time,.4f,{},flow.arrival);
        if (flow.lookingAtPostcard()) {
            Presentation::drawPostcard(renderer,ride.mode(),flow.postcard);
            if (frame==216) capture(TextFormat("screens/UI-09-%s-postcard.png",which));
        } else renderer.drawHud(ride,{},flow.recordUpdate,flow.saveFailed,flow.arrival,0,false);
        capture(TextFormat("clips/UI-09-%s-%03d.png",which,frame));
        EndDrawing();
    }
    flow.postcardSeen=true;
    BeginDrawing();
    renderer.draw3D(ride,ride.cameraX(),flow.time,.4f,{},flow.arrival);
    renderer.drawHud(ride,{},flow.recordUpdate,flow.saveFailed,flow.arrival,.80f,true,
                     flow.pendingUnlock ? 2 : 0,flow.pendingUnlock);
    capture(TextFormat("screens/UI-10-%s-success.png",which));
    EndDrawing();
    if (flow.pendingUnlock) {
        flow.unlockStarted=true;
        for (int frame=0;frame<240;++frame) {
            flow.advance(ride,records,{},reviewStep);
            if (frame%4!=0) continue;
            BeginDrawing();
            Presentation::drawUnlock(renderer,flow.unlock);
            capture(TextFormat("clips/UI-11-unlock-%03d.png",frame));
            if (frame==224) capture("screens/UI-11-unlock.png");
            EndDrawing();
        }
    }
    const Records saved=Records::load(reviewSave);
    std::printf("%s finished at %.3fs score %d, postcard keeps %.3fs score %d, saved=%d unlocked=%d\n",
                which,finished,score,ride.elapsed(),ride.missionResult().total(),!flow.saveFailed,saved.lunchUnlocked());
}

float elevationOf(Camera3D camera) {
    return std::atan2(camera.position.y-camera.target.y,
                      std::hypot(camera.position.x-camera.target.x,camera.position.z-camera.target.z))*180.f/PI;
}

void reviewComparisons(Renderer& renderer) {
    constexpr const char* angles[]{"front","oblique","overhead"};
    const Camera3D views[]{
        {{0,5.5f,-23},{0,4.1f,5.1f},{0,1,0},28.f,CAMERA_PERSPECTIVE},
        {{22,10.5f,-21},{0,4.3f,5.3f},{0,1,0},26.f,CAMERA_PERSPECTIVE},
        {{0,31,6.9f},{0,0,6.9f},{0,0,1},25.f,CAMERA_ORTHOGRAPHIC}
    };
    for (int variant=0;variant<2;++variant) for (int i=0;i<3;++i) {
        BeginDrawing();
        renderer.drawCanteenReview(views[i],variant!=0);
        capture(TextFormat("screens/W-02-%c-%s.png",'A'+variant,angles[i]));
        EndDrawing();
    }
    Simulation gate;
    gate.startRide(RideMode::Crossing);
    gate.player.z=gate.definition().metres-10.f;
    Camera3D gateView{{1.1f,3.8f,-7.6f},{0,2.6f,10.f},{0,1,0},43.f,CAMERA_PERSPECTIVE};
    BeginDrawing();
    renderer.draw3D(gate,0,0,.4f,{},-1,&gateView,false);
    capture("screens/W-01-second-gate.png");
    EndDrawing();
    for (int variant=0;variant<2;++variant) {
        BeginDrawing();
        ClearBackground(bookBlue);
        renderer.drawMochi({103,124,542,462},MochiPose::Cycling,.53f,{false,variant!=0,false});
        renderer.drawMochi({699,148,471,427},MochiPose::Celebrating,.82f,{false,variant!=0,false});
        capture(TextFormat("screens/G-05-%s-close.png",variant ? "compact" : "current"));
        EndDrawing();
    }
    Simulation canteen;
    canteen.startRide(RideMode::Lunch);
    canteen.player.z=223.f;
    const auto view=renderer.reviewRideCamera(canteen,65,JunctionZoom::None,false);
    for (int i=0;i<2;++i)
        reviewFrame(renderer,canteen,{},-1,false,TextFormat("screens/W-02-%c-approach.png",'A'+i),{},
                    &view,{false,false,i!=0});

    for (RideMode mode : {RideMode::Class,RideMode::Lunch}) {
        const char* which=mode==RideMode::Lunch ? "lunch" : "algebra";
        const float junction=mode==RideMode::Lunch ? lunchJunction :
                             firstJunctionPosition(mode,campusJunctions[0]);
        Simulation ride;
        ride.startRide(mode);
        ride.player.z=junction-21.f;
        ride.player.speed=8.9f;
        for (int frame=0;frame<56;++frame) {
            ride.update(reviewStep,{0,true,false,false});
            if (frame%6!=0 && frame!=41) continue;
            for (float angle : {65.f,60.f,55.f}) {
                Camera3D camera=renderer.reviewRideCamera(ride,angle,JunctionZoom::None,false);
                reviewFrame(renderer,ride,{},-1,false,TextFormat("clips/W-03-%s-%.0f-%02d.png",which,angle,frame),{},&camera);
            }
            for (JunctionZoom zoom : {JunctionZoom::PullbackPriority,JunctionZoom::Combine}) {
                Camera3D camera=renderer.reviewRideCamera(ride,60,zoom,true);
                reviewFrame(renderer,ride,{},-1,false,
                            TextFormat("clips/W-03-%s-%s-%02d.png",which,
                                       zoom==JunctionZoom::Combine ? "combined" : "pullback-priority",frame),{},&camera);
            }
            if (frame!=41) continue;
            for (float angle : {65.f,60.f,55.f}) {
                for (int option=0;option<4;++option) {
                    const JunctionZoom zoom=option==0 ? JunctionZoom::None : option==3 ? JunctionZoom::Combine :
                                            JunctionZoom::PullbackPriority;
                    const char* label=option==0 ? "base" : option==1 ? "pullback" : option==2 ? "priority" : "combined";
                    float lift=0;
                    Camera3D camera=renderer.reviewRideCamera(ride,angle,zoom,option>=2,&lift);
                    reviewFrame(renderer,ride,{},-1,false,
                                TextFormat("screens/W-03-%s-%.0f-%s.png",which,angle,label),{},&camera);
                    const auto near=arcadeProject({ride.player.x-.50f,1.05f,0},camera);
                    const auto far=arcadeProject({ride.player.x+.50f,1.05f,0},camera);
                    const auto top=arcadeProject({ride.player.x,1.55f,0},camera);
                    const auto bottom=arcadeProject({ride.player.x,0,0},camera);
                    std::printf("%s z %.2f angle %.0f actual %.2f %s lift %.2f fov %.2f rider %.1f px high, %.1f px/m across\n",
                                which,ride.player.z,angle,elevationOf(camera),label,lift,camera.fovy,
                                std::abs(top.y-bottom.y),std::hypot(far.x-near.x,far.y-near.y));
                }
            }
        }
        Camera3D camera=renderer.reviewRideCamera(ride,65,JunctionZoom::None,false);
        for (int adjusted=0;adjusted<2;++adjusted) {
            reviewFrame(renderer,ride,{},-1,false,TextFormat("screens/G-05-%s-%s.png",which,adjusted ? "compact" : "current"),
                        {},&camera,{false,adjusted!=0,false});
            reviewFrame(renderer,ride,{},-1,false,TextFormat("screens/W-04-%s-%s.png",which,adjusted ? "warm" : "current"),
                        {},&camera,{adjusted!=0,false,false});
            std::vector<double> frames;
            for (int frame=0;frame<66;++frame) {
                const double start=GetTime();
                reviewFrame(renderer,ride,{},-1,false,nullptr,{},&camera,{adjusted!=0,false,false});
                if (frame>=12) frames.push_back((GetTime()-start)*1000);
            }
            recordSamples(TextFormat("W-04 %s matched %s",which,adjusted ? "warm" : "current"),frames);
        }
    }
}

void reviewMechanics(Renderer& renderer) {
    for (RideMode mode : {RideMode::Class,RideMode::Lunch}) {
        const char* which=mode==RideMode::Lunch ? "lunch" : "algebra";
        const std::array<float,3> crossings=mode==RideMode::Lunch
            ? std::array<float,3>{lunchEarlyCrossing,lunchSecondCrossing,lunchJunction}
            : std::array<float,3>{firstJunctionPosition(mode,campusJunctions[0]),0,0};
        for (float junction : crossings) {
            if (junction==0) continue;
            Simulation ride;
            ride.startRide(mode);
            ride.player.z=junction-9.f;
            ride.player.speed=0;
            std::array<int,3> seen{};
            for (int tick=0;tick<13*60;++tick) {
                ride.update(reviewStep,{0,false,false,true});
                const int phase=int(ride.junctionSignal(junction));
                if (++seen[phase]==(phase==int(Signal::Stop) ? 152 : 36)) {
                    constexpr const char* labels[]{"green","amber","red"};
                    reviewFrame(renderer,ride,{},-1,false,
                                TextFormat("screens/G-03-%s-%.0f-%s.png",which,junction,labels[phase]));
                }
                if (junction==crossings[0] && tick%31==0)
                    reviewFrame(renderer,ride,{},-1,false,TextFormat("clips/G-03-%s-%03d.png",which,tick));
            }
            for (float speed : {5.f,10.f}) {
                ride.startRide(mode);
                ride.player.z=junction-19.f;
                ride.player.speed=speed;
                for (int tick=0;tick<24;++tick) ride.update(reviewStep,{0,speed==10.f,false,false});
                reviewFrame(renderer,ride,{},-1,false,
                            TextFormat("screens/G-03-%s-%.0f-approach-%d.png",which,junction,int(speed*3.6f)));
            }
        }
        Simulation ride;
        ride.startRide(mode);
        isolate(ride);
        ride.player.z=20;
        for (int i=0;i<151;++i) {
            const Input input{0,i>=32 && i<96,false,i>=96,i>=22 && i<40};
            ride.update(reviewStep,input);
            if (i%6==0) reviewFrame(renderer,ride,{},-1,false,TextFormat("clips/UI-07-%s-%03d.png",which,i));
            if (i==0 || i==28 || i==87 || i==104) {
                const char* state=i==0 ? "cruise" : i==28 ? "bell" : i==87 ? "charge" : "brake";
                reviewFrame(renderer,ride,{},-1,false,TextFormat("screens/UI-07-%s-%s.png",which,state));
            }
        }
        for (bool ring : {false,true}) {
            Simulation encounter;
            encounter.startRide(mode);
            isolate(encounter);
            encounter.player.z=24;
            for (int i=0;i<2;++i) {
                Rider& rider=encounter.traffic[i];
                rider=Rider{i==0 ? .08f : -1.1f,encounter.player.z+6.1f+2*i,3.4f};
                rider.homeX=rider.x;
                rider.id=8200+i;
                rider.personality=i==0 ? Personality::Leisure : Personality::Distracted;
            }
            for (int i=0;i<=49;++i) {
                encounter.update(reviewStep,{0,false,false,false,ring && i==9});
                if (i%5==0) reviewFrame(renderer,encounter,{},-1,false,
                    TextFormat("clips/G-04-%s-%s-%02d.png",which,ring ? "bell" : "baseline",i));
                if (i==27) reviewFrame(renderer,encounter,{},-1,false,
                    TextFormat("screens/G-04-%s-%s.png",which,ring ? "bell" : "baseline"));
            }
            std::printf("%s bell %d after matched playback: leisurely x %.3f distracted x %.3f\n",
                        which,ring,encounter.traffic[0].x,encounter.traffic[1].x);
        }
    }
    Simulation motor;
    motor.startRide(RideMode::Class);
    isolate(motor);
    motor.player.z=firstJunctionPosition(motor.mode(),campusJunctions[0]);
    motor.player.speed=0;
    for (int i=0;i<13*60 && !motor.impact().serial;++i) motor.update(reviewStep,{0,false,false,true});
    if (motor.impact().kind==ImpactKind::RecoverableMotor) {
        CollisionAnimation impact;
        for (int frame=0;frame<66;++frame) {
            impact.update(motor.impact(),reviewStep);
            if (frame%4==0)
                reviewFrame(renderer,motor,impact,-1,false,TextFormat("clips/G-07-algebra-motor-%02d.png",frame));
            if (frame==24) reviewFrame(renderer,motor,impact,-1,false,"screens/G-07-algebra-motor.png");
            motor.update(reviewStep,{});
        }
    }
}

void approvedCameraReview(Renderer& renderer) {
    for (RideMode mode : {RideMode::Class,RideMode::Lunch}) {
        const char* which=mode==RideMode::Lunch ? "lunch" : "algebra";
        const float junction=mode==RideMode::Lunch ? lunchJunction :
                             firstJunctionPosition(mode,campusJunctions[0]);
        Simulation ride;
        ride.startRide(mode);
        isolate(ride);
        ride.player.z=junction-31.f;
        // The same gameplay speed drives the preview, while these checkpoints
        // place the bike clear of traffic so the whole camera motion is visible.
        for (int tick=0;tick<76;++tick) ride.update(reviewStep,{0,true});
        for (int frame=0;frame<=48;++frame) {
            ride.player.z=junction-31.f+frame;
            ride.update(reviewStep,{0,frame<34});
            if (frame%3!=0) continue;
            const float gap=junction-ride.player.z;
            float lift=0;
            const Camera3D camera=renderer.reviewRideCamera(ride,60,JunctionZoom::Combine,true,&lift);
            reviewFrame(renderer,ride,{},-1,false,TextFormat("clips/approved-%s-%02d.png",which,frame));
            if (frame==0 || frame==18 || frame==48) {
                reviewFrame(renderer,ride,{},-1,false,TextFormat("screens/approved-%s-%02d.png",which,frame));
                std::printf("%s gap %+.2f m lift %.2f m FOV %.2f degrees\n",which,gap,lift,camera.fovy);
            }
        }
    }
}
void milestoneHandbook() {
    handbookLoop=true;
    Handbook guide;
    guide.open();
    constexpr float step=1.f/12.f;
    for (int page=0;page<Handbook::pageCount;++page) {
        if (page) {
            handbookKey=KEY_E;
            guide.update(0);
            handbookKey=KEY_NULL;
        }
        const int frames=int(std::ceil(lessonLengths[page]/step));
        for (int frame=0;frame<frames;++frame) {
            if (frame) guide.update(step);
            BeginDrawing();
            guide.draw();
            if (frame==10) capture(TextFormat("screens/handbook-%d.png",page+1));
            if ((page==1 && frame==30) || (page==2 && (frame==40 || frame==60 || frame==75)) ||
                (page==3 && (frame==18 || frame==65)) || (page==6 && (frame==23 || frame==44 || frame==54)))
                capture(TextFormat("screens/handbook-%d-beat-%02d.png",page+1,frame));
            capture(TextFormat("clips/handbook-%d-%03d.png",page+1,frame));
            EndDrawing();
        }
        if (page==4 || page==5) {
            const int count=page==4 ? 6 : 4;
            for (int i=0;i<count;++i) {
                if (i) {
                    handbookKey=KEY_RIGHT;
                    guide.update(0);
                    handbookKey=KEY_NULL;
                }
                guide.update(.24f);
                BeginDrawing();
                guide.draw();
                capture(TextFormat("screens/handbook-%d-example-%d.png",page+1,i+1));
                EndDrawing();
            }
        }
    }
    handbookKey=KEY_ESCAPE;
    const bool exits=guide.update(0);
    handbookKey=KEY_NULL;
    handbookLoop=false;
    std::printf("Handbook: Q/E navigation in menu run, all example states via Right, Escape exits=%d\n",exits);
}

void milestoneComparisons(Renderer& renderer) {
    for (int landmark=0;landmark<2;++landmark) {
        for (int selection=0;selection<4;++selection) {
            BeginDrawing();
            renderer.drawTitleLandmark(landmark==0 ? TitleLandmark::SecondGate : TitleLandmark::Auditorium);
            Presentation::drawTitle(selection,2.f);
            capture(TextFormat("screens/title-%c-%d.png",'A'+landmark,selection+1));
            EndDrawing();
        }
    }
    constexpr Camera3D cyclistViews[]{
        {{0,1.57f,5},{0,.70f,0},{0,1,0},2.3f,CAMERA_ORTHOGRAPHIC},
        {{5,1.63f,0},{0,.70f,0},{0,1,0},2.3f,CAMERA_ORTHOGRAPHIC},
        {{3.8f,2.6f,4.4f},{0,.72f,0},{0,1,0},2.3f,CAMERA_ORTHOGRAPHIC},
        {{0,6,0},{0,0,0},{0,0,1},2.3f,CAMERA_ORTHOGRAPHIC},
        {{0,5.2f,-3},{0,.35f,.65f},{0,1,0},31.f,CAMERA_PERSPECTIVE}
    };
    constexpr const char* views[]{"front","side","three-quarter","overhead","gameplay"};
    constexpr const char* candidates[]{"baseline","current","A","B","C","B-longer"};
    for (int i=0;i<6;++i) {
        WorldPreview options;
        options.baselineCycling=i==0;
        options.mascot=i==2 ? MascotShape::CompactPebble : i==3 || i==5 ? MascotShape::PlumpOval :
                       i==4 ? MascotShape::RoundMini : MascotShape::Production;
        options.longerBike=i==5;
        for (bool player : {true,false}) {
            Rider rider{0,0,5};
            rider.setTravel(.37f*wheelRadius);
            rider.personality=player ? Personality::Leisure : Personality::Delivery;
            for (int view=0;view<5;++view) {
                BeginDrawing();
                renderer.drawCyclistReview(cyclistViews[view],rider,player,options);
                capture(TextFormat("screens/cyclist-%s-%s-%s.png",candidates[i],player ? "bike" : "ebike",views[view]));
                EndDrawing();
            }
        }
    }
    for (int view : {1,2}) {
        Rider rider{0,0,5};
        for (int frame=0;frame<42;++frame) {
            rider.setTravel(frame*tau*wheelRadius/(42.f*pedalGear));
            BeginDrawing();
            renderer.drawCyclistReview(cyclistViews[view],rider,true,{});
            capture(TextFormat("clips/pedal-%s-%02d.png",views[view],frame));
            EndDrawing();
        }
    }

    constexpr Camera3D architectureViews[]{
        {{3,3.25f,-.4f},{-12.4f,2.45f,0},{0,1,0},22.f,CAMERA_ORTHOGRAPHIC},
        {{5,11,-15},{-13,2.f,0},{0,1,0},23.f,CAMERA_ORTHOGRAPHIC},
        {{-12,31,0},{-12,0,0},{0,0,1},26.f,CAMERA_ORTHOGRAPHIC},
        {{1,6.7f,-14.7f},{-12.4f,2.f,0},{0,1,0},14.f,CAMERA_ORTHOGRAPHIC}
    };
    constexpr const char* architectureLabels[]{"front","oblique","overhead","postcard"};
    for (int candidate=0;candidate<2;++candidate) {
        for (int view=0;view<4;++view) {
            BeginDrawing();
            renderer.drawTeachingReview(architectureViews[view],candidate!=0);
            capture(TextFormat("screens/teaching-%s-%s.png",candidate ? "courtyard" : "baseline",architectureLabels[view]));
            EndDrawing();
        }
        WorldPreview options;
        options.teachingCourtyard=candidate!=0;
        Simulation algebra;
        algebra.startRide(RideMode::Class);
        algebra.player.z=268.f;
        reviewFrame(renderer,algebra,{},-1,false,TextFormat("screens/teaching-%s-approach.png",
                    candidate ? "courtyard" : "baseline"),{},nullptr,options);
        const Camera3D canteenView{{10.7f,8.2f,-24.f},{0,3.1f,4.7f},{0,1,0},24.f,CAMERA_ORTHOGRAPHIC};
        BeginDrawing();
        renderer.drawCanteenReview(canteenView,true,candidate==0);
        capture(TextFormat("screens/canteen-%s-district.png",candidate ? "dense" : "baseline"));
        EndDrawing();
        Simulation lunch;
        lunch.startRide(RideMode::Lunch);
        lunch.player.z=223.f;
        options.baselineScenery=candidate==0;
        reviewFrame(renderer,lunch,{},-1,false,TextFormat("screens/canteen-%s-approach.png",
                    candidate ? "dense" : "baseline"),{},nullptr,options);
    }

    Simulation ride;
    ride.startRide(RideMode::Class);
    isolate(ride);
    for (int i=0;i<151;++i) {
        ride.update(reviewStep,{i>35 && i<70 ? -1 : i>75 && i<110 ? 1 : 0,i>=26 && i<106,false,i>=106});
        if (i%3==0) reviewFrame(renderer,ride,{},-1,false,TextFormat("clips/gameplay-pedal-%03d.png",i));
    }
}

void milestone52Models(Renderer& renderer) {
    constexpr Camera3D riderViews[]{
        {{0,1.58f,5},{0,.73f,0},{0,1,0},2.3f,CAMERA_ORTHOGRAPHIC},
        {{5,1.64f,0},{0,.73f,0},{0,1,0},2.3f,CAMERA_ORTHOGRAPHIC},
        {{3.6f,2.6f,4.4f},{0,.73f,0},{0,1,0},2.3f,CAMERA_ORTHOGRAPHIC},
        {{0,1.58f,-5},{0,.73f,0},{0,1,0},2.3f,CAMERA_ORTHOGRAPHIC},
        {{0,6,0},{0,0,0},{0,0,1},2.3f,CAMERA_ORTHOGRAPHIC},
        {{.25f,5.2f,-3},{0,.35f,.65f},{0,1,0},31.f,CAMERA_PERSPECTIVE}
    };
    constexpr const char* riderAngles[]{"front","side","quarter","rear","top","ride"};
    constexpr Personality actors[]{Personality::Leisure,Personality::Delivery,Personality::Racer,
        Personality::Late,Personality::Distracted,Personality::Leisure,Personality::Social,
        Personality::Controller,Personality::WalkGroup};
    constexpr const char* roles[]{"mochi","delivery","speed","late","distracted","leisure","social","controller","walker"};
    for (int role=0;role<9;++role) {
        Rider rider{0,0,4};
        rider.personality=actors[role];
        rider.state=role==7 ? TrafficState::Waiting : TrafficState::Cruise;
        rider.junctionMotion=JunctionMotion::Turning;
        rider.setTravel(.27f);
        for (int view=0;view<6;++view) {
            BeginDrawing();
            renderer.drawCyclistReview(riderViews[view],rider,role==0,{});
            capture(TextFormat("screens/%s-%s.png",roles[role],riderAngles[view]));
            EndDrawing();
        }
    }
    constexpr Camera3D teachingViews[]{
        {{3,3.25f,0},{-12.4f,2.45f,0},{0,1,0},22.f,CAMERA_ORTHOGRAPHIC},
        {{5,11,-15},{-13,2.f,0},{0,1,0},23.f,CAMERA_ORTHOGRAPHIC},
        {{-12,31,0},{-12,0,0},{0,0,1},26.f,CAMERA_ORTHOGRAPHIC}
    };
    constexpr Camera3D canteenViews[]{
        {{0,4.75f,-31},{0,3.65f,5},{0,1,0},21.f,CAMERA_ORTHOGRAPHIC},
        {{10.7f,9.2f,-24},{0,3.1f,5},{0,1,0},24.f,CAMERA_ORTHOGRAPHIC},
        {{0,33,8},{0,0,8},{0,0,1},43.f,CAMERA_ORTHOGRAPHIC}
    };
    constexpr const char* buildingViews[]{"front","quarter","top"};
    for (int view=0;view<3;++view) {
        BeginDrawing();
        renderer.drawTeachingReview(teachingViews[view],true);
        capture(TextFormat("screens/teaching-%s.png",buildingViews[view]));
        EndDrawing();
        BeginDrawing();
        renderer.drawCanteenReview(canteenViews[view],true);
        capture(TextFormat("screens/canteen-%s.png",buildingViews[view]));
        EndDrawing();
    }
    for (RideMode mode : {RideMode::Class,RideMode::Lunch}) {
        const char* route=mode==RideMode::Class ? "algebra" : "lunch";
        const float junction=mode==RideMode::Lunch ? lunchJunction : firstJunctionPosition(mode,campusJunctions[0]);
        Simulation ride;
        ride.startRide(mode);
        ride.player.z=junction-23.f;
        for (int frame=0;frame<54;++frame) ride.update(reviewStep,{0,true});
        for (float angle : {65.f,60.f,55.f}) {
            float lift=0;
            const Camera3D camera=renderer.reviewRideCamera(ride,angle,JunctionZoom::Combine,true,&lift);
            const Vector2 wheel=arcadeProject({ride.player.x,.33f,-.55f},camera);
            const Vector2 basket=arcadeProject({ride.player.x,.88f,.59f},camera);
            std::printf("%s z %.2f nominal %.0f measured %.2f lift %.2f FOV %.2f wheel/basket span %.1f px\n",
                        route,ride.player.z,angle,elevationOf(camera),lift,camera.fovy,std::abs(wheel.y-basket.y));
            reviewFrame(renderer,ride,{},-1,false,TextFormat("screens/camera-%s-%.0f.png",route,angle),{},&camera);
        }
        const Camera3D priority=renderer.reviewRideCamera(ride,60,JunctionZoom::PullbackPriority,true);
        reviewFrame(renderer,ride,{},-1,false,TextFormat("screens/camera-%s-pullback-priority.png",route),{},&priority);
    }
    BeginDrawing();
    ClearBackground(arcadePaper);
    DrawText("VALIDATED ALGEBRA RANK EXAMPLES",66,65,35,arcadeInk);
    constexpr int totals[]{9500,6800,3500,1600};
    constexpr char expected[]{'S','A','B','C'};
    for (int i=0;i<4;++i) {
        const MissionResult fixture{1000,0,600,totals[i]-1600};
        const char rank=fixture.grade(3,RideMode::Class);
        const int x=190+299*i;
        gradientRank(rank,{float(x),324},144);
        DrawText(TextFormat("%d points",fixture.total()),x-80,474,27,arcadeInk);
        std::printf("Rank fixture %d with 3 hearts: expected %c, observed %c\n",fixture.total(),expected[i],rank);
    }
    capture("screens/validated-rank-fixtures.png");
    EndDrawing();
}

}

int main(int argc,char** argv) {
    if (std::filesystem::exists(reviewSave)) {
        std::fprintf(stderr,"Run visual_review from a fresh evidence workspace; existing save found.\n");
        return 1;
    }
    std::filesystem::create_directories("screens");
    std::filesystem::create_directories("clips");
    const std::string_view task=argc>1 ? argv[1] : "";
    if (task=="--menus" || task=="--unlocked") {
        menuUnlocked=task=="--unlocked";
        if (menuUnlocked) {
            Records example;
            example.update(RideMode::Class,true,42.7f,275.f,6920,'A');
            example.update(RideMode::Lunch,true,55.f,228.f,6980,'S');
            if (!example.save(reviewSave)) return 1;
        }
        const int status=reviewGameMain(1,argv);
        const Records finalRecords=Records::load(reviewSave);
        std::printf("Menu review %d frames. After reset, unlocked %d, scores %d / %d.\n",
                    menuFrame,finalRecords.lunchUnlocked(),finalRecords.missionScores[0],finalRecords.missionScores[1]);
        return status || finalRecords.lunchUnlocked();
    }
    if (argc>2 && std::string_view(argv[2])=="--hidpi") SetConfigFlags(FLAG_WINDOW_HIGHDPI);
    InitWindow(1280,720,"Tsinghua Bike Rush runtime review");
    SetTargetFPS(0);
    std::printf("Logical %dx%d framebuffer %dx%d\n",GetScreenWidth(),GetScreenHeight(),GetRenderWidth(),GetRenderHeight());
    Renderer renderer;
    renderer.prepareCampus();
    int successes=0;
    const bool recordBoth=task=="--rides";
    const bool recordAlgebra=task=="--algebra";
    const bool recordLunch=task=="--lunch";
    const bool extras=task=="--extras";
    const bool benchmark=task=="--benchmark";
    const bool comparisons=task=="--comparisons";
    const bool mechanics=task=="--mechanics";
    const bool approved=task=="--approved-camera";
    const bool m4=task=="--milestone-4";
    const bool models52=task=="--milestone-5.2";
    if (m4) milestoneComparisons(renderer);
    if (models52) milestone52Models(renderer);
    if (task=="--handbook") milestoneHandbook();
    if (comparisons) reviewComparisons(renderer);
    if (mechanics) reviewMechanics(renderer);
    if (approved) approvedCameraReview(renderer);
    if (benchmark) benchmarkReview(renderer);
    const bool supplemental=extras && supplementalReview(renderer);
    if (!recordBoth && !recordAlgebra && !recordLunch && !extras && !benchmark && !comparisons && !mechanics && !approved && !m4 && !models52 && task!="--handbook")
        specialScenes(renderer);
    if (recordBoth || recordAlgebra) successes+=(replay(renderer,RideMode::Class,true)>0);
    if (recordBoth || recordLunch) successes+=(replay(renderer,RideMode::Lunch,true)>0);
    renderer.releaseCampus();
    CloseWindow();
    if (extras) return supplemental ? 0 : 1;
    return successes < (recordBoth ? 2 : recordAlgebra || recordLunch ? 1 : 0) ? 1 : 0;
}
