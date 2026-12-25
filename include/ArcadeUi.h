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
// Drawing and hit testing use one logical canvas, including after window resizing.
inline constexpr int arcadeWidth = 1280;
inline constexpr int arcadeHeight = 720;
inline constexpr int arcadeBodySize = 22;

inline void arcadeBody(const char* text, int x, int y, Color color = arcadeInk) {
    drawSoftText(text, x, y, arcadeBodySize, color);
}

inline void arcadeBodyCentered(const char* text, float x, int y, Color color = arcadeInk) {
    arcadeBody(text, int(x - softTextWidth(text, arcadeBodySize) * .5f), y, color);
}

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
inline int arcadePressedKey = KEY_NULL;
inline bool arcadeKeyCommitted = false;

inline void arcadeCancelPress() {
    arcadePointerArmed = false;
    arcadePressedKey = KEY_NULL;
    arcadeKeyCommitted = false;
}

inline void arcadeReadPointer() {
    static Vector2 previous{-1,-1};
    const Vector2 p = arcadePointer();
    const bool pointerPress = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    arcadePointerMoved = pointerPress || std::abs(p.x-previous.x) > .2f || std::abs(p.y-previous.y) > .2f;
    previous = p;
    arcadeKeyCommitted = false;
    if (!IsWindowFocused()) {
        arcadeCancelPress();
        return;
    }
    const bool enter = IsKeyPressed(KEY_ENTER);
    const bool space = IsKeyPressed(KEY_SPACE);
    if (arcadePressedKey == KEY_NULL && (enter || space)) {
        arcadePointerArmed = false;
        arcadePressedKey = enter ? KEY_ENTER : KEY_SPACE;
    } else if (arcadePressedKey != KEY_NULL && !IsKeyDown(arcadePressedKey)) {
        arcadePressedKey = KEY_NULL;
        arcadeKeyCommitted = true;
    }
    if (pointerPress) {
        arcadeCancelPress();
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

inline float arcadeFocusAmount(Rectangle box, bool focused) {
    struct Focus {
        Rectangle box{};
        double seen = -1;
        float amount = 0;
    };
    static std::array<Focus, 40> buttons{};
    const double now = GetTime();
    auto entry = std::find_if(buttons.begin(),buttons.end(),[&](const Focus& button) {
        return button.box.x == box.x && button.box.y == box.y &&
               button.box.width == box.width && button.box.height == box.height;
    });
    if (entry == buttons.end()) {
        entry = std::min_element(buttons.begin(),buttons.end(),[](const Focus& a, const Focus& b) {
            return a.seen < b.seen;
        });
        *entry = {box,now,0};
    }
    const double elapsed = now-entry->seen;
    if (elapsed > .25) entry->amount = 0;
    const float dt = float(std::min(elapsed,.12));
    entry->amount = std::clamp(entry->amount+(focused ? dt : -dt)/.12f,0.f,1.f);
    entry->seen = now;
    const float t = entry->amount;
    return t*t*(3.f-2.f*t);
}

inline void arcadeKeyPrompt(Vector2 center,const char* key,int size = 13) {
    const bool enter = std::string_view(key) == "Enter";
    const float radius = enter ? 15.f : std::max(13.f,MeasureText(key,size)*.5f+3);
    DrawCircleV(center,radius,arcadeInk);
    if (enter) arcadeIcon(UiIcon::Return,center,arcadePaper);
    else DrawText(key,int(center.x-MeasureText(key,size)*.5f),int(center.y-size*.5f),size,arcadePaper);
}

template <typename Bounds>
float arcadeReflow(int index, int focus, Bounds bounds, float distance) {
    if (focus < 0 || index == focus) return 0;
    return (index < focus ? -distance : distance) * arcadeFocusAmount(bounds(focus), true);
}

inline void arcadeIconPrompt(Vector2 center,UiIcon icon,const char* label) {
    DrawCircleV({center.x,center.y+2},17,Fade(arcadeInk,.18f));
    DrawCircleV(center,17,arcadePaper);
    arcadeIcon(icon,center,arcadeInk);
    drawSoftText(label,int(center.x+26),int(center.y-9),22,arcadeInk);
}

inline void arcadeButton(Rectangle bounds, const char* label, bool selected = false,
                         UiIcon icon = UiIcon::None, bool enabled = true, bool primary = false,
                         const char* key = nullptr, Color primaryTone = arcadeMint,
                         bool ticket = false, Vector2 offset = {}) {
    const bool focused = enabled && (selected || (!*label && icon == UiIcon::Pause &&
                         IsWindowFocused() && CheckCollisionPointRec(arcadePointer(),bounds)));
    const bool held = enabled && ((arcadeHeld(bounds) && CheckCollisionPointRec(arcadePointer(),bounds)) ||
                      (selected && arcadePressedKey != KEY_NULL));
    const float expansion = arcadeFocusAmount(bounds,focused);
    const float width = std::min(40.f,bounds.width*.20f)*expansion - (held ? 5.f : 0.f);
    const float height = 12.f*expansion - (held ? 4.f : 0.f);
    bounds.x += offset.x - width*.5f;
    bounds.y += offset.y - height*.5f + (held ? 2.f : 0.f);
    bounds.width += width;
    bounds.height += height;

    const Color fill = !enabled ? Color{223,217,232,255} : primary ? primaryTone : arcadePaper;
    const Color text = held ? arcadePaper : !enabled ? Color{100,89,121,255} : arcadeInk;
    const auto face = [&](float inset, float down, Color color) {
        const Rectangle shape{bounds.x+inset,bounds.y+inset+down,bounds.width-2*inset,bounds.height-2*inset};
        if (ticket) arcadeAngled(shape,7,color);
        else DrawRectangleRounded(shape,1.f,12,color);
    };
    if (held) {
        face(0,0,arcadeViolet);
        face(3,0,arcadePaper);
        face(5,0,arcadeViolet);
    } else {
        face(0,4,Fade(arcadeInk,.19f));
        if (focused) face(0,0,arcadeViolet);
        face(focused ? 2 : 0,0,fill);
    }
    const int textWidth = softTextWidth(label,arcadeBodySize);
    const bool hasIcon = icon != UiIcon::None;
    const float leading = key ? 38.f : hasIcon && textWidth ? 22.f : 0.f;
    const float start = bounds.x + (bounds.width - textWidth - leading) / 2;
    const float y = bounds.y + bounds.height / 2;
    if (key) arcadeKeyPrompt({start+15,y},key);
    else if (hasIcon) arcadeIcon(icon,{icon == UiIcon::Next ? start+textWidth+12 :
                                textWidth ? start+7 : bounds.x+bounds.width/2,y},text);
    arcadeBody(label,int(start+(icon == UiIcon::Next && !key ? 0 : leading)),int(y-10),text);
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
