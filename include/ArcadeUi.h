#pragma once

#include "raylib.h"
#include "SoftText.h"
#include "rlgl.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

inline constexpr Color arcadeInk{54, 44, 89, 255};
inline constexpr Color arcadePaper{255, 248, 228, 255};
inline constexpr Color arcadeViolet{104, 78, 173, 255};
inline constexpr Color arcadeMint{159, 224, 193, 255};
inline constexpr Color arcadeGold{255, 214, 113, 255};
inline constexpr Color arcadeLilac{222, 198, 239, 255};
inline constexpr Color arcadePink{239, 149, 179, 255};
inline constexpr Color bookBlue{201, 216, 239, 255};
inline constexpr Color recordsMint{200, 228, 213, 255};
inline constexpr int arcadeWidth = 1280;
inline constexpr int arcadeHeight = 720;

// Use a logical canvas for letterboxed windows. Preview textures temporarily
// suspend this target and restore it after rendering the 3D model.
inline RenderTexture2D arcadeCanvas{};
inline bool arcadeCanvasActive = false;
inline Rectangle arcadeViewport() {
    const float scale = std::max(.001f,std::min(float(GetScreenWidth()) / arcadeWidth,
                                               float(GetScreenHeight()) / arcadeHeight));
    return {(GetScreenWidth()-arcadeWidth*scale)/2, (GetScreenHeight()-arcadeHeight*scale)/2,
            arcadeWidth*scale, arcadeHeight*scale};
}

inline void beginArcadeCanvas() {
    if (GetScreenWidth() == arcadeWidth && GetScreenHeight() == arcadeHeight) return;
    if (!arcadeCanvas.id) {
        arcadeCanvas = LoadRenderTexture(arcadeWidth, arcadeHeight);
        SetTextureFilter(arcadeCanvas.texture,TEXTURE_FILTER_BILINEAR);
    }
    arcadeCanvasActive = arcadeCanvas.id != 0;
    if (arcadeCanvasActive) BeginTextureMode(arcadeCanvas);
}

inline void endArcadeCanvas() {
    if (!arcadeCanvasActive) return;
    EndTextureMode();
    ClearBackground(arcadeInk);
    DrawTexturePro(arcadeCanvas.texture,{0,0,arcadeWidth,-arcadeHeight},arcadeViewport(),{},0,WHITE);
    arcadeCanvasActive = false;
}

inline void beginArcadePreview(RenderTexture2D target) {
    if (arcadeCanvasActive) EndTextureMode();
    BeginTextureMode(target);
}

inline void endArcadePreview() {
    EndTextureMode();
    if (arcadeCanvasActive) BeginTextureMode(arcadeCanvas);
}

inline Vector2 arcadePointer() {
    const Vector2 p = GetMousePosition();
    const Rectangle view = arcadeViewport();
    return {(p.x-view.x)*arcadeWidth/view.width, (p.y-view.y)*arcadeHeight/view.height};
}

inline Vector2 arcadeProject(Vector3 position, Camera3D camera) {
    return GetWorldToScreenEx(position,camera,arcadeWidth,arcadeHeight);
}

inline void arcadeQuad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color color) {
    DrawTriangle(a,c,b,color);
    DrawTriangle(a,d,c,color);
}

inline void arcadeAngled(Rectangle box, float slant, Color color) {
    arcadeQuad({box.x+slant,box.y},{box.x+box.width+slant,box.y},
               {box.x+box.width-slant,box.y+box.height},{box.x-slant,box.y+box.height},color);
}

inline void arcadeBicycle(Vector2 center, float unit, Color color) {
    const Vector2 back{center.x-unit,center.y}, front{center.x+unit,center.y};
    const Vector2 pedal{center.x-.20f*unit,center.y+.08f*unit};
    const Vector2 seat{center.x-.56f*unit,center.y-.76f*unit};
    const Vector2 bars{center.x+.63f*unit,center.y-1.02f*unit};
    const float stroke=std::max(1.f,unit*.13f);
    DrawRing(back,unit*.49f,unit*.61f,0,360,14,color);
    DrawRing(front,unit*.49f,unit*.61f,0,360,14,color);
    DrawLineEx(back,seat,stroke,color);
    DrawLineEx(back,pedal,stroke,color);
    DrawLineEx(pedal,seat,stroke,color);
    DrawLineEx(pedal,{center.x+.72f*unit,center.y-.49f*unit},stroke,color);
    DrawLineEx(seat,{center.x+.72f*unit,center.y-.49f*unit},stroke,color);
    DrawLineEx(front,bars,stroke,color);
    DrawLineEx({seat.x-.28f*unit,seat.y},{seat.x+.20f*unit,seat.y},stroke,color);
    DrawLineEx(bars,{bars.x+.35f*unit,bars.y},stroke,color);
}

inline void arcadePattern(float opacity = .13f) {
    constexpr int tile = 118;
    for (int y=32;y<arcadeHeight+tile;y+=tile)
        for (int x=32-(y/tile%2)*tile/2;x<arcadeWidth+tile;x+=tile)
            arcadeBicycle({float(x),float(y)},22,Fade(arcadeViolet,opacity));
}

inline void arcadeFloatingBox(Rectangle box, Color fill, float rounding) {
    DrawRectangleRounded({box.x+1,box.y+4,box.width,box.height},rounding,12,Fade(arcadeInk,.19f));
    DrawRectangleRounded(box,rounding,12,fill);
}

inline void arcadePanel(Rectangle box, Color fill = arcadePaper) {
    arcadeFloatingBox(box,fill,.26f);
}

inline void arcadeSelection(Vector2 at, Color color = arcadeViolet) {
    DrawCircleV(at,5,color);
}

inline void arcadeWord(const char* text, int x, int y, int size, Color fill = arcadeInk) {
    DrawText(text, x + 1, y + 2, size, Fade(arcadeInk, 0.28f));
    DrawText(text, x, y, size, fill);
}

inline void dimensionalWord(const char* label, Vector2 center, int size, Color fill) {
    const int x = int(center.x - MeasureText(label,size)/2.f);
    const int y = int(center.y - size/2.f);
    for (int depth : {9,6,3}) DrawText(label,x+depth,y+depth,size,depth==9 ? arcadeInk : arcadeViolet);
    for (int dx : {-2,0,2})
        for (int dy : {-2,0,2}) DrawText(label,x+dx,y+dy,size,arcadeInk);
    DrawText(label,x,y,size,fill);
}

inline void arcadeRibbon(Rectangle box, const char* label, Color fill, int size = 28) {
    const float middle = box.y+box.height*.5f;
    for (float x : {box.x,box.x+box.width}) {
        const float inward = x==box.x ? 1.f : -1.f;
        Vector2 top{x,middle-17}, bottom{x,middle+25}, inside{x+inward*30,middle+12};
        if (inward < 0) std::swap(top,bottom);
        DrawTriangle(top,bottom,inside,arcadeViolet);
    }
    arcadePanel({box.x+12,box.y,box.width-24,box.height},fill);
    DrawText(label,int(box.x+(box.width-MeasureText(label,size))/2),int(middle-size/2),size,arcadeInk);
}

inline Rectangle pauseButton() {
    return {arcadeWidth - 76.f, 165, 54, 34};
}

inline Rectangle resultButton(int index, bool rescue = false, bool withContinue = false) {
    const float left = rescue ? arcadeWidth*.5f+82 : arcadeWidth*.5f-(withContinue ? 294 : 195);
    return {left + index*198,
            rescue ? arcadeHeight-106.f : arcadeHeight-170.f, 182, 48};
}

inline Vector2 arcadePressPosition{};
inline bool arcadePointerArmed = false;
inline bool arcadePointerMoved = false;

inline void arcadeReadPointer() {
    static Vector2 previous{-1,-1};
    const Vector2 p = arcadePointer();
    arcadePointerMoved = std::abs(p.x-previous.x) > .2f || std::abs(p.y-previous.y) > .2f;
    previous = p;
    if (!IsWindowFocused()) {
        arcadePointerArmed=false;
        return;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        arcadePressPosition = p;
        arcadePointerArmed = true;
    }
}

inline bool arcadeClicked(Rectangle bounds) {
    return arcadePointerArmed && IsMouseButtonReleased(MOUSE_BUTTON_LEFT) &&
           CheckCollisionPointRec(arcadePressPosition, bounds) &&
           CheckCollisionPointRec(arcadePointer(), bounds);
}

inline bool arcadeHeld(Rectangle bounds) {
    return arcadePointerArmed && IsMouseButtonDown(MOUSE_BUTTON_LEFT) &&
           CheckCollisionPointRec(arcadePressPosition, bounds);
}

enum class UiIcon { None, Back, Next, Home, Pin, Clock, Pause, Lock, Play, Retry, Book, Trophy, Exit, Return };

inline void arcadeIcon(UiIcon icon, Vector2 c, Color color) {
    const int x = int(c.x), y = int(c.y);
    switch (icon) {
    case UiIcon::Back:
    case UiIcon::Next: {
        const float side = icon == UiIcon::Back ? -1.f : 1.f;
        DrawLineEx({c.x-side*3,c.y-6},{c.x+side*3,c.y},2.5f,color);
        DrawLineEx({c.x+side*3,c.y},{c.x-side*3,c.y+6},2.5f,color);
        break;
    }
    case UiIcon::Return:
        DrawLineEx({c.x+7,c.y-6},{c.x+7,c.y+2},2.5f,color);
        DrawLineEx({c.x+7,c.y+2},{c.x-7,c.y+2},2.5f,color);
        DrawLineEx({c.x-7,c.y+2},{c.x-3,c.y-2},2.5f,color);
        DrawLineEx({c.x-7,c.y+2},{c.x-3,c.y+6},2.5f,color);
        break;
    case UiIcon::Home:
        DrawTriangle({c.x,c.y-8},{c.x-9,c.y},{c.x+9,c.y},color);
        DrawRectangle(x-6,y,12,7,color);
        break;
    case UiIcon::Pin:
        DrawCircle(x,y-3,5.5f,color);
        DrawTriangle({c.x-5,c.y-1},{c.x,c.y+8},{c.x+5,c.y-1},color);
        DrawCircle(x,y-3,2,arcadePaper);
        break;
    case UiIcon::Clock:
        DrawCircleLines(x,y,7,color);
        DrawLine(x,y,x,y-4,color);
        DrawLine(x,y,x+3,y+2,color);
        break;
    case UiIcon::Pause:
        DrawRectangle(x-7,y-7,5,14,color);
        DrawRectangle(x+2,y-7,5,14,color);
        break;
    case UiIcon::Lock:
        DrawRectangleLines(x-4,y-8,8,9,color);
        DrawRectangle(x-7,y-2,14,10,color);
        break;
    case UiIcon::Play:
        DrawTriangle({c.x-6,c.y-8},{c.x-6,c.y+8},{c.x+8,c.y},color);
        break;
    case UiIcon::Retry:
        DrawRing(c,5,7,30,330,14,color);
        DrawTriangle({c.x+2,c.y-8},{c.x+1,c.y-2},{c.x+8,c.y-4},color);
        break;
    case UiIcon::Book:
        DrawRectangleLines(x-9,y-6,18,12,color);
        DrawLine(x,y-6,x,y+6,color);
        break;
    case UiIcon::Trophy:
        DrawRectangle(x-6,y-7,12,8,color);
        DrawRectangle(x-1,y+1,2,6,color);
        DrawRectangle(x-5,y+6,10,2,color);
        break;
    case UiIcon::Exit:
        DrawRectangleLines(x-8,y-7,8,14,color);
        DrawLineEx({c.x-2,c.y},{c.x+8,c.y},2,color);
        break;
    case UiIcon::None: break;
    }
}

inline float arcadeHover(Rectangle box, std::string_view label, bool hovered) {
    struct Hover {
        Rectangle box{};
        std::string_view label;
        double seen = -1;
        float amount = 0;
    };
    static std::array<Hover, 28> buttons{};
    const double now = GetTime();
    auto entry = std::find_if(buttons.begin(),buttons.end(),[&](const Hover& button) {
        return button.label == label && button.box.x == box.x && button.box.y == box.y &&
               button.box.width == box.width && button.box.height == box.height;
    });
    if (entry == buttons.end()) {
        entry = std::min_element(buttons.begin(),buttons.end(),[](const Hover& a, const Hover& b) {
            return a.seen < b.seen;
        });
        *entry = {box,label,now,0};
    }
    const float dt = float(std::clamp(now-entry->seen,0.0,.12));
    entry->amount = std::clamp(entry->amount+(hovered ? dt : -dt)/.12f,0.f,1.f);
    entry->seen = now;
    return entry->amount;
}

inline void arcadeKeyPrompt(Vector2 center,const char* key,int size = 13) {
    const bool enter = std::string_view(key) == "Enter";
    const float radius = enter ? 15.f : std::max(13.f,MeasureText(key,size)*.5f+3);
    DrawCircleV(center,radius,arcadeInk);
    if (enter) arcadeIcon(UiIcon::Return,center,arcadePaper);
    else DrawText(key,int(center.x-MeasureText(key,size)*.5f),int(center.y-size*.5f),size,arcadePaper);
}

struct ArcadeButtonStyle {
    float shift;
    Color fill;
};

inline ArcadeButtonStyle arcadeButtonStyle(Rectangle bounds,const char* label, bool selected,
                                           bool enabled, Color base, Color focus) {
    const bool hover = enabled && CheckCollisionPointRec(arcadePointer(),bounds);
    const bool pressed = (hover && arcadeHeld(bounds)) ||
                         (selected && enabled && (IsKeyDown(KEY_ENTER) || IsKeyDown(KEY_SPACE)));
    const float highlight = arcadeHover(bounds,label,hover);
    return {pressed ? 3.f : -2.f*highlight,
            !enabled ? Color{219,215,230,255} : pressed ? ColorLerp(base,arcadeViolet,.16f) :
            ColorLerp(selected ? focus : base,WHITE,highlight*.24f)};
}

inline void arcadeTicket(Rectangle box,const char* label,bool selected,float lift) {
    const auto style=arcadeButtonStyle(box,label,selected,true,arcadePaper,{255,230,151,255});
    box.y+=lift+style.shift;
    arcadeAngled({box.x+1,box.y+4,box.width,box.height},7,Fade(arcadeInk,.21f));
    arcadeAngled(box,7,style.fill);
    drawSoftText(label,int(box.x+(box.width-softTextWidth(label,24))/2),int(box.y+11),24,arcadeInk);
}

inline void arcadeIconPrompt(Vector2 center,UiIcon icon,const char* label) {
    DrawCircleV({center.x,center.y+2},17,Fade(arcadeInk,.18f));
    DrawCircleV(center,17,arcadePaper);
    arcadeIcon(icon,center,arcadeInk);
    drawSoftText(label,int(center.x+26),int(center.y-9),22,arcadeInk);
}

inline void arcadeButton(Rectangle bounds, const char* label, bool selected = false,
                         UiIcon icon = UiIcon::None, bool enabled = true, bool primary = false,
                         const char* key = nullptr, Color primaryTone = arcadeMint) {
    const Color base = primary ? primaryTone : arcadePaper;
    const auto style=arcadeButtonStyle(bounds,label,selected,enabled,base,
                                      ColorLerp(base,arcadeLilac,.56f));
    const Color text = !enabled ? Color{100,89,121,255} : arcadeInk;
    bounds.y+=style.shift;
    arcadeFloatingBox(bounds,style.fill,1.f);
    if (selected && enabled) arcadeSelection({bounds.x+13,bounds.y+bounds.height/2});
    const int textWidth = softTextWidth(label,21);
    const bool hasIcon = icon != UiIcon::None;
    const float leading = key ? 38.f : hasIcon && textWidth ? 22.f : 0.f;
    const float start = bounds.x + (bounds.width - textWidth - leading) / 2;
    const float y = bounds.y + bounds.height / 2;
    if (key) arcadeKeyPrompt({start+15,y},key);
    else if (hasIcon) arcadeIcon(icon,{icon == UiIcon::Next ? start+textWidth+12 :
                                textWidth ? start+7 : bounds.x+bounds.width/2,y},text);
    drawSoftText(label,int(start+(icon == UiIcon::Next && !key ? 0 : leading)),int(y-9),21,text);
}

inline void keycap(Rectangle box, const char* text, int size = 17) {
    DrawRectangleRounded({box.x,box.y+4,box.width,box.height},.22f,8,{171,151,209,255});
    DrawRectangleRounded(box,.22f,8,{239,231,255,255});
    DrawRectangleRoundedLinesEx(box,.22f,8,1,arcadeViolet);
    DrawText(text,int(box.x+(box.width-MeasureText(text,size))/2),
             int(box.y+(box.height-size)/2),size,arcadeInk);
}

inline void pixelHeart(int x, int y, int scale, Color color, bool broken = false, int spread = 0,
                       int drop = 0) {
    constexpr const char* rows[]{"0110110", "1111111", "1111111",
                                 "0111110", "0011100", "0001000"};
    for (int row = 0; row < 6; ++row)
        for (int column = 0; column < 7; ++column)
            if (rows[row][column] == '1') {
                // A jagged split leaves two independently moving pixel fragments.
                const int crack = row % 2 == 0 ? 3 : 4;
                if (broken && column == crack) continue;
                const int fragment = column < crack ? -spread : spread;
                const int offsetY = !broken ? 0 : column < crack ? drop : drop/2;
                DrawRectangle(x + column * scale + fragment, y + row * scale + offsetY,
                              scale, scale, color);
            }
}


inline void arcadeHeart(int x,int y,int scale,bool full,float age) {
    constexpr Color heart{218,67,118,255};
    constexpr Color empty{150,143,173,255};
    if (age>=0 && age<.58f) {
        const float t=std::clamp((age-.13f)/.45f,0.f,1.f);
        pixelHeart(x,y,scale,Fade(empty,t));
        pixelHeart(x,y,scale,Fade(heart,1-t),t>0,int(4*scale*t),int(3.75f*scale*t));
        for (int chip=0;chip<3 && t>0;++chip)
            DrawRectangle(x+3*scale+int((chip-1)*10*scale*t),y+int((chip+2)*2.5f*scale*t),
                          scale,scale,Fade(heart,1-t));
    } else {
        pixelHeart(x+1,y+2,scale,Fade(arcadeInk,.24f));
        pixelHeart(x,y,scale,full ? heart : empty);
    }
}
