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
const char* const reviewSave = "bike-rush-algebra-v07.txt";

int scriptedKey() {
    if (menuFrame<30) {
        if (menuUnlocked) {
            switch (menuFrame) {
            case 11: return KEY_RIGHT;
            case 15: case 18: return KEY_ENTER;
            case 19: return KEY_ESCAPE;
            case 29: return KEY_M;
            }
        } else {
            switch (menuFrame) {
            case 11: case 14: case 18: return KEY_RIGHT;
            case 12: case 15: case 22: case 23: case 24: case 28: return KEY_ENTER;
            case 17: case 21: case 25: return KEY_ESCAPE;
            case 27: return KEY_DOWN;
            case 29: return KEY_M;
            }
        }
        return KEY_NULL;
    }
    switch (menuFrame) {
    case 30: case 50: case 51: case 54: case 61: case 69: return KEY_DOWN;
    case 31: case 52: case 56: case 63: case 71: case 74: return KEY_ENTER;
    case 36: case 38: case 40: case 42: case 44: case 75: return KEY_RIGHT;
    case 49: case 58: case 65: case 73: return KEY_ESCAPE;
    default: return KEY_NULL;
    }
}
bool scriptedPressed(int key) { return key!=KEY_NULL && key==scriptedKey(); }
bool scriptedDown(int key) { return false; }
bool scriptedMousePressed(int button) {
    return button==MOUSE_BUTTON_LEFT && (menuFrame==7 || menuFrame==67 || (!menuUnlocked && menuFrame==19));
}
bool scriptedMouseReleased(int button) {
    return button==MOUSE_BUTTON_LEFT && (menuFrame==8 || menuFrame==68 || (!menuUnlocked && menuFrame==20));
}
Vector2 scriptedMouse() {
    if (menuFrame>=2 && menuFrame<=8) return {1060,300};
    if ((menuFrame>=19 && menuFrame<=20) || (menuFrame>=67 && menuFrame<=68)) return {640,635};
    return {-20,-20};
}
float scriptedDt() { return 1.f/60; }
bool scriptedClose() { return menuFrame>=77; }

void capture(const char* path) {
    rlDrawRenderBatchActive();
    Image frame = LoadImageFromScreen();
    if (!ExportImage(frame,path)) std::fprintf(stderr,"Capture failed: %s\n",path);
    UnloadImage(frame);
}

void scriptedEnd() {
    const char* shot = nullptr;
    if (!menuUnlocked) {
        switch (menuFrame) {
        case 0: shot="S01-title"; break;
        case 6: shot="S01-hover"; break;
        case 7: shot="S01-pressed"; break;
        case 9: shot="S02-algebra"; break;
        case 13: shot="S03-lunch-locked"; break;
        case 16: shot="S04-algebra"; break;
        case 26: shot="S06-algebra-pause"; break;
        case 28: shot="S06-retry-countdown"; break;
        case 35: shot="S05-page-1"; break;
        case 37: shot="S05-page-2"; break;
        case 39: shot="S05-page-3"; break;
        case 41: shot="S05-page-4"; break;
        case 43: shot="S05-page-5"; break;
        case 45: shot="S05-page-6"; break;
        }
    } else {
        switch (menuFrame) {
        case 13: shot="S02-lunch-unlocked"; break;
        case 16: shot="S04-lunch"; break;
        case 24: shot="S06-lunch-pause"; break;
        }
    }
    if (menuFrame==53) shot=menuUnlocked ? "S07-records" : "S07-empty";
    if (menuFrame==57 && menuUnlocked) shot="S07-reset";
    if (menuFrame==59 && menuUnlocked) shot="S07-cancelled";
    if (menuFrame==76 && menuUnlocked) shot="S03-relocked";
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
#define EndDrawing scriptedEnd
#include "../src/Renderer.cpp"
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
#undef EndDrawing

namespace {
struct Driver {
    float targetX=0, targetSpeed=7.4f;
    bool wait=false;
    float algebraPace=7.7f;
    Input update(const Simulation& ride,int frame,int strategy) {
        if (strategy<3) return {strategy==2 && frame<23 ? -1 : 0,strategy!=0,false,false};
        const bool lunch=ride.mode()==RideMode::Lunch;
        if (frame%8==0) {
            float best=1e6f;
            wait=false;
            const float horizon=strategy==4 ? 2.7f : 1.95f;
            for (float path : {-2.61f,-1.25f,0.f,1.25f,2.61f}) {
                float risk=.18f*std::abs(path-ride.player.x)+.035f*std::abs(path);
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
                    if (lateral && rider.state==TrafficState::Crossing) x-=std::copysign(rider.speed*t,rider.homeX);
                    if (rider.personality==Personality::Distracted) x+=(rider.homeX-rider.x)*-.15f;
                    const float playerX=ride.player.x+std::clamp(path-ride.player.x,-4.5f*t,4.5f*t);
                    const float clearance=std::abs(x-playerX);
                    if (clearance<1.2f) risk+=(1.2f-clearance)*(horizon+1-t)*2.8f;
                }
                if (risk<best) { best=risk; targetX=path; }
            }
            wait=best>3.2f && ride.player.speed>4.9f;
            targetSpeed=best>1.55f ? 4.4f : lunch ? 7.50f : strategy==4 ? algebraPace : 7.35f;
        }
        const float z=ride.player.z;
        const float junction=firstJunctionPosition(ride.mode(),campusJunctions[0])-z;
        if (!lunch && strategy==4 && junction<11 && junction>4 &&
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
                 float arrival,bool results,const char* path=nullptr,RecordUpdate record={}) {
    const std::string destination = path ? path : "";
    BeginDrawing();
    renderer.draw3D(ride,ride.cameraX(),ride.elapsed()+ride.rescueTime(),.4f,impact,arrival);
    renderer.drawHud(ride,impact,record,false,arrival,.8f,results);
    renderer.drawTrafficCalls(ride,.4f,false);
    if (path) capture(destination.c_str());
    EndDrawing();
}

void recordSamples(const char* key,std::vector<double>& frames) {
    if (frames.empty()) return;
    std::sort(frames.begin(),frames.end());
    std::printf("%s %zu frames median %.2f ms p95 %.2f ms\n",key,frames.size(),
                frames[frames.size()/2],frames[frames.size()*95/100]);
}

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
        const bool inspect=strategy==4;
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
    driver.algebraPace=7.12f;
    for (int frame=0;ride.result()==RouteResult::Riding;++frame)
        ride.update(reviewStep,driver.update(ride,frame,4));
    const MissionResult score=ride.missionResult();
    const bool perfect=ride.result()==RouteResult::Arrived && ride.collisions()==0;
    if (perfect) {
        Records records;
        auto record=records.update(RideMode::Class,true,ride.elapsed(),ride.player.z,score.total(),score.grade(3));
        reviewFrame(renderer,ride,{},3,true,"screens/S08b-algebra-perfect.png",record);
        Records priorRide;
        priorRide.update(RideMode::Class,true,ride.elapsed()+1.f,275.f,score.total()+250,'A');
        const auto faster=priorRide.update(RideMode::Class,true,ride.elapsed(),ride.player.z,
                                           score.total(),score.grade(3));
        if (faster.bestTime && !faster.highScore)
            reviewFrame(renderer,ride,{},3,true,"screens/S08b-time-only.png",faster);
    }
    std::printf("Algebra clean supplemental ride: %d hits, %.2f s, score %d\n",
                ride.collisions(),ride.elapsed(),score.total());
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
    return perfect;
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
    if (benchmark) benchmarkReview(renderer);
    const bool supplemental=extras && supplementalReview(renderer);
    if (!recordBoth && !recordAlgebra && !recordLunch && !extras && !benchmark) specialScenes(renderer);
    if (recordBoth || recordAlgebra) successes+=replay(renderer,RideMode::Class,true);
    if (recordBoth || recordLunch) successes+=replay(renderer,RideMode::Lunch,true);
    renderer.releaseCampus();
    CloseWindow();
    if (extras) return supplemental ? 0 : 1;
    return successes < (recordBoth ? 2 : recordAlgebra || recordLunch ? 1 : 0) ? 1 : 0;
}
