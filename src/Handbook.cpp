#include "Handbook.h"

#include "ArcadeUi.h"
#include "Presentation.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr Color bookCover{160,122,191,255};
constexpr Color pageShade{233,220,192,255};
constexpr Color roadTint{213,224,221,255};
constexpr Color plum{176,151,215,255};
constexpr Color amber{225,150,70,255};
constexpr Color red{195,73,100,255};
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
void note(const char* copy,int x,int y,int size=24,Color color=arcadeInk) {
    drawSoftText(copy,x,y,size,color);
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

void physicalKey(Rectangle box,const Key& key,int dx,int dy,int animatedKey) {
    const bool mapped=key.code!=KEY_NULL && key.code!=KEY_ESCAPE;
    const bool held=key.code==animatedKey;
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
    note(copy,int(x-softTextWidth(copy,size)/2.f),int(y),size,tone);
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

void drawnRider(Vector2 at,float size,Color body,float phase,float tilt=0,int role=-1) {
    rlPushMatrix();
    rlTranslatef(at.x,at.y,0);
    rlRotatef(tilt,0,0,1);
    rlScalef(size,size,1);
    DrawEllipse(0,15,44,5,Fade(arcadeInk,.12f));
    arcadeBicycle({0,0},25,arcadeInk);
    for (float x : {-25.f,25.f}) {
        const Vector2 hub{x,0};
        for (int i=0;i<3;++i) {
            const float angle=phase+i*2.0944f;
            DrawLineEx(hub,{x+11*std::cos(angle),11*std::sin(angle)},.9f,Fade(arcadeInk,.48f));
        }
    }
    const Vector2 pedal{-5+5*std::cos(phase*.68f),2+5*std::sin(phase*.68f)};
    DrawLineEx({-5,2},pedal,2,arcadeInk);
    DrawEllipse(int(pedal.x),int(pedal.y-2),5,4,body);
    DrawEllipse(-8,-33,23,23,body);
    DrawEllipse(7,-24,10,5,body);
    DrawCircle(7,-37,2.5f,arcadeInk);
    DrawCircle(13,-36,2.2f,arcadeInk);
    if (role==0) arcadeFloatingBox({-36,-27,15,18},arcadeGold,.30f);
    else if (role==1) DrawEllipse(-8,-52,20,5,arcadePaper);
    else if (role==2) DrawEllipse(-27,-30,9,12,arcadeMint);
    else if (role==3) DrawRectangleRounded({10,-31,9,13},.3f,6,arcadeViolet);
    else if (role==5) DrawEllipse(-23,-22,8,7,arcadePink);
    if (role<0 || role>=4) DrawRectangleRounded({23,-26,16,11},.26f,6,{211,169,116,255});
    rlPopMatrix();
}

void drawnPerson(float x,float y,Color body,bool paddle,float time) {
    const float step=std::sin(time*8.f)*5;
    DrawEllipse(int(x),int(y+3),16,4,Fade(arcadeInk,.14f));
    DrawEllipse(int(x-7+step),int(y),6,4,body);
    DrawEllipse(int(x+7-step),int(y),6,4,body);
    DrawEllipse(int(x),int(y-17),19,18,body);
    DrawCircle(int(x+4),int(y-22),2.3f,arcadeInk);
    DrawCircle(int(x+11),int(y-21),2.3f,arcadeInk);
    if (paddle) {
        const bool stop=std::fmod(time,4.f)<2.f;
        const float top=y+(stop ? -43.f : -11.f);
        DrawLineEx({x+15,y-15},{x+24,top},3,arcadeInk);
        DrawCircleV({x+24,top},8,stop ? red : arcadeMint);
    }
}

void drawnMotor(float x,float y,bool shuttle) {
    const float half=shuttle ? 58 : 37;
    const float top=y-(shuttle ? 45 : 27);
    DrawEllipse(int(x),int(y+4),half,5,Fade(arcadeInk,.15f));
    DrawRectangleRounded({x-half,top,2*half,y-top},.30f,10,shuttle ? arcadeLilac : arcadePink);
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
    const float step=count==6 ? 75.f : 108.f;
    return {126+step*index,480,step-4,38};
}

void choices(const char* const* labels,int count,int active) {
    for (int i=0;i<count;++i) {
        const Rectangle box=exampleChoice(i,count);
        const auto style=arcadeButtonStyle(box,labels[i],i==active,true,{242,230,204,255},arcadeLilac);
        arcadeFloatingBox({box.x,box.y+style.shift,box.width,box.height},style.fill,1.f);
        centered(labels[i],box.x+box.width/2,box.y+11+style.shift,count==6 ? 12 : 15);
        if (i==active) arcadeSelection({box.x+box.width/2,box.y+box.height+8});
    }
    note("Left / Right   Choose an example",126,553,17,arcadeViolet);
}

void stagedPass(Simulation& demo,int slot,float x,float z) {
    Rider& rider=demo.traffic[slot];
    rider=Rider{x,z,2.4f};
    rider.id=8000+slot;
    rider.homeX=x;
    rider.personality=Personality::Leisure;
}

constexpr float lessonLengths[]{6.4f,5.8f,14.f,7.4f,5.f,5.f,5.6f,10.f};
constexpr Color riderColors[]{{245,205,79,255},{133,183,201,255},{242,179,154,255},
                             {177,191,229,255},{186,213,130,255},{247,221,152,255}};
}

void Handbook::open() {
    example_=0;
    select(Controls);
}

void Handbook::select(Page next) {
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
    stagedPass(passDemo_,1,-1.74f,8.1f);
}

bool Handbook::update(float dt) {
    const bool enter=IsKeyPressed(KEY_ENTER);
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_M) || arcadeClicked(bookNav(1)) ||
        (enter && focus_==1)) return true;
    if (arcadePointerMoved) {
        for (int i=page_==Controls ? 1 : 0;i<3;++i)
            if (CheckCollisionPointRec(arcadePointer(),bookNav(i))) focus_=i;
    }
    if (IsKeyPressed(KEY_TAB)) {
        focus_=(focus_+1)%3;
        if (page_==Controls && focus_==0) focus_=1;
    }
    if (page_>Controls && (IsKeyPressed(KEY_Q) || arcadeClicked(bookNav(0)) || (enter && focus_==0))) {
        select(Page(page_-1));
        return false;
    }
    const bool next=arcadeClicked(bookNav(2)) || (enter && focus_==2);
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

void Handbook::drawControls() const {
    note("Steer around traffic and make\nroom before passing.",126,211,24);
    DrawRectangleRounded({126,299,469,197},.13f,12,{218,201,232,255});
    constexpr int keys[]{KEY_A,KEY_D,KEY_W,KEY_S,KEY_SPACE,KEY_E};
    constexpr const char* actions[]{"Steer left","Steer right","Pedal faster","Ease off",
                                     "Brake to a stop","Ring your bell"};
    const int move=std::min(5,int(time_));
    visitKeyboard([&](Rectangle box,const Key& key,int dx,int dy) { physicalKey(box,key,dx,dy,keys[move]); });
    note("WASD / arrows  Ride",127,519,17);
    note("Space  Stop",351,519,17);
    note("E  Bell",505,519,17);
    const float progress=time_-move;
    const float sway=std::sin(progress*3.14159f);
    const float x=884+(move==2 ? 64*progress : move==4 ? 28*smooth(progress*3) : 15*progress);
    const float lane=move==0 ? -20*sway : move==1 ? 20*sway : 0;
    const float tilt=move==0 ? -12*sway : move==1 ? 12*sway : move==4 ? -9*sway : 0;
    street(325,move==4 ? 0 : time_*(move==2 ? 160 : 65));
    if (move==2) for (int i=0;i<3;++i)
        DrawLineEx({x-95.f-i*7.f,267+i*15.f},{x-69.f,267+i*15.f},2,Fade(arcadeViolet,progress*.55f));
    drawnRider({x,324+lane},2.1f,plum,move==4 ? 0 : progress*(move==2 ? 17 : move==3 ? 3 : 8),tilt);
    if (move==5) rings({910,252},progress);
    centered(actions[move],884,401,29);
}

void Handbook::drawExample(const Renderer& renderer) const {
    const float t=time_;
    switch (page_) {
    case Pause: {
        note("Press Esc during a ride to pause.\nResume when you're ready.",126,212,24);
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
                arcadeFloatingBox(button,i==0 ? arcadeLilac : arcadePaper,1.f);
                if (i==0) arcadeSelection({button.x+14,button.y+15});
                centered(actions[i],884,button.y+6,16);
            }
        }
        centered(stopped ? "Traffic and the clock stop" : t>=3.9f ? "Resume" : "Riding",884,431,25);
        break;
    }
    case Clock: {
        note("Reach your destination before\nthe timer runs out.",126,212,24);
        note("Late for Linear Algebra    55 seconds",126,349,21);
        note("Lunch Frenzy                  65 seconds",126,393,21);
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
        break;
    }
    case Hearts: {
        note("A collision costs a heart.\nThree hits end the ride.",126,212,24);
        note("In Lunch Frenzy, a car or shuttle\nimpact ends the ride immediately.",126,373,22);
        constexpr float impacts[]{1.2f,3.35f,5.2f};
        int hearts=3;
        for (float impact : impacts) if (t>=impact) --hearts;
        const float age=hearts<3 ? t-impacts[2-hearts] : -1;
        const float recoil=1-smooth(age/.62f);
        for (int i=0;i<3;++i) arcadeHeart(740+i*119,180,7,i<hearts,i==hearts ? age : -1.f);
        street(363,t*58);
        drawnRider({832-(hearts<3 ? 22*recoil : 0),357},1.58f,plum,t*9,
                   hearts==0 ? -26*smooth(age/.42f) : hearts<3 ? -19*recoil : 0);
        drawnRider({888+std::fmod(t+1.8f,2.f)*79,345},1.12f,riderColors[4],t*7);
        if (age>=0 && age<.32f) {
            DrawRing({866,317},23+age*50,28+age*50,0,360,18,Fade(red,1-age/.32f));
            centered("Ouch!",935,258,29,red);
        }
        centered(hearts==0 ? "Ride failed" : age>=.32f && age<1.5f ? "Recovering" : "Keep some space",
                 884,441,27,hearts==0 ? red : arcadeInk);
        break;
    }
    case Riders: {
        renderer.drawGuideActor({151,205,254,248},roles[example_],Vehicle::None,0,true);
        note(names[example_],655,161,32);
        note(advice[example_],655,212,22);
        street(392,t*55);
        const float progress=smooth(std::clamp((t-.3f)/3.5f,0.f,1.f));
        const float x=722+315*(example_==0 || example_==1 ? smooth(progress*1.4f) : progress);
        if (example_==0 && t>.4f && t<3.9f)
            for (int i=0;i<4;++i) DrawCircleV({x-45-i*12.f,393+i%2*5.f},8-i,Fade(arcadeGold,.45f-i*.08f));
        drawnRider({x,382},1.29f,riderColors[example_],t*(example_<3 ? 17 : 8),
                   example_==3 ? 11*std::sin(t*4.f) : 0,example_);
        if (example_==5) drawnRider({x-48,409},1.03f,riderColors[5],t*8,0,5);
        choices(names,6,example_);
        break;
    }
    case Traffic: {
        note("Watch the paths that cross yours.",126,212,24);
        note(trafficAdvice[example_],126,334,23);
        street(358,0);
        for (int i=0;i<5;++i) DrawRectangle(850+i*11,330,6,59,Fade(arcadePaper,.86f));
        const float x=711+342*smooth((t-.5f)/3.7f);
        if (example_==0) {
            drawnPerson(885,343,arcadeMint,true,t);
            drawnRider({t<2 ? 756.f : 756+276*smooth((t-2)/2.6f),392},1.02f,plum,t<2 ? 0 : t*9);
            centered(t<2 ? "Stop at the paddle" : "Proceed when clear",884,430,22);
        } else if (example_==1) {
            for (int i=0;i<3;++i) drawnPerson(859+i*20.f,263+135*smooth((t-.55f-i*.22f)/2.9f),
                                                    i==1 ? arcadePink : arcadeLilac,false,t+i*.22f);
            centered("Leave the crossing clear",884,430,22);
        } else {
            drawnMotor(x,357,example_==3);
            centered(example_==3 ? "Wait for the whole shuttle" : "Check the side road",884,430,22);
        }
        centered(trafficNames[example_],884,191,32);
        choices(trafficNames,4,example_);
        break;
    }
    case Passes: {
        note("A clean overtake builds your combo.\nClose passes earn more points.",126,213,22);
        note("A collision resets the combo.",126,366,22);
        street(334,t*66);
        const float playerX=735+54*t;
        drawnRider({playerX,355},1.36f,plum,t*10);
        for (int i=0;i<2;++i) {
            const Rider& rider=passDemo_.traffic[i];
            const float x=playerX+(rider.z-passDemo_.player.z)*25;
            if (x>=691 && x<=1060) drawnRider({x,310-i*28.f},1.06f,riderColors[4],t*6);
        }
        const auto score=passDemo_.score();
        arcadeFloatingBox({726,177,318,65},arcadeInk,.45f);
        centered(TextFormat("Score %d    x%d",score.points,std::max(1,score.combo)),885,194,28,arcadeGold);
        if (score.pulse>.25f)
            centered(TextFormat("+%d   %s",score.lastAward,score.feedback),883,427,24,arcadeViolet);
        break;
    }
    case Junction: {
        note("Read the signal and look for a gap.\nBrake before a speed bump.",126,212,23);
        note("Ring behind a slower rider when\nthere's room for them to yield.",126,383,23);
        street(346,t>6 ? t*44 : 0);
        if (t<5.7f) {
            const Color signal=t<2 ? red : t<4.5f ? arcadeMint : arcadeGold;
            DrawRectangleRounded({861,226,46,52},.32f,8,arcadeInk);
            DrawCircle(884,252,12,signal);
            for (int i=0;i<5;++i) DrawRectangle(858+i*11,319,6,53,arcadePaper);
            if (t<2) drawnMotor(889,244+97*t,false);
            drawnRider({t<2 ? 734.f : 734+324*smooth((t-2)/2.3f),345},1.29f,plum,t<2 ? 0 : t*10);
            centered(t<2 ? "Red  /  Wait for crossing traffic" :
                     t<4.5f ? "Green  /  Check the gap" : "Amber  /  Prepare to stop",884,427,23);
        } else if (t<7.6f) {
            DrawRectangleRounded({872,327,22,42},.25f,8,arcadeInk);
            for (int i=0;i<4;++i) DrawRectangle(873,329+i*10,20,5,arcadeGold);
            const float progress=smooth((t-5.7f)/1.7f);
            drawnRider({756+252*progress,345-8*std::sin(progress*3.14159f)},1.30f,plum,t*5);
            centered("Slow over the bump",884,427,24);
        } else {
            const float progress=smooth((t-7.6f)/2.1f);
            const Vector2 player{733+267*progress,352};
            drawnRider({894+108*progress,346-37*progress},1.15f,riderColors[4],t*5,0,4);
            drawnRider(player,1.30f,plum,t*9);
            rings({player.x+27,player.y-43},(t-8)/.7f);
            centered("Ring  /  Wait for the rider to yield",884,427,23);
        }
        break;
    }
    default: break;
    }
}

void Handbook::draw(const Renderer& renderer) const {
    ClearBackground(bookBlue);
    arcadePattern();
    arcadeFloatingBox({61,54,1106,562},bookCover,.11f);
    for (int i=pageCount-1;i>=0;--i) {
        Rectangle tab=bookTab(i);
        if (i==page_) tab.width+=17;
        const auto style=arcadeButtonStyle(tab,"",i==page_,true,tabColors[i],arcadePaper);
        arcadeFloatingBox({tab.x,tab.y+style.shift,tab.width,tab.height},style.fill,.42f);
        centered(TextFormat("%d",i+1),tab.x+51,tab.y+15+style.shift,22);
        if (i==page_) arcadeSelection({tab.x+32,tab.y+27});
    }
    DrawRectangleRounded({75,66,1076,542},.10f,16,{212,192,156,255});
    DrawRectangleRounded({75,64,1076,539},.10f,16,pageShade);
    DrawRectangleRounded({75,64,1076,533},.10f,16,arcadePaper);
    DrawRectangleGradientH(607,69,10,522,Fade(pageShade,0),pageShade);
    DrawRectangleGradientH(617,69,14,522,pageShade,Fade(pageShade,0));
    arcadeWord(chapter[page_],126,137,36);
    if (page_==Controls) drawControls();
    else drawExample(renderer);
    arcadeButton(bookNav(0),"Previous",focus_==0,UiIcon::None,page_!=Controls,false,"Q");
    arcadeButton(bookNav(1),"Menu",focus_==1,UiIcon::None,true,false,"Esc");
    arcadeButton(bookNav(2),page_==Junction ? "Done" : "Next",focus_==2,UiIcon::None,true,true,
                 page_==Junction ? "Enter" : "E",arcadeLilac);
}
