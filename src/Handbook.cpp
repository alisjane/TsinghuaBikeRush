#include "Handbook.h"

#include "ArcadeUi.h"
#include "Presentation.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr Color bookCover{160,122,191,255};
constexpr Color pageShade{233,220,192,255};
constexpr Color raspberry{218,67,118,255};
constexpr Rectangle picture{658,148,452,248};
constexpr const char* chapter[]{"Ride your bike","Take a break","Beat the clock","Keep your hearts",
                                "Read the riders","Watch the traffic","Pass cleanly","Read the junction"};
constexpr Color tabColors[]{arcadeLilac,{183,200,232,255},arcadeGold,arcadePink,
                            {175,215,230,255},{188,215,139,255},{234,177,203,255},arcadeMint};
constexpr Personality roles[]{Personality::Delivery,Personality::Racer,Personality::Late,
                              Personality::Distracted,Personality::Leisure,Personality::Social};
constexpr const char* names[]{"Delivery","Speed","Late","Distracted","Leisure","Social"};
constexpr const char* advice[]{"Fast diagonal passes and a\ncloud of dust. Give that\ndelivery rider room.",
                                "Let the speed cyclist finish\nthe pass before steering\nacross.",
                                "In a hurry, just like you.\nLook for the extra push\non the pedals.",
                                "See the wobble? They might\ndrift into your lane.",
                                "A steady pace leaves time\nto look for a gap.",
                                "Friends sometimes ride side\nby side. Look around the\npair before passing."};
constexpr const char* trafficNames[]{"Controller","Walkers","Car","Shuttle"};
constexpr const char* trafficAdvice[]{"Watch for the paddle before\nyou approach the crossing.",
                                       "People cross in singles\nand in little groups.",
                                       "Look along the side road\nbefore crossing.",
                                       "Leave room for the long\nwheelbase as it crosses."};

Rectangle bookNav(int index) {
    switch (index) {
    case 0: return {77,644,147,47};
    case 1: return {565,644,150,47};
    default: return {988,644,147,47};
    }
}
Rectangle bookTab(int index) { return {1133,74+65.f*index,78,53}; }
Rectangle lessonChoice(int i, int total) {
    const float width=total==2 ? 186.f : 130.f;
    return {884-total*(width+8)/2+i*(width+8),439,width,44};
}
void note(const char* copy,int x,int y,int size=24,Color color=arcadeInk) {
    DrawText(copy,x,y,size,color);
}

struct Key { const char* label; int code=KEY_NULL; float width=1; };

template <typename Visit>
void visitKeyboard(Visit visit) {
    constexpr Key functions[]{{"Esc",KEY_ESCAPE},{"F1"},{"F2"},{"F3"},{"F4"},{"F5"},{"F6"},
                             {"F7"},{"F8"},{"F9"},{"F10"},{"F11"},{"F12"}};
    constexpr Key digits[]{{"`"},{"1"},{"2"},{"3"},{"4"},{"5"},{"6"},{"7"},{"8"},{"9"},{"0"},{"-"},{"="},{"Del",KEY_NULL,1.6f}};
    constexpr Key top[]{{"Tab",KEY_NULL,1.5f},{"Q"},{"W",KEY_W},{"E",KEY_E},{"R"},{"T"},{"Y"},
                         {"U"},{"I"},{"O"},{"P"},{"["},{"]"},{"\\",KEY_NULL,1.1f}};
    constexpr Key home[]{{"Caps",KEY_NULL,1.74f},{"A",KEY_A},{"S",KEY_S},{"D",KEY_D},{"F"},{"G"},{"H"},
                          {"J"},{"K"},{"L"},{";"},{"'"},{"Enter",KEY_NULL,1.86f}};
    constexpr Key bottom[]{{"Shift",KEY_NULL,2.16f},{"Z"},{"X"},{"C"},{"V"},{"B"},{"N"},{"M"},{","},
                            {"."},{"/"},{"Shift",KEY_NULL,2.44f}};
    constexpr Key modifiers[]{{"Ctrl",KEY_NULL,1.45f},{"Fn"},{"Alt",KEY_NULL,1.2f},{"space",KEY_SPACE,6.1f},
                               {"Alt",KEY_NULL,1.2f},{"Fn"},{"Ctrl",KEY_NULL,1.65f}};
    const auto row = [&](const auto& keys,int y,float unit) {
        float x=135;
        for (const Key& key : keys) {
            visit(Rectangle{x,float(y),key.width*unit-3,25},key,0,0);
            x+=key.width*unit;
        }
    };
    row(functions,313,27);
    row(digits,342,24);
    row(top,371,24);
    row(home,400,24);
    row(bottom,429,24);
    row(modifiers,458,25);
    visit({529,428,27,25},Key{"",KEY_UP},0,-1);
    visit({500,458,27,25},Key{"",KEY_LEFT},-1,0);
    visit({529,458,27,25},Key{"",KEY_DOWN},0,1);
    visit({558,458,27,25},Key{"",KEY_RIGHT},1,0);
}

void physicalKey(Rectangle box,const Key& key,int dx,int dy) {
    const bool mapped=key.code!=KEY_NULL && key.code!=KEY_ESCAPE;
    const bool held=mapped && (IsKeyDown(key.code) || arcadeHeld(box));
    const bool hover=mapped && CheckCollisionPointRec(arcadePointer(),box);
    const Color treatment=key.code==KEY_E ? arcadeMint : key.code==KEY_SPACE ? Color{244,214,198,255} :
                          mapped ? Color{227,233,183,255} : Color{235,226,240,255};
    const Color fill=held ? arcadeGold : hover ? ColorLerp(treatment,WHITE,.24f) : treatment;
    DrawRectangleRounded({box.x,box.y+3,box.width,box.height},.30f,5,Fade(bookCover,.72f));
    DrawRectangleRounded({box.x,box.y+(held ? 2.f : 0.f),box.width,box.height},.30f,5,fill);
    const Vector2 c{box.x+box.width/2,box.y+box.height/2};
    if (dx || dy) {
        const Vector2 tip{c.x+dx*6,c.y+dy*6};
        DrawLineEx({c.x-dx*6,c.y-dy*6},tip,1.7f,arcadeInk);
        for (float side : {-1.f,1.f})
            DrawLineEx(tip,{tip.x-dx*4+dy*side*3,tip.y-dy*4+dx*side*3},1.7f,arcadeInk);
    } else DrawText(key.label,int(c.x-MeasureText(key.label,12)/2),int(c.y-6),12,arcadeInk);
}

void blankDemo(Simulation& demo,RideMode mode=RideMode::Class) {
    demo.startRide(mode);
    for (Rider& r : demo.traffic) {
        r.active=false;
        r.id=7000;
    }
}

void demoRider(Simulation& demo,int slot,Personality type,float x,float z,float speed) {
    Rider& rider=demo.traffic[slot];
    rider=Rider{x,z,speed};
    rider.id=8000+slot;
    rider.homeX=x;
    rider.personality=type;
}
}

void Handbook::open() {
    rider_=traffic_=difficulty_=junctionLesson_=0;
    select(Controls);
}

void Handbook::select(Page next) {
    page_=next;
    focus_=2;
    paused_=false;
    resetExample();
}

void Handbook::resetExample() {
    time_=0;
    hit_={};
    blankDemo(demo_,page_==Junction && junctionLesson_==2 ? RideMode::Lunch : RideMode::Class);
    if (page_==Passes) {
        demoRider(demo_,0,Personality::Leisure,1.72f,4.5f,2.5f);
        demoRider(demo_,1,Personality::Social,-1.02f,8.5f,2.7f);
    } else if (page_==Junction) {
        if (junctionLesson_==0) {
            demo_.player.z=firstJunctionPosition(RideMode::Class,campusJunctions[0])-7;
            demo_.player.speed=0;
        } else if (junctionLesson_==1) {
            demoRider(demo_,0,Personality::Leisure,0,5.7f,2.8f);
            demoRider(demo_,1,Personality::Distracted,-1.55f,7.7f,4.1f);
        } else {
            blankDemo(fastBump_,RideMode::Lunch);
            demo_.player.z=fastBump_.player.z=lunchBumps[0]-1.15f;
            demo_.player.speed=5.f;
            fastBump_.player.speed=10.f;
        }
    }
}

bool Handbook::update(float dt) {
    const bool activate=IsKeyPressed(KEY_ENTER);
    const bool escape=IsKeyPressed(KEY_ESCAPE);
    if (arcadePointerMoved) for (int i=0;i<3;++i)
        if (CheckCollisionPointRec(arcadePointer(),bookNav(i)) && (i!=0 || page_>Controls)) focus_=i;
    if (IsKeyPressed(KEY_TAB) || (page_!=Controls && IsKeyPressed(KEY_DOWN))) {
        do { focus_=(focus_+1)%3; } while (focus_==0 && page_==Controls);
    }
    if ((escape && page_!=Pause) || arcadeClicked(bookNav(1)) || (focus_==1 && activate) ||
        IsKeyPressed(KEY_M)) return true;
    if (page_>Controls && (IsKeyPressed(KEY_LEFT) || arcadeClicked(bookNav(0)) || (activate && focus_==0))) {
        select(Page(page_-1));
        return false;
    }
    if ((page_!=Controls && IsKeyPressed(KEY_RIGHT)) || arcadeClicked(bookNav(2)) || (activate && focus_==2)) {
        if (page_==Junction) return true;
        select(Page(page_+1));
        return false;
    }
    for (int i=0;i<pageCount;++i)
        if (arcadeClicked(bookTab(i))) {
            select(Page(i));
            return false;
        }

    time_+=dt;
    if (page_==Controls) {
        Input input{};
        const auto pressed=[&](int key) {
            bool down=IsKeyDown(key);
            visitKeyboard([&](Rectangle box,const Key& k,int,int) {
                down |= k.code==key && arcadeHeld(box) && CheckCollisionPointRec(arcadePointer(),box);
            });
            return down;
        };
        input.steer=int(pressed(KEY_D)||pressed(KEY_RIGHT))-int(pressed(KEY_A)||pressed(KEY_LEFT));
        input.accelerate=pressed(KEY_W)||pressed(KEY_UP);
        input.brake=pressed(KEY_S)||pressed(KEY_DOWN);
        input.emergencyBrake=pressed(KEY_SPACE);
        input.bell=pressed(KEY_E);
        movement_=input.emergencyBrake ? "Brake to a stop" : input.brake ? "Ease off the speed" :
                  input.bell ? "Ring your bell" : input.steer<0 ? "Steer left" :
                  input.steer>0 ? "Steer right" : "Pedal faster";
        demo_.update(dt,input);
        if (demo_.player.z>120) demo_.player.z=0;
    } else if (page_==Pause) {
        if (escape || arcadeClicked(lessonChoice(0,3))) paused_=!paused_;
        else if (paused_ && (IsKeyPressed(KEY_R) || arcadeClicked(lessonChoice(1,3)))) {
            resetExample();
            paused_=false;
        } else if (paused_ && arcadeClicked(lessonChoice(2,3))) return true;
        if (!paused_) demo_.update(dt,{});
    } else if (page_==Clock) {
        for (int i=0;i<2;++i) if (arcadeClicked(lessonChoice(i,2))) {
            difficulty_=i;
            time_=0;
        }
    } else if (page_==Hearts) {
        if (arcadeClicked(lessonChoice(0,2)) && demo_.result()==RouteResult::Riding) {
            Rider& obstacle=demo_.traffic[demo_.collisions()];
            if (demo_.protection()<=0) demoRider(demo_,demo_.collisions(),Personality::Leisure,0,demo_.player.z+.45f,0);
            else obstacle.active=false;
        }
        if (arcadeClicked(lessonChoice(1,2))) resetExample();
        demo_.update(dt,{0,false,false,true});
        hit_.update(demo_.impact(),dt);
    } else if (page_==Riders) {
        for (int i=0;i<6;++i)
            if (arcadeClicked({128+76.f*i,342,68,79})) { rider_=i; time_=0; }
        if (IsKeyPressed(KEY_A)) rider_=(rider_+5)%6;
        if (IsKeyPressed(KEY_D)) rider_=(rider_+1)%6;
    } else if (page_==Traffic) {
        for (int i=0;i<4;++i)
            if (arcadeClicked({129+115.f*i,337,109,106})) { traffic_=i; time_=0; }
        if (IsKeyPressed(KEY_A)) traffic_=(traffic_+3)%4;
        if (IsKeyPressed(KEY_D)) traffic_=(traffic_+1)%4;
    } else if (page_==Passes) {
        if (time_>5.6f || arcadeClicked({819,507,180,44})) resetExample();
        demo_.update(dt,{});
    } else {
        for (int i=0;i<3;++i) if (arcadeClicked(lessonChoice(i,3))) {
            junctionLesson_=i;
            resetExample();
        }
        if (junctionLesson_==0) demo_.update(dt,{0,false,false,true});
        if (junctionLesson_==1) {
            if (time_>4.6f) resetExample();
            // Run the real bell check while the preview rides toward both cyclists.
            const bool bell=IsKeyDown(KEY_E) || (time_>.15f && time_<.30f);
            demo_.update(dt,{0,false,false,time_>1.25f,bell});
        }
        if (junctionLesson_==2) {
            if (time_>.78f) resetExample();
            demo_.update(dt,{0,false,demo_.player.speed>5.02f,false});
            fastBump_.update(dt,{0,true,false,false});
        }
    }
    return false;
}

void Handbook::drawControls(const Renderer& renderer) const {
    note("Try these keys. You'll get the\nhang of it in no time!",126,212,25);
    DrawRectangleRounded({126,299,469,197},.13f,12,Color{190,174,208,255});
    visitKeyboard([](Rectangle box,const Key& key,int dx,int dy) { physicalKey(box,key,dx,dy); });
    note("WASD / arrows  Move",127,519,17);
    note("Space  Brake",351,519,17);
    note("E  Bell",505,519,17);
    renderer.drawLessonRide(picture,demo_,hit_,0);
    note(movement_,658,437,34);
    note("A little practice makes the\nride feel natural.",658,490,24,arcadeViolet);
}

void Handbook::drawExample(const Renderer& renderer) const {
    switch (page_) {
    case Pause:
        note("Need a moment? Press Esc.\nThe clock and traffic will wait.",126,212,25);
        renderer.drawLessonRide(picture,demo_,hit_,0);
        if (paused_) {
            DrawRectangleRec(picture,Fade(arcadeInk,.33f));
            dimensionalWord("PAUSED",{884,266},38,arcadePaper);
        }
        arcadeButton(lessonChoice(0,3),paused_ ? "Resume" : "Pause",false,UiIcon::None,true,true,"Esc",arcadeLilac);
        arcadeButton(lessonChoice(1,3),"Retry",false,UiIcon::None,paused_,false,"R");
        arcadeButton(lessonChoice(2,3),"Menu",false,UiIcon::None,paused_,false,"M");
        break;
    case Clock: {
        note("Get to class or meet your\nfriends before time runs out.",126,212,25);
        const RideMode mode=difficulty_ ? RideMode::Lunch : RideMode::Class;
        const int start=campusRoute(mode).seconds;
        const int seconds=start-int(std::fmod(time_,6.f));
        Presentation::drawClock({866,245},95,1-float(seconds)/start);
        dimensionalWord(TextFormat("%d:%02d",seconds/60,seconds%60),{866,382},47,arcadeGold);
        arcadeButton(lessonChoice(0,2),"Algebra",difficulty_==0,UiIcon::None,true,true,nullptr,arcadeLilac);
        arcadeButton(lessonChoice(1,2),"Lunch Frenzy",difficulty_==1,UiIcon::None,true,true);
        note(zoneName(campusRoute(mode).destination),683,518,22,arcadeViolet);
        break;
    }
    case Hearts:
        note("A collision costs a heart.\nGive the other riders room.",126,212,25);
        for (int i=0;i<3;++i) {
            const int hearts=3-demo_.collisions();
            const bool breakNow=i==hearts && hit_.event.serial && hit_.elapsed<.58f;
            const float t=std::clamp((hit_.elapsed-.13f)/.45f,0.f,1.f);
            pixelHeart(142+i*133,334,9,i<hearts ? raspberry : Fade(arcadeInk,.27f));
            if (breakNow) pixelHeart(142+i*133,334,9,Fade(raspberry,1-t),t>0,int(25*t),int(21*t));
        }
        note("Three hits end the ride.\nIn Lunch Frenzy, a car or\nshuttle impact ends it at once.",126,449,22);
        renderer.drawLessonRide(picture,demo_,hit_,0);
        arcadeButton(lessonChoice(0,2),"Show a hit",false,UiIcon::None,demo_.result()==RouteResult::Riding,true,nullptr,arcadePink);
        arcadeButton(lessonChoice(1,2),"Restore");
        break;
    case Riders:
        note("Watch how each rider moves.\nTheir habits help you find a gap.",126,212,24);
        for (int i=0;i<6;++i) {
            const Rectangle box{128+76.f*i,342,68,79};
            const bool hover=CheckCollisionPointRec(arcadePointer(),box);
            DrawCircleV({box.x+34,box.y+36},i==rider_ || hover ? 35.f : 30.f,
                        i==rider_ ? arcadeLilac : pageShade);
            renderer.drawGuideActor({box.x,box.y+5,68,62},roles[i],Vehicle::None,0,true);
            note(names[i],int(box.x+(box.width-MeasureText(names[i],13))/2),int(box.y+79),13,
                 i==rider_ ? arcadeViolet : arcadeInk);
        }
        renderer.drawGuideActor({654,135,458,252},roles[rider_],Vehicle::None,time_);
        note(names[rider_],658,406,35);
        note(advice[rider_],658,468,24);
        break;
    case Traffic:
        note("There's more than bicycles\non these campus roads.",126,212,25);
        for (int i=0;i<4;++i) {
            const Rectangle box{129+115.f*i,337,109,106};
            const bool selected=i==traffic_ || CheckCollisionPointRec(arcadePointer(),box);
            const Vehicle vehicle=i==2 ? Vehicle::Car : i==3 ? Vehicle::Shuttle : Vehicle::None;
            const float grow=selected ? 7.f : 0.f;
            renderer.drawGuideActor({box.x-grow/2,box.y-grow/2,box.width+grow,77+grow},
                                    i==0 ? Personality::Controller : Personality::WalkGroup,vehicle,0);
            note(trafficNames[i],int(box.x+(box.width-MeasureText(trafficNames[i],16))/2),423,16,
                 selected ? arcadeViolet : arcadeInk);
            if (i==traffic_) DrawRectangle(int(box.x+15),444,78,3,arcadeViolet);
        }
        renderer.drawGuideActor(picture,traffic_==0 ? Personality::Controller : Personality::WalkGroup,
                                traffic_==2 ? Vehicle::Car : traffic_==3 ? Vehicle::Shuttle : Vehicle::None,time_);
        note(trafficNames[traffic_],658,411,35);
        note(trafficAdvice[traffic_],658,470,24);
        break;
    case Passes:
        note("Leave room when you pass.\nA clean overtake builds your combo.",126,212,24);
        note("Close passes are worth more.\nTouching a rider breaks the combo.",126,361,23,arcadeViolet);
        renderer.drawLessonRide(picture,demo_,hit_,0);
        note(TextFormat("SCORE  %d     x%d",demo_.score().points,std::max(1,demo_.score().combo)),658,418,24);
        if (demo_.score().pulse>.2f)
            note(TextFormat("%s  +%d",demo_.score().feedback,demo_.score().lastAward),658,458,21,arcadeViolet);
        arcadeButton({819,507,180,44},"Replay pass");
        break;
    case Junction:
        note("Read the light and look\nfor a gap. Brake before\na speed bump.",126,212,26);
        note("Ring when you're coming\nup behind someone.",126,390,25,arcadeViolet);
        if (junctionLesson_==2) {
            renderer.drawBumpGuide(612,211,demo_,fastBump_);
            note("18 km/h",693,360,21);
            note("36 km/h",1002,360,21);
        } else {
            renderer.drawLessonRide(picture,demo_,hit_,junctionLesson_==0 ? 1 : 0);
            if (junctionLesson_==0) {
                const Signal phase=demo_.junctionSignal(firstJunctionPosition(RideMode::Class,campusJunctions[0]));
                note(phase==Signal::Go ? "Look for an opening" : phase==Signal::Prepare ? "Traffic is about to cross" :
                     "Wait for a gap",657,398,19,arcadeViolet);
            } else note("Try E when you're close",657,398,19,arcadeViolet);
        }
        arcadeButton(lessonChoice(0,3),"Signal",junctionLesson_==0);
        arcadeButton(lessonChoice(1,3),"Bell",junctionLesson_==1);
        arcadeButton(lessonChoice(2,3),"Bumps",junctionLesson_==2);
        break;
    default: break;
    }
}

void Handbook::draw(const Renderer& renderer) const {
    ClearBackground(bookBlue);
    arcadePattern();
    DrawRectangleRounded({64,65,1105,559},.11f,18,Fade(arcadeInk,.38f));
    DrawRectangleRounded({61,54,1106,562},.11f,18,bookCover);
    for (int i=pageCount-1;i>=0;--i) {
        Rectangle tab=bookTab(i);
        if (i==page_) tab.width+=17;
        DrawRectangleRounded({tab.x,tab.y+4,tab.width,tab.height},.45f,10,Fade(arcadeInk,.27f));
        DrawRectangleRounded(tab,.45f,10,i==page_ ? arcadePaper : tabColors[i]);
        DrawText(TextFormat("%02d",i+1),int(tab.x+35),int(tab.y+15),23,arcadeInk);
    }
    DrawRectangleRounded({75,66,1076,542},.10f,16,Color{212,192,156,255});
    DrawRectangleRounded({75,64,1076,539},.10f,16,pageShade);
    DrawRectangleRounded({75,64,1076,533},.10f,16,arcadePaper);
    DrawRectangleGradientH(607,69,10,522,Fade(pageShade,0),pageShade);
    DrawRectangleGradientH(617,69,14,522,pageShade,Fade(pageShade,0));
    note(chapter[page_],126,141,38);
    if (page_==Controls) drawControls(renderer);
    else drawExample(renderer);
    arcadeButton(bookNav(0),"Back",focus_==0,UiIcon::Back,page_!=Controls);
    arcadeButton(bookNav(1),"Menu",focus_==1,UiIcon::None,true,false,"M");
    arcadeButton(bookNav(2),page_==Junction ? "Done" : "Next",focus_==2,UiIcon::Next,true,true,nullptr,arcadeLilac);
}
