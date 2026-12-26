// Presents eight illustrated lessons and runs an isolated simulation for the scoring example.
#include "Handbook.h"

#include "ArcadeUi.h"
#include "Presentation.h"
#include "RiderArt.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace {
constexpr Color bookCover{160,122,191,255};
constexpr Color pageShade{233,220,192,255};
constexpr Color roadTint{213,224,221,255};
constexpr Color plum=mochiLavender;
constexpr Color amber{225,150,70,255};
constexpr Color red{195,73,100,255};
constexpr float bookPi=3.14159265f;
constexpr const char* chapter[]{"Ride your bike","Take a break","Beat the clock","Keep your hearts",
                                "Read the riders","Read the traffic","Earn your score","Master the junctions"};
constexpr Color tabColors[]{arcadeLilac,{183,200,232,255},arcadeGold,arcadePink,
                            {175,215,230,255},{188,215,139,255},{234,177,203,255},arcadeMint};
constexpr Personality roles[]{Personality::Delivery,Personality::Racer,Personality::Late,
                              Personality::Distracted,Personality::Leisure,Personality::Social};
constexpr const char* names[]{"Delivery","Speed","Late","Distracted","Leisure","Social"};
constexpr const char* advice[]{"Fast diagonal passes and dust.\nGive their e-bike room.",
                                "Let the speed cyclist finish\nthe pass before steering\nacross.",
                                "In a hurry, just like you.\nLook for the extra push\non the pedals.",
                                "See the wobble? They might\ndrift into your lane.",
                                "A steady pace leaves time\nto look for a gap.",
                                "Friends sometimes ride side\nby side. Look around the\npair before passing."};
constexpr const char* trafficNames[]{"Controller","Walkers","Red car","Shuttle"};
constexpr const char* trafficAdvice[]{"Watch the paddle. Stop when it's\nred and move when the road is clear.",
                                       "Walkers cross at the zebra.\nLeave room for the whole group.",
                                       "Look along the side road\nbefore crossing.",
                                       "Wait for the rear of the shuttle\nto clear your path."};

Rectangle bookNav(int index) {
    switch (index) {
    case 0: return {77,644,170,47};
    case 1: return {555,644,170,47};
    default: return {965,644,170,47};
    }
}
Rectangle bookTab(int index) { return {1133,74+65.f*index,78,53}; }
void note(const char* copy,int x,int y,Color color=arcadeInk) {
    arcadeBody(copy,x,y,color);
}

struct Key { const char* label; int code=KEY_NULL; float width=1; };
struct Action { const char* label; int key, alternative=KEY_NULL; };
constexpr Action actions[]{
    {"A / Left   Steer left",KEY_A,KEY_LEFT}, {"D / Right   Steer right",KEY_D,KEY_RIGHT},
    {"W / Up   Accelerate",KEY_W,KEY_UP}, {"S / Down   Ease off",KEY_S,KEY_DOWN},
    {"Space   Stop",KEY_SPACE}, {"E   Bell",KEY_E}, {"Esc   Pause",KEY_ESCAPE}
};

void physicalKey(Rectangle box,const Key& key,int dx,int dy,const Action& action);

void drawKeyboardRow(const Key* keys,int count,int y,float unit,const Action& action) {
    float x=135;
    for (int i=0;i<count;++i) {
        const Key& key=keys[i];
        physicalKey({x,float(y),key.width*unit-3,25},key,0,0,action);
        x+=key.width*unit;
    }
}

void drawKeyboard(const Action& action) {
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
    drawKeyboardRow(functions,std::size(functions),313,27,action);
    drawKeyboardRow(digits,std::size(digits),342,24,action);
    drawKeyboardRow(top,std::size(top),371,24,action);
    drawKeyboardRow(home,std::size(home),400,24,action);
    drawKeyboardRow(bottom,std::size(bottom),429,24,action);
    drawKeyboardRow(modifiers,std::size(modifiers),458,25,action);
    physicalKey({529,428,27,25},Key{"",KEY_UP},0,-1,action);
    physicalKey({500,458,27,25},Key{"",KEY_LEFT},-1,0,action);
    physicalKey({529,458,27,25},Key{"",KEY_DOWN},0,1,action);
    physicalKey({558,458,27,25},Key{"",KEY_RIGHT},1,0,action);
}

void physicalKey(Rectangle box,const Key& key,int dx,int dy,const Action& action) {
    const bool mapped=key.code!=KEY_NULL;
    const bool held=mapped && (key.code==action.key || key.code==action.alternative);
    const Color treatment=key.code==KEY_E ? arcadeMint : key.code==KEY_SPACE ? Color{244,214,198,255} :
                          mapped ? Color{227,233,183,255} : Color{235,226,240,255};
    const Color fill=held ? arcadeGold : treatment;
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

void centered(const char* copy,float x,float y,int size,Color tone=arcadeInk) {
    DrawText(copy,int(x-MeasureText(copy,size)/2.f),int(y),size,tone);
}

float smooth(float value) {
    const float t=std::clamp(value,0.f,1.f);
    return t*t*(3-2*t);
}

void street(float y,float travel) {
    DrawRectangleRounded({660,y-32,445,68},.88f,14,roadTint);
    for (int i=0;i<7;++i) {
        const float x=690+i*61-std::fmod(travel,61.f);
        DrawRectangleRounded({std::max(678.f,x),y+19,22,3},1,5,arcadePaper);
    }
}

void drawnHead(Vector2 at,float radius,Color body,int role) {
    DrawEllipse(at.x,at.y,radius*bunWidth,radius,body);
    if (role==0 || role==6) {
        const Color hat = role==6 ? controllerCap : arcadeGold;
        DrawEllipse(at.x-2,at.y-radius*.85f,radius*.83f,radius*.33f,hat);
    }
    DrawCircleV({at.x+radius*.12f,at.y+radius*.01f},radius*.105f,riderEyes);
    DrawCircleV({at.x+radius*.59f,at.y+radius*.06f},radius*.105f,riderEyes);
}

void drawnRider(Vector2 at,float size,Color body,float phase,float tilt=0,int role=-1) {
    rlPushMatrix();
    rlTranslatef(at.x,at.y,0);
    rlRotatef(tilt,0,0,1);
    rlScalef(size,size,1);
    DrawEllipse(0,15,44,5,Fade(arcadeInk,.12f));
    const bool scooter=role==0;
    const Color frame=ColorLerp(body,arcadeInk,.30f);
    if (scooter) {
        for (float x : {-26.f,26.f}) {
            DrawCircleV({x,2},12,arcadeInk);
            DrawCircleV({x,2},6,arcadePaper);
        }
        DrawEllipse(-23,-4,16,9,scooterPaint);
        DrawRectangleRounded({-17,-7,34,8},.65f,6,arcadeInk);
        DrawLineEx({19,-3},{18,-21},10,scooterPaint);
        DrawLineEx({18,-17},{14,-29},3,arcadeInk);
        DrawRectangleRounded({-43,-34,17,18},.24f,5,scooterPaint);
        DrawRectangle(-43,-32,17,3,arcadeGold);
        DrawEllipse(-3,-8,5,3,body);
        DrawEllipse(7,-8,5,3,body);
    } else arcadeBicycle({0,0},25,frame);
    for (float x : {-25.f,25.f}) {
        const Vector2 hub{x,0};
        for (int i=0;i<3;++i) {
            const float angle=phase+i*2.0944f;
            const float radius=scooter ? 4.f : 11.f;
            DrawLineEx(hub,{x+radius*std::cos(angle),radius*std::sin(angle)},.9f,Fade(arcadeInk,.48f));
        }
    }
    if (!scooter) for (float offset : {0.f,bookPi}) {
        const float turn=phase*pedalGear+offset;
        const Vector2 pedal{-5+5*std::cos(turn),2+5*std::sin(turn)};
        DrawLineEx({-5,2},pedal,2,arcadeInk);
        DrawEllipse(pedal.x,pedal.y-2,5,3,body);
    }
    if (role==2) DrawEllipse(-29,-29,9,12,arcadeMint);
    const float shift=role==1 ? 7.f : 0.f;
    drawnHead({-9+shift,-33},20,body,role);
    DrawEllipse(11,-23,9,4,body);
    if (role==3) DrawRectangleRounded({15,-31,8,12},.3f,6,arcadeViolet);
    if (!scooter) DrawRectangleRounded({22,-26,16,11},.26f,6,{211,169,116,255});
    rlPopMatrix();
}

void drawnPerson(float x,float y,Color body,bool paddle,float time) {
    const float step=std::sin(time*8.f)*5;
    DrawEllipse(int(x),int(y+3),16,4,Fade(arcadeInk,.14f));
    DrawEllipse(int(x-7+step),int(y),6,4,body);
    DrawEllipse(int(x+7-step),int(y),6,4,body);
    drawnHead({x,y-18},17,body,paddle ? 6 : -1);
    if (paddle) {
        DrawEllipse(x,y-13,18,4,arcadeGold);
        const bool stop=std::fmod(time,4.f)<2.f;
        const float top=y+(stop ? -43.f : -11.f);
        DrawLineEx({x+15,y-15},{x+24,top},3,arcadeInk);
        DrawCircleV({x+24,top},8,stop ? red : Color{81,150,118,255});
        DrawLineEx({x+20,top},{x+28,top},2.1f,arcadePaper);
    }
}

void drawnMotor(float x,float y,bool shuttle) {
    const float half=shuttle ? 58 : 37;
    const float top=y-(shuttle ? 45 : 27);
    DrawEllipse(int(x),int(y+4),half,5,Fade(arcadeInk,.15f));
    DrawRectangleRounded({x-half,top,2*half,y-top},.30f,10,shuttle ? shuttlePaint : carPaint);
    for (int i=0;i<(shuttle ? 4 : 2);++i)
        DrawRectangleRounded({x-half+9+i*22,top+5,17,shuttle ? 18.f : 10.f},.25f,6,roadTint);
    for (float side : {-1.f,1.f}) {
        DrawCircleV({x+side*(half-16),y},8,arcadeInk);
        DrawCircleV({x+side*(half-16),y},3,arcadePaper);
    }
}

void rings(Vector2 at,float t) {
    const float age=std::clamp(t,0.f,1.f);
    if (age==0 || age==1) return;
    DrawRing(at,13+age*23,15+age*23,275,420,20,Fade(arcadeViolet,1-age));
    DrawRing(at,21+age*23,23+age*23,275,420,20,Fade(arcadeViolet,1-age));
}

Rectangle exampleChoice(int index,int count) {
    if (count==6) return {126+154.f*(index%3),228+145.f*(index/3),128,117};
    return {126+214.f*(index%2),426+59.f*(index/2),188,42};
}

void riderChoices(int active) {
    for (int i=0;i<6;++i) {
        const Rectangle box=exampleChoice(i,6);
        const Vector2 center{box.x+box.width/2,box.y+50};
        const bool held=arcadeHeld(box)&&CheckCollisionPointRec(arcadePointer(),box);
        const bool hover=IsWindowFocused() && CheckCollisionPointRec(arcadePointer(),box);
        const float radius=45.f+5.f*arcadeFocusAmount(box,i==active||hover);
        DrawCircleV(center,radius,i==active||hover ? arcadeViolet : pageShade);
        DrawCircleV(center,radius-2,held ? arcadeViolet : ColorLerp(arcadePaper,trafficColor(roles[i]),.19f));
        if (held) DrawRing(center,radius-5,radius-3,0,360,36,arcadePaper);
        drawnHead({center.x,center.y+3},25,trafficColor(roles[i]),i);
        arcadeBodyCentered(names[i],center.x,int(box.y+106),arcadeInk);
    }
}

// Place a known leader so the scoring lesson exercises the same pass rule as a live ride.
void stagedPass(Simulation& demo,int slot,float x,float z) {
    Rider& rider=demo.traffic[slot];
    rider={};
    rider.x=x;
    rider.z=z;
    rider.speed=2.4f;
    rider.id=8000+slot;
    rider.homeX=x;
    rider.personality=Personality::Leisure;
}

constexpr float lessonLengths[]{8.4f,5.8f,14.f,7.4f,5.4f,5.f,5.6f,13.f};
constexpr Color riderColors[]{trafficColor(roles[0]),trafficColor(roles[1]),trafficColor(roles[2]),
                             trafficColor(roles[3]),trafficColor(roles[4]),trafficColor(roles[5])};
}

void Handbook::open() {
    example_=0;
    select(Controls);
}

void Handbook::select(Page next) {
    arcadeCancelPress();
    page_=next;
    focus_=2;
    example_=0;
    resetExample();
}

void Handbook::resetExample() {
    time_=0;
    if (page_!=Passes) return;
    passDemo_.startRide(RideMode::Class);
    for (Rider& rider : passDemo_.traffic) {
        rider.active=false;
        rider.id=7000;
    }
    stagedPass(passDemo_,0,1.74f,3.3f);
    stagedPass(passDemo_,1,-.94f,8.1f);
}

// Page navigation uses the handbook focus. Lesson keys never drive the current mission.
bool Handbook::update(float dt) {
    const bool enter=arcadeKeyCommitted;
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_M) || arcadeClicked(bookNav(1)) ||
        (enter && focus_==1)) return true;
    if (arcadePointerMoved) {
        for (int i=page_==Controls ? 1 : 0;i<3;++i)
            if (i!=focus_ && CheckCollisionPointRec(arcadePointer(),bookNav(i))) {
                if (arcadePressedKey != KEY_NULL) arcadeCancelPress();
                focus_=i;
            }
    }
    if (IsKeyPressed(KEY_TAB)) {
        focus_=(focus_+1)%3;
        if (page_==Controls && focus_==0) focus_=1;
        arcadeCancelPress();
    }
    if (page_>Controls && (IsKeyPressed(KEY_Q) || arcadeClicked(bookNav(0)) || (arcadeKeyCommitted && focus_==0))) {
        select(Page(page_-1));
        return false;
    }
    const bool next=arcadeClicked(bookNav(2)) || (arcadeKeyCommitted && focus_==2);
    if (page_==Junction && next) return true;
    if (page_<Junction && (IsKeyPressed(KEY_E) || next)) {
        select(Page(page_+1));
        return false;
    }
    for (int i=0;i<pageCount;++i) {
        if (arcadeClicked(bookTab(i))) {
            select(Page(i));
            return false;
        }
    }
    const int count=page_==Riders ? 6 : page_==Traffic ? 4 : 0;
    if (count) {
        const int delta=int(IsKeyPressed(KEY_RIGHT))-int(IsKeyPressed(KEY_LEFT));
        int picked=(example_+count+delta)%count;
        for (int i=0;i<count;++i)
            if (arcadeClicked(exampleChoice(i,count))) picked=i;
        if (picked!=example_) {
            example_=picked;
            time_=0;
            return false;
        }
    }
    time_+=dt;
    if (time_>=lessonLengths[page_]) resetExample();
    if (page_==Passes && time_<4.8f) passDemo_.update(dt,{});
    return false;
}

// The illustrated keycaps use the same alternative bindings as the ride controls.
void Handbook::drawControls() const {
    note("Make room before passing.",126,219);
    DrawRectangleRounded({126,299,469,197},.13f,12,{218,201,232,255});
    constexpr int count=sizeof(actions)/sizeof(actions[0]);
    const int move=std::min(count-1,int(time_/1.2f));
    drawKeyboard(actions[move]);
    for (int i=0;i<count;++i) {
        const int x=126+i%2*234, y=499+(i/2)*23;
        if (i==move) DrawRectangleRounded({x-4.f,y-1.f,221,22},.45f,8,arcadeGold);
        note(actions[i].label,x,y);
    }
    const float progress=std::clamp(time_/1.2f-move,0.f,1.f);
    const float sway=std::sin(progress*bookPi);
    if (move==4) {
        centered("BRAKE",884,186,31);
        DrawRectangleRounded({660,245,445,185},.16f,14,roadTint);
        const Vector2 pivot{790,328};
        const float squeeze=smooth(progress*3.0f);
        const Vector2 lever{993,299+squeeze*53};
        DrawLineEx({755,362},{1013,362},24,Color{113,150,147,255});
        DrawRectangleRounded({749,339,90,47},.30f,12,Color{95,127,136,255});
        DrawLineEx(pivot,lever,14,arcadeInk);
        DrawCircleV(lever,8,arcadeInk);
        DrawEllipse(933,343+squeeze*21,35,32,plum);
        DrawEllipse(913,323+squeeze*30,17,14,plum);
        DrawCircleV(pivot,10,arcadeViolet);
        const int speed=int(std::round(24.f*std::max(0.f,1-progress*3.f)));
        centered(TextFormat("%d km/h",speed),884,458,40);
        arcadeBodyCentered("Hold Space to stay stopped.",884,520);
        return;
    }
    const float x=857+(move==2 ? 108*progress : move==3 ? 26*smooth(progress) : 28*progress);
    const float lane=move==0 ? -20*sway : move==1 ? 20*sway : 0;
    const float tilt=move==0 ? -12*sway : move==1 ? 12*sway : 0;
    street(325,move==6 ? 0 : time_*(move==2 ? 160 : 65));
    if (move==2) for (int i=0;i<3;++i)
        DrawLineEx({x-95.f-i*7.f,267+i*15.f},{x-69.f,267+i*15.f},2,Fade(arcadeViolet,progress*.55f));
    drawnRider({x,324+lane},2.1f,plum,move==6 ? 0 : progress*(move==2 ? 17 : move==3 ? 3 : 8),tilt);
    if (move==5) rings({910,252},progress);
    constexpr const char* labels[]{"STEER LEFT","STEER RIGHT","ACCELERATE","EASE OFF","BRAKE","BELL","PAUSE"};
    centered(labels[move],884,401,29);
}

namespace {
void drawPauseLesson(float t) {
    note("Press Esc during a ride to pause.\nResume when you're ready.",126,212);
    note("Esc   Resume the same ride\nR      Retry from the starting line\nM      Return to the main menu",126,355);
    const bool stopped=t>=1.6f && t<3.9f;
    const float moving=t-std::clamp(t-1.6f,0.f,2.3f);
    street(312,moving*78);
    drawnRider({716+moving*86,307},1.53f,plum,moving*10);
    centered(TextFormat("0:%02d",55-int(moving)),884,149,34);
    if (stopped) {
        DrawRectangleRounded({659,197,446,183},.14f,12,Fade(arcadeInk,.24f));
        centered("PAUSED",884,217,22,arcadePaper);
        constexpr const char* actions[]{"Resume","Retry","Main Menu"};
        for (int i=0;i<3;++i) {
            const Rectangle button{819,245+i*36.f,130,29};
            arcadeAngled(button,5,i==0 ? arcadeViolet : arcadePaper);
            if (i==0) arcadeAngled({button.x+2,button.y+2,button.width-4,button.height-4},5,arcadePaper);
            arcadeBodyCentered(actions[i],884,int(button.y+4));
        }
    }
    arcadeBodyCentered(stopped ? "Traffic and the clock stop" : t>=3.9f ? "Resume" : "Riding",884,431);
}

void drawClockLesson(float t) {
    note("Reach your destination before\nthe timer runs out.",126,212);
    note(TextFormat("Late for Linear Algebra    %d seconds",campusRoute(RideMode::Class).seconds),126,349);
    note(TextFormat("Lunch Frenzy                  %d seconds",campusRoute(RideMode::Lunch).seconds),126,393);
    note("The example clock runs faster.",126,516,arcadeViolet);
    const bool lunch=t>=7;
    const float beat=std::fmod(t,7.f);
    const int limit=campusRoute(lunch ? RideMode::Lunch : RideMode::Class).seconds;
    const int remaining=beat<1.4f ? limit-int(beat*3) :
                        beat<2.5f ? 30-int((beat-1.4f)*17) :
                        beat<4.3f ? 10-int((beat-2.5f)*3.8f) :
                        beat<5.8f ? std::max(1,3-int((beat-4.3f)*2)) : 0;
    const Color tone=remaining>10 ? arcadeViolet : remaining>3 ? amber : red;
    const float pulse=remaining>10 || remaining==0 ? 0 : 5*std::sin(beat*13);
    centered(lunch ? "Lunch Frenzy" : "Late for Linear Algebra",884,147,23);
    DrawCircleV({884,282},94+pulse,Fade(tone,.15f));
    Presentation::drawClock({884,282},79,1-float(remaining)/limit);
    centered(TextFormat("%d:%02d",remaining/60,remaining%60),884,388,48,tone);
    if (!remaining) centered("Time's up  /  Ride failed",884,458,25,red);
    else if (remaining<=10) centered(remaining<=3 ? "Final seconds!" : "Running out of time",884,458,23,tone);
}

void drawHeartsLesson(float t) {
    note("A collision costs a heart.\nThree hits end the ride.",126,212);
    note("In Lunch Frenzy, a car or shuttle\nimpact ends the ride immediately.",126,373);
    constexpr float impacts[]{1.2f,3.35f,5.2f};
    int hearts=3;
    for (float impact : impacts) if (t>=impact) --hearts;
    const float age=hearts<3 ? t-impacts[2-hearts] : -1;
    const float recoil=1-smooth(age/.62f);
    for (int i=0;i<3;++i) arcadeHeart(740+i*119,180,7,i<hearts,i==hearts ? age : -1.f);
    street(363,t*58);
    const float wobble=hearts<3 ? 8*std::sin(age*23)*recoil : 0;
    drawnRider({832-(hearts<3 ? 23*recoil : 0),357},1.58f,plum,t*9,
               hearts==0 ? -57*smooth(age/.46f) : -16*recoil+wobble);
    // Bring the other bike into contact only around one of the three authored hits.
    const float approach=hearts>0 ? 1-smooth((impacts[3-hearts]-t)/.75f) : 0;
    const float depart=age>=0 ? 1-smooth(age/.42f) : 0;
    const float closeness=std::max(approach,depart);
    drawnRider({1015-78*closeness,345+12*closeness},1.12f,riderColors[4],t*7);
    if (age>=0 && age<.32f) {
        DrawRing({866,317},23+age*50,28+age*50,0,360,18,Fade(red,1-age/.32f));
        centered("Ouch!",935,258,29,red);
    }
    if (age>=.12f && age<.83f) for (int i=0;i<3;++i) {
        const float angle=age*13+i*2.0944f;
        const Vector2 at{818+47*std::cos(angle),253+14*std::sin(angle)};
        DrawPoly(at,4,9*recoil,0,arcadeGold);
        DrawPoly(at,4,6*recoil,45,arcadeGold);
    }
    centered(hearts==0 ? "Ride failed" : age>=.32f && age<1.5f ? "Recovering" : "Keep some space",
             884,441,27,hearts==0 ? red : arcadeInk);
}

void drawRidersLesson(float t, int example) {
    riderChoices(example);
    note("Left / Right   Choose a rider",126,553,arcadeViolet);
    DrawText(names[example],656,153,36,arcadeInk);
    note(advice[example],656,201);
    constexpr Rectangle scene{648,304,457,205};
    DrawRectangleRounded(scene,.16f,14,Color{205,221,179,255});
    DrawRectangleRounded({scene.x+2,scene.y+24,scene.width-4,163},.09f,12,roadTint);
    for (int dash=0;dash<7;++dash)
        DrawRectangle(int(scene.x)+12+dash*64,410,32,3,arcadePaper);

    // With the basket, scooter box, hats, shadow and up to 12 degrees of tilt,
    // a rider at this scale fits within 60 px sideways and 72 px above its wheel hub.
    constexpr float riderScale = 1.05f;
    const float passingLane = scene.y + 74;
    const float nearLane = scene.y + 169;
    const float startX = scene.x + 71;
    const float endX = scene.x + scene.width - 64;
    const float progress=smooth(t/5.4f);
    if (example<=2) {
        const float lead=startX+132+58*progress;
        // Change lanes while the bicycles are still apart. Merge after the pass is complete.
        const float changeLane=smooth((t-.25f)/.75f);
        const float mergeBack=smooth((t-4.25f)/.75f);
        const float x=startX+(endX-startX)*smooth((t-1.f)/3.25f);
        const float y=nearLane+(passingLane-nearLane)*(changeLane-mergeBack);
        drawnRider({lead,nearLane},riderScale,riderColors[4],t*8,0,4);
        if (example==0 && t<4.2f) {
            const float dustAlpha=smooth((x-scene.x-97)/25);
            for (int i=0;i<4;++i)
                DrawCircleV({x-50-i*11.f,y-11+i%2*6.f},8-i,Fade(arcadePaper,dustAlpha*(.70f-i*.14f)));
            for (int i=0;i<3;++i)
                DrawLineEx({x-92+i*8.f,y-31+i*11.f},{x-53,y-31+i*11.f},2,Fade(arcadeGold,.75f*dustAlpha));
        }
        drawnRider({x,y},riderScale,riderColors[example],t*17,example==1 ? -5 : 0,example);
        return;
    }
    if (example==5) {
        const float x=startX+10+(endX-startX-10)*progress;
        const float drift=4.f*std::sin(t*1.7f);
        drawnRider({x-18,passingLane+drift},riderScale,riderColors[example],t*8,0,example);
        drawnRider({x,nearLane+drift},riderScale,riderColors[example],t*8,0,example);
        return;
    }
    const float x=startX+(endX-startX)*progress;
    const float wobble=t*2.2f-.9f;
    const float drift=example==3 ? 24.f*std::sin(wobble) : 0;
    const float tilt=example==3 ? 12.f*std::cos(wobble) : 0;
    drawnRider({x,438+drift},riderScale,riderColors[example],t*8,tilt,example);
}

void drawTrafficLesson(float t, int example) {
    note(trafficAdvice[example],126,238);
    note("Left / Right   Choose an example",126,553,arcadeViolet);
    DrawRectangleRounded({650,244,455,243},.14f,14,Color{205,221,179,255});
    DrawRectangle(650,324,455,79,roadTint);
    for (int i=0;i<6;++i) DrawRectangle(669+i*72,364,29,3,arcadePaper);
    DrawRectangle(835,244,114,80,pageShade);
    DrawRectangle(835,403,114,84,pageShade);
    for (int i=0;i<6;++i) DrawRectangle(841,326+i*13,102,6,arcadePaper);
    const float x=715+322*smooth((t-.45f)/3.9f);
    if (example==0) {
        drawnPerson(907,312,trafficColor(Personality::Controller),true,t);
        drawnRider({t<2 ? 771.f : 771+246*smooth((t-2)/2.1f),387},1.10f,plum,t<2 ? 0 : t*9);
        arcadeBodyCentered(t<2 ? "Stop at the paddle" : "Proceed when clear",884,515);
    } else if (example==1) {
        for (int i=0;i<3;++i) {
            const float walking=smooth((t-.55f-i*.23f)/2.9f);
            drawnPerson(851+i*41.f,295+151*walking,i==1 ? trafficColor(Personality::Pedestrian) :
                       trafficColor(Personality::WalkGroup),false,walking*4);
        }
        arcadeBodyCentered("Leave the crossing clear",884,515);
    } else {
        drawnMotor(x,389,example==3);
        arcadeBodyCentered(example==3 ? "Wait for the whole shuttle" : "Check the side road",884,515);
    }
    centered(trafficNames[example],884,169,34);
    for (int i=0;i<4;++i)
        arcadeButton(exampleChoice(i,4),trafficNames[i],i==example,UiIcon::None,true,i==example,nullptr,arcadeLilac);
}

// Read the real simulation awards to demonstrate pass and combo rules.
void drawPassesLesson(float t, const Simulation& demo) {
    note("A clean overtake builds your combo.\nClose passes earn more points.",126,213);
    note("A collision resets the combo.",126,366);
    DrawRectangleRounded({660,218,445,214},.22f,12,roadTint);
    for (float y : {277.f,351.f})
        for (int i=0;i<7;++i) {
            const float x=691+i*58-std::fmod(t*66,58.f);
            DrawRectangle(int(std::max(669.f,x)),int(y),22,3,arcadePaper);
        }
    const float playerX=735+54*t;
    drawnRider({playerX,401},1.05f,plum,t*10);
    for (int i=0;i<2;++i) {
        const Rider& rider=demo.traffic[i];
        const float x=playerX+(rider.z-demo.player.z)*25;
        if (x>=702 && x<=1060) drawnRider({x,324-i*69.f},.94f,riderColors[4],t*6);
    }
    const auto score=demo.score();
    arcadeFloatingBox({726,144,318,52},arcadeInk,.45f);
    centered(TextFormat("Score %d    x%d",score.points,std::max(1,score.combo)),885,156,28,arcadeGold);
    if (score.pulse>.25f)
        centered(TextFormat("+%d   %s",score.lastAward,score.feedback),883,451,24,arcadeViolet);
}

void drawJunctionLesson(float t) {
    note("Read the signal and check both ways.\nWait until the entire lane is clear.",126,212);
    note("Ease off before speed bumps.\nRing behind a slower rider when\nthere is room for them to yield.",126,383);
    constexpr float redEnd=4.7f, greenEnd=10.5f;
    const bool stop=t<redEnd, green=t>=redEnd&&t<greenEnd;
    DrawRectangleRounded({652,157,454,344},.13f,12,Color{203,219,178,255});
    DrawRectangle(652,277,454,105,roadTint);
    DrawRectangle(823,157,120,344,roadTint);
    for (float x : {660.f,719.f,778.f,957.f,1015.f,1070.f}) DrawRectangle(x,328,29,3,arcadePaper);
    for (float y : {173.f,217.f,413.f,455.f}) DrawRectangle(883,y,3,25,arcadePaper);
    for (int stripe=0;stripe<7;++stripe) {
        DrawRectangle(826+stripe*16,388,8,21,arcadePaper);
        DrawRectangle(954,281+stripe*14,21,7,arcadePaper);
    }
    const float carX=682+373*smooth(t/3.84f);
    if (t<4.15f) {
        DrawRectangleRounded({carX-33,300,66,26},.57f,12,carPaint);
        DrawRectangleRounded({carX-17,303,37,20},.36f,8,Color{188,210,223,255});
        DrawRectangle(carX+27,303,5,4,arcadePaper);
        DrawRectangle(carX+27,319,5,4,arcadePaper);
    }
    for (int i=0;i<3;++i) {
        const float walking=smooth((t-.17f-i*.16f)/3.6f);
        DrawCircleV({950+i*16.f,264+132*walking},7.f,trafficColor(i==1 ? Personality::Pedestrian : Personality::WalkGroup));
    }
    const float travel=smooth((t-redEnd-.17f)/4.3f);
    const float lift=3.3f*std::max(0.f,1.f-std::abs(t-7.62f)*5.8f);
    const Vector2 bike{871,473-293*travel-lift};
    DrawLineEx({bike.x,bike.y-17},{bike.x,bike.y+20},6,arcadeInk);
    DrawRectangleRounded({bike.x-8,bike.y-21,16,10},.4f,7,{205,181,141,255});
    DrawCircleV(bike,13,plum);
    for (int segment=0;segment<9;++segment)
        DrawRectangle(829+segment*12,238,11,5,segment%2 ? arcadeGold : arcadeInk);
    DrawRectangleRounded({971,391,31,69},.43f,8,arcadeInk);
    DrawCircle(987,407,7,stop ? red : Fade(red,.31f));
    DrawCircle(987,425,7,!stop&&!green&&std::fmod(t*5.4f,1.f)<.56f ? arcadeGold : Fade(arcadeGold,.32f));
    DrawCircle(987,443,7,green ? Color{109,190,145,255} : Fade(arcadeMint,.34f));
    centered(stop ? "RED  /  WAIT" : green ? "GREEN  /  CHECK THE GAP" : "AMBER  /  PREPARE TO STOP",
             884,525,24);
}

}

void Handbook::drawExample() const {
    switch (page_) {
    case Pause: drawPauseLesson(time_); break;
    case Clock: drawClockLesson(time_); break;
    case Hearts: drawHeartsLesson(time_); break;
    case Riders: drawRidersLesson(time_, example_); break;
    case Traffic: drawTrafficLesson(time_, example_); break;
    case Passes: drawPassesLesson(time_, passDemo_); break;
    case Junction: drawJunctionLesson(time_); break;
    default: break;
    }
}

void Handbook::draw() const {
    ClearBackground(bookBlue);
    arcadePattern();
    arcadeFloatingBox({61,54,1106,562},bookCover,.11f);
    for (int i=pageCount-1;i>=0;--i) {
        Rectangle tab=bookTab(i);
        if (i==page_) tab.width+=14;
        const bool held=arcadeHeld(bookTab(i))&&CheckCollisionPointRec(arcadePointer(),bookTab(i));
        arcadeFloatingBox(tab,held ? arcadeViolet : tabColors[i],.42f);
        if (i==page_ || held) DrawRectangleRoundedLinesEx(tab,.42f,12,2.f,held ? arcadePaper : arcadeViolet);
        centered(TextFormat("%d",i+1),tab.x+52,tab.y+14,23,held ? arcadePaper : arcadeInk);
    }
    DrawRectangleRounded({75,66,1076,542},.10f,16,{212,192,156,255});
    DrawRectangleRounded({75,64,1076,539},.10f,16,pageShade);
    DrawRectangleRounded({75,64,1076,533},.10f,16,arcadePaper);
    DrawRectangleGradientH(607,69,10,522,Fade(pageShade,0),pageShade);
    DrawRectangleGradientH(617,69,14,522,pageShade,Fade(pageShade,0));
    arcadeWord(chapter[page_],126,137,36);
    if (page_==Controls) drawControls();
    else drawExample();
    arcadeButton(bookNav(0),"Previous",focus_==0,UiIcon::None,page_!=Controls,false,"Q");
    arcadeButton(bookNav(1),"Menu",focus_==1,UiIcon::None,true,false,"Esc");
    arcadeButton(bookNav(2),page_==Junction ? "Done" : "Next",focus_==2,UiIcon::None,true,true,
                 page_==Junction ? "Enter" : "E",arcadeLilac);
}
