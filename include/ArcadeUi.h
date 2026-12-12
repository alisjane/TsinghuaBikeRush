#pragma once

#include "raylib.h"

#include <algorithm>
#include <array>
#include <string_view>

inline constexpr Color arcadeInk{54, 44, 89, 255};
inline constexpr Color arcadePaper{255, 248, 228, 255};
inline constexpr Color arcadeViolet{104, 78, 173, 255};
inline constexpr Color arcadeMint{159, 224, 193, 255};
inline constexpr Color arcadeGold{255, 214, 113, 255};

inline void arcadePanel(Rectangle box, Color fill = arcadePaper) {
    DrawRectangleRounded({box.x + 4, box.y + 8, box.width, box.height}, 0.26f, 12,
                         Fade(arcadeInk, 0.28f));
    DrawRectangleRounded(box, 0.26f, 12, fill);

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
    return {GetScreenWidth() - 72.0f, 122, 50, 33};
}

inline Rectangle resultButton(int index) {
    return {GetScreenWidth() * .5f - 188 + index * 193, GetScreenHeight() - 106.f, 181, 48};
}

inline Vector2 arcadePressPosition{};
inline bool arcadePointerArmed = false;

inline void arcadeReadPointer() {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        arcadePressPosition = GetMousePosition();
        arcadePointerArmed = true;
    }
}

inline bool arcadeClicked(Rectangle bounds) {
    return arcadePointerArmed && IsMouseButtonReleased(MOUSE_BUTTON_LEFT) &&
           CheckCollisionPointRec(arcadePressPosition, bounds) &&
           CheckCollisionPointRec(GetMousePosition(), bounds);
}

inline bool arcadeHeld(Rectangle bounds) {
    return arcadePointerArmed && IsMouseButtonDown(MOUSE_BUTTON_LEFT) &&
           CheckCollisionPointRec(arcadePressPosition, bounds);
}

enum class UiIcon { None, Back, Next, Home, Pin, Clock, Pause, Lock, Play, Retry, Book, Trophy, Exit };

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

inline void arcadeButton(Rectangle bounds, const char* label, bool selected = false,
                         UiIcon icon = UiIcon::None, bool enabled = true, bool primary = false) {
    const bool hover = enabled && CheckCollisionPointRec(GetMousePosition(), bounds);
    const bool pressed = (hover && arcadeHeld(bounds)) ||
                         (selected && enabled && (IsKeyDown(KEY_ENTER) || IsKeyDown(KEY_SPACE)));
    const float highlight = arcadeHover(bounds,label,hover);
    const Color base = primary ? arcadeGold : arcadePaper;
    const Color fill = !enabled ? Color{219,215,230,255} :
                       pressed ? ColorLerp(base,arcadeViolet,.26f) : ColorLerp(base,WHITE,highlight*.24f);
    const Color text = !enabled ? Color{100,89,121,255} : arcadeInk;
    constexpr float rounding = .30f;
    DrawRectangleRounded({bounds.x,bounds.y+5,bounds.width,bounds.height},rounding,8,Fade(arcadeInk,.62f));
    bounds.y += pressed ? 3.f : -2.f*highlight;
    DrawRectangleRounded(bounds,rounding,8,fill);
    DrawRectangleRoundedLinesEx(bounds,rounding,8,selected ? 3.f : 1.6f,arcadeViolet);
    if (selected && !pressed) {
        DrawRectangleRoundedLinesEx({bounds.x+5,bounds.y+4,bounds.width-10,bounds.height-8},
                                    rounding,8,1.f,arcadeViolet);
        DrawCircle(int(bounds.x+12),int(bounds.y+bounds.height/2),2.5f,arcadeViolet);
    }
    const int textWidth = MeasureText(label,20);
    const bool hasIcon = icon != UiIcon::None;
    const float start = bounds.x + (bounds.width - textWidth - (hasIcon && textWidth ? 22 : 0)) / 2;
    const float y = bounds.y + bounds.height / 2;
    if (hasIcon) arcadeIcon(icon,{icon == UiIcon::Next ? start+textWidth+12 :
                                textWidth ? start+7 : bounds.x+bounds.width/2,y},text);
    DrawText(label,int(start+(hasIcon && icon != UiIcon::Next ? 22 : 0)),int(y-10),20,text);
}

inline void keycap(Rectangle box, const char* text, int size = 17) {
    DrawRectangleRounded({box.x,box.y+4,box.width,box.height},.22f,8,{171,151,209,255});
    DrawRectangleRounded(box,.22f,8,{239,231,255,255});
    DrawRectangleRoundedLinesEx(box,.22f,8,1,arcadeViolet);
    DrawText(text,int(box.x+(box.width-MeasureText(text,size))/2),
             int(box.y+(box.height-size)/2),size,arcadeInk);
}

inline void pixelHeart(int x, int y, int scale, Color color, bool broken = false, int spread = 0) {
    constexpr const char* rows[]{"0110110", "1111111", "1111111",
                                 "0111110", "0011100", "0001000"};
    for (int row = 0; row < 6; ++row)
        for (int column = 0; column < 7; ++column)
            if (rows[row][column] == '1') {
                // A jagged split leaves two independently moving pixel fragments.
                const int crack = row % 2 == 0 ? 3 : 4;
                if (broken && column == crack) continue;
                const int fragment = column < crack ? -spread : spread;
                DrawRectangle(x + column * scale + fragment, y + row * scale,
                              scale, scale, color);
            }
}
