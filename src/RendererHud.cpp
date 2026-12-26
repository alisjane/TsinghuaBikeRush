// Draws the ride instruments, score feedback and mission results.
#include "Renderer.h"

#include "RenderDrawing.h"

#include <string_view>

using namespace RenderDrawing;

void RenderDrawing::comicBurst(Vector2 center,const char* label,int size,Color tone,float opacity,float tilt) {
    const float radiusX = MeasureText(label,size)*.57f+16.f;
    const float radiusY = size*.76f+8.f;
    center.x = std::clamp(center.x,radiusX+7,arcadeWidth-radiusX-7);
    center.y = std::clamp(center.y,radiusY+7,arcadeHeight-radiusY-7);
    rlPushMatrix();
    rlTranslatef(center.x,center.y,0);
    rlRotatef(tilt,0,0,1);
    const auto layer = [&](float scale,Vector2 drop,Color fill) {
        for (int i=0;i<24;++i) {
            const auto point = [&](int n) {
                const float angle = -n*tau/24.f;
                const float r = n%2 ? .70f : .91f+.09f*std::sin(n*4.f);
                return Vector2{drop.x+std::cos(angle)*radiusX*r*scale,
                               drop.y+std::sin(angle)*radiusY*r*scale};
            };
            DrawTriangle(drop,point(i),point(i+1),Fade(fill,opacity));
        }
    };
    layer(1.07f,{4,5},arcadeInk);
    layer(1.055f,{},arcadeInk);
    layer(.96f,{},ColorLerp(tone,arcadePaper,.38f));
    for (float side : {-1.f,1.f}) {
        DrawLineEx({side*(radiusX-5),-radiusY*.63f},{side*(radiusX+7),-radiusY*.84f},3.f,Fade(tone,opacity));
        DrawLineEx({side*(radiusX-1),-radiusY*.42f},{side*(radiusX+8),-radiusY*.45f},2.f,Fade(arcadeInk,opacity));
    }
    const float shear[]{1,0,0,0,-.16f,1,0,0,0,0,1,0,0,0,0,1};
    rlMultMatrixf(shear);
    const int x = -MeasureText(label,size)/2, y = -size/2;
    DrawText(label,x+3,y+4,size,Fade(arcadeViolet,opacity));
    for(int dx : {-2,0,2})
        for(int dy : {-2,0,2}) DrawText(label,x+dx,y+dy,size,Fade(arcadeInk,opacity));
    DrawText(label,x,y,size,Fade(tone,opacity));
    rlPopMatrix();
}

namespace {
void resultDiamond(float age) {
    constexpr Color tiles[]{arcadeLilac,arcadeMint,arcadePaper,Color{238,186,203,255},
                            Color{253,226,148,255},Color{190,217,234,255}};
    const float scale = .86f + .14f*ease(age/.42f) + .065f*std::sin(ease(age/.58f)*tau*.5f);
    const auto point = [&](int u,int v) {
        return Vector2{640+(u-v)*(66.5f*scale),358+(u+v-8)*(40.f*scale)};
    };
    for (int row=0;row<8;++row) for (int col=0;col<8;++col) {
        const Vector2 a=point(row,col), b=point(row+1,col), c=point(row+1,col+1), d=point(row,col+1);
        const int tone=(row*7+col*5)%6;
        DrawTriangle(a,c,b,tiles[tone]);
        DrawTriangle(a,d,c,tiles[(tone+2+row%2)%6]);
    }
    if (age>=1.65f) return;
    for (int i=0;i<28;++i) {
        const float time=std::max(0.f,age-i%6*.046f);
        if (time==0) continue;
        const float angle=i*2.39996f;
        const float spread=ease(time/.87f);
        const Vector2 at{640+std::cos(angle)*(324+spread*(137+i%6*20)),
                         342+std::sin(angle)*(117+160*spread)+40*time*time};
        DrawPoly(at,4,5.f+i%4,i*17+time*63,Fade(tiles[i%6],std::clamp((1.65f-age)/.48f,0.f,1.f)));
    }
}

void gradientRank(char rank,Vector2 center,int size) {
    const Font font = GetFontDefault();
    const int glyph = GetGlyphIndex(font,rank);
    const Rectangle source = font.recs[glyph];
    const float scale = float(size)/font.baseSize;
    const float wide = source.width*scale, high = source.height*scale;
    const float x = center.x-wide*.5f, y = center.y-high*.5f;
    const char letter[]{rank,0};
    DrawText(letter,int(x+4),int(y+6),size,Fade(arcadeInk,.45f));
    for (int dx : {-2,0,2}) for (int dy : {-2,0,2})
        DrawText(letter,int(x+dx),int(y+dy),size,arcadePaper);
    const Color top = rank=='S' ? Color{111,192,155,255} : rank=='A' ? Color{132,174,223,255} :
                      rank=='B' ? Color{221,153,87,255} : Color{214,138,163,255};
    const Color bottom=ColorLerp(arcadeViolet,top,.23f);
    const float u0=source.x/font.texture.width, u1=(source.x+source.width)/font.texture.width;
    const float v0=source.y/font.texture.height, v1=(source.y+source.height)/font.texture.height;
    rlSetTexture(font.texture.id);
    rlBegin(RL_QUADS);
    rlColor4ub(top.r,top.g,top.b,255);
    rlTexCoord2f(u0,v0); rlVertex2f(x,y);
    rlColor4ub(bottom.r,bottom.g,bottom.b,255);
    rlTexCoord2f(u0,v1); rlVertex2f(x,y+high);
    rlTexCoord2f(u1,v1); rlVertex2f(x+wide,y+high);
    rlColor4ub(top.r,top.g,top.b,255);
    rlTexCoord2f(u1,v0); rlVertex2f(x+wide,y);
    rlEnd();
    rlSetTexture(0);
}

void drawResult(const Renderer& renderer,const Simulation& s,RecordUpdate records,bool saveFailed,
                float time,int selected,bool offerUnlock) {
    const bool success=s.result()==RouteResult::Arrived;
    const bool timeout=s.result()==RouteResult::Timeout;
    const bool crash=s.impact().kind==ImpactKind::MotorVehicle;
    const float c=arcadeWidth*.5f;
    const float center=crash ? c+280 : c;
    const float left=crash ? c+51 : success ? c-398 : c-512;
    const float width=crash ? 463.f : success ? 796.f : 1024.f;
    const Color resultPaper=crash ? Color{253,223,235,255} :
                            timeout ? Color{255,229,206,255} : arcadePaper;
    DrawRectangle(0,0,arcadeWidth,arcadeHeight,Fade(arcadeInk,crash ? .20f : .43f));
    const char* title=success ? "MISSION COMPLETE!" : timeout ? "TIME OUT!" :
                      crash ? "VEHICLE CRASH!" : "THREE COLLISIONS!";
    if (success) resultDiamond(time);
    arcadePanel({left,crash ? 184.f : success ? 185.f : 155.f,width,crash ? 371.f : success ? 353.f : 455.f},resultPaper);
    if (success) {
        arcadeAngled({center-263,147,526,60},14,arcadeLilac);
        DrawText(title,int(center-MeasureText(title,39)/2),157,39,arcadeInk);
    } else dimensionalWord(title,{center,124},crash ? 36 : 48,resultPaper);
    const auto score=s.missionResult();
    const int hearts=std::max(0,3-s.collisions());
    const char rank[]{score.grade(hearts,s.mode()),'\0'};
    const float entrance=std::clamp(time/.38f,0.f,1.f);
    const int rankSize=success ? 127+int(27*std::sin(entrance*tau*.5f)) : 79;
    const Vector2 rankCenter=crash ? Vector2{left+378,299} : Vector2{left+(success ? 258.f : 402.f),332};
    if (success) gradientRank(rank[0],rankCenter,rankSize);
    else dimensionalWord(rank,rankCenter,rankSize,arcadeLilac);
    if (!crash) {
        const MochiPose pose=success ? MochiPose::Celebrating : timeout ? MochiPose::Exhausted : MochiPose::Fallen;
        renderer.drawMochi({left+16,success ? 237.f : 198.f,success ? 180.f : 338.f,success ? 187.f : 297.f},pose,time);
        if (success && hearts==3) {
            DrawText("PERFECT RIDE",int(rankCenter.x-MeasureText("PERFECT RIDE",20)*.5f),432,20,arcadeViolet);
        }
    }
    if (timeout) {
        DrawRectangleRounded({rankCenter.x-54,396,111,45},.67f,10,arcadePaper);
        DrawText("0:00",int(rankCenter.x-38),402,32,arcadeViolet);
    }
    const int x=int(left+(crash ? 30 : success ? 412 : 537));
    const char* story=success ? s.mode()==RideMode::Class ? "Just in time!\nNow explain eigenvalues." : s.definition().success :
                      timeout ? "You ran out of time." :
                      crash ? "The ambulance reached the crash." : "Mochi took a tumble.";
    arcadeBody(story,x,success ? 218 : 213);
    DrawText("FINAL SCORE",x,success ? 273 : 257,17,arcadeViolet);
    DrawText(TextFormat("%06d",score.total()),x,success ? 292 : 276,53,arcadeInk);
    arcadeBody(TextFormat("Time  %.2f s",s.elapsed()),x,success ? 353 : 345);
    for (int i=0;i<3;++i)
        pixelHeart(x+198+i*36,success ? 353 : 345,3,i<hearts ? Color{218,67,118,255} : Color{158,147,173,255});
    DrawLineEx({float(x),378},{float(x+337),378},2,Fade(arcadeViolet,.30f));
    arcadeBody(TextFormat("Skill  %d",score.skill),x,396);
    arcadeBody(TextFormat("Finish  %d",score.completion),x+191,396);
    arcadeBody(TextFormat("Time bonus  %d",score.time),x,435);
    arcadeBody(TextFormat("Heart bonus  %d",score.hearts),x+191,435);
    if (success && (saveFailed || (time<4.f && records))) {
        const char* mark=saveFailed ? "RECORD SAVE FAILED" : records.highScore ? "NEW RECORD" : "NEW BEST TIME";
        const float badgeWidth=MeasureText(mark,18)+43.f;
        DrawRectangleRounded({float(x),482,badgeWidth,35},1.f,8,records.highScore ? arcadeGold : arcadeMint);
        DrawText(mark,x+19,490,18,arcadeInk);
        if (records.highScore && !saveFailed) DrawPoly({x+badgeWidth-14,493},4,5,0,arcadePaper);
    }
    const auto bounds = [&](int index) { return resultButton(index,crash,offerUnlock); };
    constexpr const char* actions[]{"Retry","Main Menu","Continue"};
    constexpr const char* prompts[]{"R","M","Enter"};
    for (int i=0;i<(offerUnlock ? 3 : 2);++i)
        arcadeButton(bounds(i),actions[i],selected==i,UiIcon::None,true,offerUnlock ? i==2 : i==0,
                     prompts[i],success ? arcadeMint : arcadeLilac,false,{arcadeReflow(i,selected,bounds,9.f),0});
}

void drawSpeedAndCharge(const Simulation& s,float arrival,bool ended) {
    constexpr int width = arcadeWidth;
    constexpr float maxGaugeSpeed = 10.f; // Metres per second, or 36 km/h.
    const float speed = arrival >= 0 && s.result() == RouteResult::Arrived
        ? s.player.speed * std::max(0.f,1-arrival/.65f) : s.player.speed;
    const float speedFraction = std::clamp(speed/maxGaugeSpeed,0.f,1.f);
    const float needleFraction = arrival>=0 ? speedFraction : std::clamp(s.gaugeSpeed()/maxGaugeSpeed,0.f,1.f);
    const Color speedTone = s.braking() ? Color{201,94,142,255} :
                            s.charging() ? Color{226,129,57,255} : arcadeViolet;
    const Vector2 gauge{width-205.f,67};
    DrawRing(gauge,26,34,180,360,28,Fade(arcadeInk,.54f));
    DrawRing(gauge,28,32,180,360,28,arcadePaper);
    const float speedArc = 180*speedFraction;
    if (speedArc > 0) DrawRing(gauge,28,32,180,180+speedArc,24,speedTone);
    for (int i=0;i<=6;++i) {
        const float a=(180+180.f*i/6)*tau/360;
        DrawLineEx({gauge.x+22*std::cos(a),gauge.y+22*std::sin(a)},
                   {gauge.x+25*std::cos(a),gauge.y+25*std::sin(a)},1.5f,arcadeInk);
    }
    const float angle=(180+180*needleFraction)*tau/360;
    DrawLineEx(gauge,{gauge.x+24*std::cos(angle),gauge.y+24*std::sin(angle)},4.9f,arcadePaper);
    DrawLineEx(gauge,{gauge.x+23*std::cos(angle),gauge.y+23*std::sin(angle)},2.7f,arcadeInk);
    DrawCircleV(gauge,4.5f,arcadeInk);
    const auto instrumentText=[](const char* label,int x,int y,int size) {
        for (int dx : {-1,1}) for (int dy : {-1,1})
            DrawText(label,x+dx,y+dy,size,arcadeInk);
        DrawText(label,x,y,size,arcadePaper);
    };
    instrumentText(TextFormat("%02d",int(std::round(speed*3.6f))),width-155,36,37);
    instrumentText("km/h",width-95,51,18);
    constexpr Color fire[]{{255,225,138,255},{255,211,109,255},{255,192,90,255},
                           {255,168,72,255},{247,140,61,255},{240,106,65,255},{226,73,77,255}};
    const float charge = arrival>=0 || ended ? 0.f : s.chargeIntensity();
    const float sweep = std::fmod(s.elapsed()*8.f,9.f);
    for (int i=0;i<7;++i) {
        const float height=8.f+i*1.8f;
        const float bottom=113.f-i*i*.49f;
        const Rectangle segment{width-241.f+i*29.f,bottom-height,22,height};
        arcadeAngled({segment.x-1,segment.y-1,segment.width+2,segment.height+2},2.8f,Fade(arcadeInk,.55f));
        arcadeAngled(segment,2.8f,ColorLerp(fire[i],Color{204,194,199,255},.80f));
        const float fill=std::clamp(charge*7-i,0.f,1.f);
        if (fill>0) {
            const float glow=.38f*charge*std::max(0.f,1-std::abs(sweep-i));
            arcadeAngled({segment.x,segment.y+height*(1-fill),segment.width,height*fill},2.8f*fill,
                         ColorLerp(fire[i],arcadePaper,glow));
        }
    }
}

}

void Renderer::drawHud(const Simulation& s, const CollisionAnimation& collision, RecordUpdate records,
                       bool saveFailed,float arrival,float resultTime,bool showResults,int selected,
                       bool offerUnlock) const {
    constexpr Color paper{252, 240, 218, 246};
    const int width = arcadeWidth;
    const bool ended = s.result()!=RouteResult::Riding;
    if (showResults && ended && !(collision.event.final && !collision.finished()) &&
        (s.result()!=RouteResult::Arrived || arrival>=2.9f)) {
        drawResult(*this,s,records,saveFailed,resultTime,selected,offerUnlock);
        return;
    }
    const bool endless = s.mode() == RideMode::Endless;
    const Zone zone = zoneAt(s.mode(), static_cast<int>(s.player.z / campusBlockMetres));
    if (collision.event.serial && collision.elapsed < 0.24f) {
        DrawRectangleLinesEx({3, 3, static_cast<float>(width - 6),
                              static_cast<float>(arcadeHeight - 6)}, 5, Fade(brick, 0.83f));
    }
    arcadePanel({22, 21, 302, 95}, paper);
    DrawText(s.definition().title, 37, 33, 22, dark);
    arcadeBody(zoneName(endless ? zone : s.definition().destination),37,60,arcadeInk);
    if (endless) {
        DrawText(TextFormat("%.0f m", s.player.z), 37, 87, 16, jade);
    } else {
        DrawRectangleRounded({37, 90, 270, 7}, 0.65f, 6, tint(road, 0.48f));
        const float progress = std::clamp(s.player.z / s.definition().metres, 0.0f, 1.0f);
        DrawRectangle(37, 90, static_cast<int>(270 * progress), 7, jade);
    }
    const int seconds = static_cast<int>(endless ? s.elapsed() : std::ceil(s.remaining()));
    const bool urgent = !endless && seconds <= 10;
    const int timerSize = urgent ? 49 + int(5 * std::pow(s.remaining() - std::floor(s.remaining()),3)) : 49;
    const char* timer = TextFormat("%d:%02d", seconds / 60, seconds % 60);
    const int timerX = (width - MeasureText(timer,timerSize)) / 2;
    for (int dx : {-2,0,2})
        for (int dy : {-2,0,2}) DrawText(timer,timerX+dx,26+dy,timerSize,arcadeInk);
    DrawText(timer,timerX,26,timerSize,urgent ? arcadeGold : arcadePaper);

    drawSpeedAndCharge(s,arrival,ended);
    const int hearts = std::max(0,3-s.collisions());
    for (int i=0;i<3;++i) {
        const int x=width-202+i*60;
        const int y=129-int(4*std::sin(s.elapsed()*3.1f+i*.69f));
        arcadeHeart(x,y,4,i<hearts,collision.event.serial && i==hearts ? collision.elapsed : -1.f);
    }
    const float recharge=1-s.bellRemaining()/playerBellSeconds;
    arcadeFloatingBox({22,arcadeHeight-67.f,139,43},paper,1.f);
    arcadeKeyPrompt({45,arcadeHeight-45.f},"E");
    arcadeBody("Bell",65,arcadeHeight-59,ColorLerp(arcadeViolet,arcadeInk,recharge));
    DrawRectangleRounded({65,arcadeHeight-37.f,77,5},1.f,6,Fade(arcadeInk,.15f));
    if (recharge>0) DrawRectangleRounded({65,arcadeHeight-37.f,77*recharge,5},1.f,6,arcadeMint);
    if (s.mode() == RideMode::Class || s.mode() == RideMode::Lunch) {
        arcadePanel({22,125,236,73},paper);
        DrawText("SCORE",36,135,14,arcadeViolet);
        DrawText(TextFormat("%06d",s.score().points),36,152,34,arcadeInk);
        const int combo = std::clamp(s.score().combo, 1, 5);
        const std::string_view event = s.score().feedback;
        const bool pass = event == "CLOSE CALL!" || event == "NICE PASS!";
        const bool milestone = pass && (s.score().combo == 3 || s.score().combo == 5);
        const float crossing = firstJunctionPosition(s.mode(),campusJunctions[0]);
        const bool crossingWarning = crossing - s.player.z >= -5 && crossing - s.player.z <= 15 &&
                                     s.junctionSignal(crossing) != Signal::Go;
        const bool shout = (pass || event == "CLEAN CROSSING!" || event == "FULL SPEED!") &&
                           s.score().pulse > 1.10f && collision.elapsed > .58f && !urgent &&
                           !crossingWarning && !s.bumpSurprised() && s.result() == RouteResult::Riding;
        DrawText(TextFormat("x%d",combo),192,155,shout ? 27 : 23,arcadeViolet);
        if (shout) {
            const char* label = event == "CLOSE CALL!" ? "CLOSE CALL!" :
                                milestone ? TextFormat("COMBO x%d!",combo) :
                                event == "NICE PASS!" ? "NICE OVERTAKE!" : s.score().feedback;
            const float t = (1.55f-s.score().pulse)/.45f;
            comicBurst({173,241-12*t},label,23,arcadeGold,1.f-.23f*t);

        }

    }
    if (s.protection() > 0 && s.collisions() < 3) {
        const char* warning = s.collisions() == 2 ? "One hit left" : "Recovering";
        DrawRectangleRounded({static_cast<float>(width / 2 - 69), 82, 138, 30}, 0.5f, 8, paper);
        DrawText(warning, (width - MeasureText(warning, 18)) / 2, 88, 18, brick);
    }
    if (s.result() == RouteResult::Riding) {
        const char* notice = nullptr;
        if (s.mode() == RideMode::Lunch && s.protection() <= 0 && !urgent && !s.bumpSurprised()) {
            for (float bump : lunchBumps) {
                if (bump - s.player.z > .3f && bump - s.player.z < 14.f) notice = "SPEED BUMP   /   BRAKE";
            }
            for (float crossing : {lunchEarlyCrossing,lunchSecondCrossing,lunchJunction}) {
                if (crossing - s.player.z < 15.f && crossing - s.player.z > -1.f &&
                    s.junctionSignal(crossing) != Signal::Go)
                    notice = crossing == lunchJunction ? "CANTEEN CHAOS   /   CROSSING TRAFFIC" :
                                                         "CROSSING TRAFFIC";
            }
        }
        if (!notice && !endless && s.definition().metres - s.player.z <= 25) notice = "DESTINATION AHEAD";
        if (notice) {
            const int labelWidth = MeasureText(notice,17);
            DrawRectangleRounded({(width-labelWidth)*.5f-15,arcadeHeight-60.f,labelWidth+30.f,32},
                                 .35f,8,paper);
            DrawText(notice,(width-labelWidth)/2,arcadeHeight-53,17,arcadeInk);
        }
    }

}
