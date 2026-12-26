// Draws the shared title, mission, pause, record and transition screens on the logical canvas.
#include "Presentation.h"

#include "ArcadeUi.h"

#include <algorithm>
#include <cmath>

namespace Presentation {
namespace {
constexpr float middle = arcadeWidth*.5f;
constexpr float titleX = arcadeWidth*.39f;
constexpr float pi = 3.14159265f;
constexpr Color logoPurple{134,102,183,255};
constexpr Color logoYellow{255,227,155,255};
constexpr Color logoEdge{92,71,124,255};

void centerText(const char* label, float x, float y, int size, Color color = arcadeInk) {
    DrawText(label,int(x-MeasureText(label,size)*.5f),int(y),size,color);
}

Color missionTint(int mission) { return mission == 0 ? arcadeLilac : arcadeMint; }

void drawLockNotice(Rectangle card) {
    constexpr const char* instruction = "Finish Algebra to unlock Lunch Frenzy";
    constexpr float iconWidth = 22;
    constexpr float gap = 12;
    constexpr float padding = 15;
    constexpr float height = 42;
    const float textWidth = softTextWidth(instruction, arcadeBodySize);
    const float width = padding * 2 + iconWidth + gap + textWidth;
    const Rectangle notice{card.x + (card.width - width) / 2,
                           card.y + card.height - 118, width, height};
    arcadePanel(notice);
    const float iconX = notice.x + padding;
    arcadeIcon(UiIcon::Lock, {iconX + iconWidth / 2, notice.y + height / 2}, arcadeViolet);
    arcadeBody(instruction, int(iconX + iconWidth + gap),
               int(notice.y + (height - arcadeBodySize) / 2));
}

float settle(float t) {
    t = std::clamp(t,0.f,1.f);
    return 1-(1-t)*(1-t)*(1-t);
}

void star(Vector2 p,float radius,Color color) {
    arcadeQuad({p.x,p.y-radius},{p.x+radius*.25f,p.y},{p.x,p.y+radius},{p.x-radius*.25f,p.y},color);
    arcadeQuad({p.x-radius*.73f,p.y},{p.x,p.y-radius*.22f},{p.x+radius*.73f,p.y},{p.x,p.y+radius*.22f},color);
}

void rays(Vector2 center, float strength, Color color) {
    for (int i=0;i<12;++i) {
        const float angle=i*pi/6+.17f;
        const float x=std::cos(angle), y=std::sin(angle);
        const float start=154.f+(i%3)*14.f;
        const float end=start+strength*(27.f+(i%4)*14.f);
        arcadeQuad({center.x+x*start-y*2,center.y+y*start+x*2},
                   {center.x+x*end,center.y+y*end},
                   {center.x+x*start+y*3,center.y+y*start-x*3},
                   {center.x+x*(start-5),center.y+y*(start-5)},color);
    }
}

void brandWord(const char* word,Vector2 center,int size,Color color,float angle) {
    rlPushMatrix();
    rlTranslatef(center.x,center.y,0);
    rlRotatef(angle,0,0,1);
    const float slant[]{1,0,0,0,-.13f,1,0,0,0,0,1,0,0,0,0,1};
    if (angle!=0) rlMultMatrixf(slant);
    const bool paired=angle!=0;
    const int gap=11;
    const int wide=paired ? MeasureText("BIKE",size)+gap+MeasureText("RUSH",size) : MeasureText(word,size);
    const auto paint=[&](int x,int y,Color tone) {
        DrawText(paired ? "BIKE" : word,x-wide/2,y-size/2,size,tone);
        if (paired) DrawText("RUSH",x-wide/2+MeasureText("BIKE",size)+gap,y-size/2,size,tone);
    };
    for (int offset : {8,4}) paint(offset,offset,logoEdge);
    for (int offset : {-2,2}) {
        paint(offset,0,logoEdge);
        paint(0,offset,logoEdge);
    }
    paint(0,0,color);
    rlPopMatrix();
}

}

Rectangle titleChoice(int index) { return {titleX-142,305.f+index*67,284,44}; }
Rectangle pauseChoice(int index) { return {middle-123,259.f+index*65,246,49}; }
Rectangle continueChoice() { return {middle-104,613,208,49}; }
Rectangle recordAction(int index) { return {index==0 ? 73.f : middle-110,604,220,49}; }
Rectangle resetChoice(int index) { return {middle-210+index*220,398,200,47}; }

Rectangle carouselChoice(int index) {
    switch (index) {
    case 0: return {middle-378,313,48,48};
    case 1: return {middle+330,313,48,48};
    case 2: return {middle-127,601,254,51};
    case 3: return {58,602,137,49};
    default: return {middle+396,264,197,180};
    }
}

Rectangle carouselDot(int index) { return {middle-29+index*34,559,24,23}; }

Rectangle briefChoice(int index) { return {index==0 ? middle+170 : middle-390,593,220,49}; }

void drawTitle(int selected,float age) {
    DrawRectangleGradientV(0,0,arcadeWidth,arcadeHeight,Fade(Color{232,218,243,255},.26f),
                           Fade(Color{255,238,213,255},.12f));
    const float shift=24*(1-settle(age/.34f));
    brandWord("TSINGHUA",{titleX,85+shift},78,logoPurple,0);
    brandWord("BIKE RUSH",{titleX+6,163+shift},108,logoYellow,-7);
    for (int i=0;i<3;++i) {
        const float x=titleX-418+i*15.f;
        const float y=150+i*15.f+shift;
        DrawLineEx({x,y},{x+48-i*7.f,y-4},4,logoYellow);
    }
    arcadeBicycle({titleX,248+shift*.5f},17,logoEdge);
    constexpr const char* labels[]{"Start Game","How to Play","Records","Exit"};
    for (int i=0;i<4;++i) {
        const float lift=(1-settle((age-i*.055f)/.38f))*18;
        const float reflow = arcadeReflow(i,selected,titleChoice,11.f);
        arcadeButton(titleChoice(i),labels[i],i==selected,UiIcon::None,true,false,nullptr,arcadePaper,
                     true,{0,lift+reflow});
    }
    arcadeBodyCentered("You're probably late.",titleX,625,arcadeInk);
    arcadeIconPrompt({arcadeWidth-138.f,660},UiIcon::Return,"Select");
}

void drawPause(int selected) {
    DrawRectangle(0,0,arcadeWidth,arcadeHeight,Fade(arcadeInk,.38f));
    centerText("PAUSED",middle,182,43,arcadePaper);
    constexpr const char* labels[]{"Resume","Retry","Main Menu"};
    constexpr const char* keys[]{"Esc","R","M"};
    for (int i=0;i<3;++i)
        arcadeButton(pauseChoice(i),labels[i],selected==i,UiIcon::None,true,false,keys[i],arcadePaper,
                     true,{0,arcadeReflow(i,selected,pauseChoice,10.f)});
}

// Card previews come from the cached destination renders. Focus follows the menu hit regions.
void drawCarousel(const Renderer& renderer,const Records& records,int mission,int focus,float age) {
    const bool lunch=mission==1;
    const bool locked=lunch && !records.lunchUnlocked();
    const bool neighborLocked=!lunch && !records.lunchUnlocked();
    const RideMode mode=lunch ? RideMode::Lunch : RideMode::Class;
    const RideMode other=lunch ? RideMode::Class : RideMode::Lunch;
    const Route& route=campusRoute(mode);
    const Color accent=missionTint(mission);
    DrawRectangle(0,0,arcadeWidth,arcadeHeight,Fade(ColorLerp(bookBlue,accent,.40f),.44f));
    arcadePattern(.11f);
    DrawText("SELECT YOUR MISSION",62,48,22,arcadeInk);
    centerText(route.title,middle,91,45);
    const float drop=16*(1-settle(age/.27f));
    const Rectangle card{middle-355,150,710,407};
    Rectangle movingCard = card;
    movingCard.y += drop;
    renderer.drawDestination(mode,movingCard,locked);
    const Rectangle neighbor=carouselChoice(4);
    renderer.drawDestination(other,{neighbor.x-11,neighbor.y,218,138},neighborLocked);
    if (focus==4) DrawLineEx({neighbor.x+15,neighbor.y+157},{neighbor.x+185,neighbor.y+157},2,arcadeViolet);
    centerText(campusRoute(other).title,neighbor.x+neighbor.width/2,neighbor.y+133,lunch ? 15 : 19);
    if (neighborLocked) {
        arcadeIcon(UiIcon::Lock,{neighbor.x+69,neighbor.y+163},arcadeInk);
        arcadeBody("Locked",int(neighbor.x+85),int(neighbor.y+152));
    }
    if (locked) drawLockNotice(card);
    arcadeButton(carouselChoice(0),"",focus==0,UiIcon::Back);
    arcadeButton(carouselChoice(1),"",focus==1,UiIcon::Next);
    const Rectangle facts{middle-314,491,628,56};
    arcadePanel(facts);
    DrawText("DESTINATION",int(facts.x+20),int(facts.y+7),13,arcadeViolet);
    arcadeBody(zoneName(route.destination),int(facts.x+20),int(facts.y+26));
    arcadeIcon(UiIcon::Clock,{middle+91,520},arcadeViolet);
    DrawText(TextFormat("%d s",route.seconds),int(middle+109),508,23,arcadeInk);
    DrawRectangleRounded({middle+182,502,111,33},1.f,12,accent);
    centerText(lunch ? "HARD" : "NORMAL",middle+237,508,20);
    for (int i=0;i<2;++i) {
        const Rectangle dot=carouselDot(i);
        const Vector2 position{dot.x+dot.width/2,dot.y+dot.height/2};
        DrawCircleV(position,10,arcadePaper);
        DrawCircleV(position,i==mission ? 6.7f : 3.5f,arcadeViolet);
    }
    arcadeButton(carouselChoice(2),locked ? "Locked" : "Select Mission",focus==2,locked ? UiIcon::Lock : UiIcon::None,!locked,true,
                 locked ? nullptr : "Enter",accent);
    arcadeButton(carouselChoice(3),"Back",focus==3,UiIcon::Back);
}

void drawClock(Vector2 c,float radius,float hand) {
    DrawCircleV({c.x+2,c.y+5},radius,Fade(arcadeInk,.28f));
    DrawCircleV(c,radius,arcadeViolet);
    DrawCircleV(c,radius*.88f,arcadePaper);
    for (int i=0;i<12;++i) {
        const float angle=i*pi/6;
        const float x=std::cos(angle), y=std::sin(angle);
        const float inside=i%3==0 ? .68f : .74f;
        DrawLineEx({c.x+x*radius*inside,c.y+y*radius*inside},
                   {c.x+x*radius*.80f,c.y+y*radius*.80f},std::max(1.f,radius*.043f),arcadeViolet);
    }
    DrawLineEx(c,{c.x-radius*.26f,c.y-radius*.16f},std::max(2.f,radius*.067f),arcadeInk);
    const float angle=hand*2*pi-pi/2;
    DrawLineEx(c,{c.x+radius*.60f*std::cos(angle),c.y+radius*.60f*std::sin(angle)},
               std::max(2.f,radius*.05f),Color{205,77,127,255});
    DrawCircleV(c,std::max(2.f,radius*.068f),arcadeInk);
}

void drawBrief(const Renderer& renderer,RideMode mode,int selected,float time) {
    const bool lunch=mode==RideMode::Lunch;
    const Route& route=campusRoute(mode);
    DrawRectangle(0,0,arcadeWidth,arcadeHeight,Fade(arcadeInk,.15f));
    centerText(route.title,middle,91,42,arcadePaper);
    arcadePanel({middle-450,154,900,395},arcadePaper);
    renderer.drawStory(mode,{middle-427,179,419,344},time);
    const int x=int(middle+33);
    DrawText(lunch ? "Your friends are waiting!" : "Oh no, you overslept!",x,205,27,arcadeInk);
    arcadeBody(lunch ? "They saved you a seat." : "Class is about to start.",x,249);
    arcadeIcon(UiIcon::Pin,{float(x+8),310},arcadeViolet);
    arcadeBody(zoneName(route.destination),x+28,298);
    drawClock({float(x+23),365},20,.65f);
    DrawText(TextFormat("%d seconds",route.seconds),x+55,348,32,arcadeInk);
    for (int i=0;i<3;++i) pixelHeart(x+i*45,411,4,Color{218,67,118,255});
    arcadeBody(lunch ? "Three hits end the ride. A car or\nshuttle crash ends it immediately."
                    : "Three collisions or a timeout\nend the ride.",x,465);
    arcadeButton(briefChoice(0),"Start Ride",selected==0,UiIcon::None,true,true,"Enter",missionTint(lunch));
    arcadeButton(briefChoice(1),"Back",selected==1,UiIcon::Back);
}

// Scores and ranks are displayed together. Time uses the independent best-time record.
void drawRecords(const Renderer& renderer,const Records& records,int focus,bool resetFailed,float age) {
    ClearBackground(recordsMint);
    arcadePattern();
    DrawText("PERSONAL BESTS",122,55,52,arcadeInk);
    const bool empty=records.missionSeconds[0] <= 0 && records.missionSeconds[1] <= 0;
    if (empty) {
        DrawEllipse(363,485,137,20,Fade(arcadeInk,.18f));
        renderer.drawMochi({157,168,426,354},MochiPose::Cycling,age);
        DrawLineEx({224,269},{224,397},5,arcadeInk);
        for (int row=0;row<4;++row)
            for (int col=0;col<6;++col)
                DrawRectangle(227+col*11,265+row*10,11,10,(col+row)%2 ? arcadeInk : arcadePaper);
        DrawText("The starting line",609,243,41,arcadeInk);
        arcadeBody("Finish a ride to set your first record.",609,301);
        arcadeBody("Linear Algebra   /   No successful ride",609,377,arcadeViolet);
        arcadeBody("Lunch Frenzy     /   Locked",609,411,arcadeViolet);
    } else for (int i=0;i<2;++i) {
        const float t=std::max(0.f,age-.12f*i);
        const float shift=(i==0 ? -168.f : 168.f)*(1-settle(t/.44f));
        const float left=150+shift;
        const float y=143+i*206.f;
        const Rectangle strip{left,y,977,172};
        arcadeAngled({left+5,y+9,977,172},17,Fade(arcadeInk,.37f));
        arcadeAngled(strip,17,i==0 ? arcadePaper : Color{237,224,245,255});
        const float x=left+278;
        const RideMode mode=i==0 ? RideMode::Class : RideMode::Lunch;
        const bool locked=i==1 && !records.lunchUnlocked();
        renderer.drawDestination(mode,{left+3,y-9,263,167},locked);
        DrawText(campusRoute(mode).title,int(x),int(y+27),28,arcadeInk);
        DrawText("HIGH SCORE",int(x),int(y+77),15,arcadeViolet);
        const int points=int(records.missionScores[i]*settle(t/.70f));
        DrawText(records.missionScores[i] ? TextFormat("%06d",points) : "--",int(x),int(y+94),43,arcadeInk);
        const bool timed=records.missionSeconds[i]>0;
        arcadeBody(timed ? TextFormat("Best time  %.2f s",records.missionSeconds[i]) :
                   locked ? "Locked" : "No successful ride",int(x+229),int(y+119),arcadeViolet);
        if (records.missionGrades[i] != '-' && t >= .31f) {
            const float slam=std::clamp((t-.31f)/.52f,0.f,1.f);
            const int size=int(104+48*(1-settle(slam)) - 11*std::sin(slam*pi));
            const char rank[]{records.missionGrades[i],0};
            dimensionalWord(rank,{left+868,y+84},size,records.missionGrades[i]=='S' ? logoYellow : arcadeMint);
            for (int spark=0;spark<6 && t<.96f;++spark) {
                const float a=spark*pi/3;
                star({left+868+(55+35*slam)*std::cos(a),y+84+(41+28*slam)*std::sin(a)},
                     11*(1-slam),spark%2 ? arcadePaper : arcadeGold);
            }
        }
    }
    arcadeButton(recordAction(0),"Menu",focus==0,UiIcon::None,true,false,"Esc");
    arcadeButton(recordAction(1),"Reset Records",focus==1);
    if (resetFailed) arcadeBodyCentered("Could not save. Your records are still available.",middle,671);
}

void drawResetConfirmation(int selected) {
    DrawRectangle(0,0,arcadeWidth,arcadeHeight,Fade(arcadeInk,.53f));
    arcadePanel({middle-316,215,632,270});
    centerText("Reset Records?",middle,250,34);
    arcadeBodyCentered("Clear both missions' high scores and best times?",middle,319);
    arcadeBodyCentered("Lunch Frenzy will be locked again.",middle,351,arcadeViolet);
    arcadeButton(resetChoice(0),"Cancel",selected==0,UiIcon::None,true,false,nullptr,arcadePaper,
                 false,{arcadeReflow(0,selected,resetChoice,10.f),0});
    arcadeButton(resetChoice(1),"Reset Records",selected==1,UiIcon::None,true,true,nullptr,arcadePink,
                 false,{arcadeReflow(1,selected,resetChoice,10.f),0});
}

void drawCountdown(float waiting,float goBanner) {
    const float beat=waiting>0 ? std::ceil(waiting)-waiting : .60f-goBanner;
    const float t=std::clamp(beat/.45f,0.f,1.f);
    const float pop=std::max(0.f,std::sin(t*pi))*(1-t);
    const Vector2 center{middle,337+15*(1-settle(t))};
    const float opacity = waiting>0 ? 1.f : std::clamp(goBanner/.18f,0.f,1.f);
    rlPushMatrix();
    rlTranslatef(center.x,center.y,0);
    rlRotatef(-12,0,0,1);
    arcadeAngled({-249,-69,498,142},36,Fade(waiting>0 ? arcadeLilac : arcadeMint,.89f*opacity));
    arcadeAngled({-282,-73,562,8},5,Fade(arcadePaper,.82f*opacity));
    arcadeAngled({-272,71,530,7},5,Fade(arcadeGold,.88f*opacity));
    for (int i=0;i<12;++i) {
        const float side = i%2 ? 1.f : -1.f;
        const float x = side*(193+(i%3)*64.f + 49*t);
        const float y = (i/2-2.5f)*35.f;
        DrawTriangle({x,y-3},{x,y+3},{x-side*(50 + 32*pop),y},Fade(i%3 ? arcadePaper : arcadeGold,opacity*(.87f-.49f*t)));
    }
    rays({0,0},.5f+pop*2,Fade(arcadePaper,opacity*(.64f-.25f*t)));
    const char* label=waiting>0 ? TextFormat("%d",int(std::ceil(waiting))) : "GO!";
    dimensionalWord(label,{0,0},int(143+85*pop),waiting>0 ? logoYellow : arcadePaper);
    rlPopMatrix();
}

void drawPostcard(const Renderer& renderer,RideMode mode,float age) {
    DrawRectangle(0,0,arcadeWidth,arcadeHeight,Fade(logoEdge,.68f));
    const float t=settle(age/.44f);
    rlPushMatrix();
    rlTranslatef(middle,340+31*(1-t),0);
    rlRotatef(-6.f-4*(1-t),0,0,1);
    DrawRectangle(-323,-238,665,491,Fade(arcadeInk,.42f));
    DrawRectangle(-331,-248,662,491,arcadePaper);
    renderer.drawPostcardPhoto(mode,{-307,-223,614,384});
    centerText(zoneName(campusRoute(mode).destination),0,182,28);
    rlPopMatrix();
    constexpr Vector2 sparks[]{{325,150},{926,119},{983,415},{304,529},{846,539},{443,101}};
    for (int i=0;i<6;++i) {
        const float spark=std::clamp((age-.23f-i*.08f)/.66f,0.f,1.f);
        if (spark>0 && spark<1)
            star(sparks[i],(19-i*.9f)*std::sin(spark*pi),i%2 ? arcadePaper : logoYellow);
    }
    arcadeButton(continueChoice(),"Continue",true,UiIcon::None,true,true,"Enter");
}

void drawUnlock(const Renderer& renderer,float time) {
    ClearBackground(Color{209,230,215,255});
    DrawRectangle(0,38,arcadeWidth,635,Color{144,158,179,255});
    const float streaks=std::min(1.f,time*5.f);
    for (float side : {-1.f,1.f}) {
        const float x=middle+side*(middle-30.f);
        DrawLineEx({x,81},{x-side*132,183},7,Fade(arcadePaper,streaks*.88f));
        DrawLineEx({x,622},{x-side*163,526},7,Fade(arcadePaper,streaks*.88f));
    }
    renderer.drawUnlockCrowd(time);
    const float beat=std::clamp((time-2.70f)/.60f,0.f,1.f);
    if (beat==0) return;
    const Vector2 center{middle,271};
    rays(center,1.65f,Fade(arcadePaper,.85f));
    rlPushMatrix();
    rlTranslatef(middle,302+62*(1-settle(beat)),0);
    rlRotatef(-8,0,0,1);
    const float burst = std::sin(beat*pi);
    arcadeAngled({-459,-84,920,174},47,Fade(arcadeViolet,.92f));
    arcadeAngled({-486,-80,968,10},8,arcadeGold);
    arcadeAngled({-487,74,967,8},8,arcadePaper);
    for (int i=0;i<18;++i) {
        const float angle = i*2.39996f;
        const Vector2 point{std::cos(angle)*(388+i%5*34.f),std::sin(angle)*(111+i%4*28.f)};
        star(point,8+burst*9,i%2 ? arcadePaper : arcadeGold);
    }
    dimensionalWord("LUNCH FRENZY",{0,-27},int(67+18*burst),logoYellow);
    dimensionalWord("UNLOCKED!",{0,42},48,arcadePaper);
    rlPopMatrix();
    if (time>=unlockContinueTime) arcadeButton(continueChoice(),"Continue",true,UiIcon::None,true,true,"Enter");
}
}
