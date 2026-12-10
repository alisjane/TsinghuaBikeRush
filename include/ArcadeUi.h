#pragma once

#include "raylib.h"

inline constexpr Color arcadeInk{54, 44, 89, 255};
inline constexpr Color arcadePaper{255, 248, 228, 255};
inline constexpr Color arcadeViolet{104, 78, 173, 255};
inline constexpr Color arcadeMint{159, 224, 193, 255};
inline constexpr Color arcadeGold{255, 214, 113, 255};

inline void arcadePanel(Rectangle box, Color fill = arcadePaper) {
    DrawRectangleRounded({box.x + 4, box.y + 8, box.width, box.height}, 0.26f, 12,
                         Fade(arcadeInk, 0.28f));
    DrawRectangleRounded(box, 0.26f, 12, fill);
    DrawRectangleRounded({box.x + 5, box.y + 5, box.width - 10, 10}, 0.86f, 8, Fade(WHITE, 0.55f));
}

inline void arcadeWord(const char* text, int x, int y, int size, Color fill = arcadeInk) {
    DrawText(text, x + 1, y + 2, size, Fade(arcadeInk, 0.28f));
    DrawText(text, x, y, size, fill);
}

inline Rectangle pauseButton() {
    return {GetScreenWidth() - 112.0f, 122, 90, 35};
}

inline Rectangle resultButton(int index) {
    return {GetScreenWidth() * .5f - 158 + index * 164, GetScreenHeight() * .5f + 52, 152, 38};
}

inline bool arcadeClicked(Rectangle bounds) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), bounds);
}

inline void arcadeButton(Rectangle bounds, const char* label, bool selected = false) {
    const bool active = selected || CheckCollisionPointRec(GetMousePosition(), bounds);
    DrawRectangleRounded(bounds, .36f, 8, active ? arcadeViolet : arcadePaper);
    DrawRectangleRoundedLinesEx(bounds, .36f, 8, 1.5f, arcadeViolet);
    DrawText(label, int(bounds.x + (bounds.width - MeasureText(label, 20)) * .5f),
             int(bounds.y + (bounds.height - 20) * .5f), 20, active ? WHITE : arcadeInk);
}

inline void pixelHeart(int x, int y, int scale, Color color) {
    constexpr const char* rows[]{"0110110", "1111111", "1111111",
                                 "0111110", "0011100", "0001000"};
    for (int row = 0; row < 6; ++row)
        for (int column = 0; column < 7; ++column)
            if (rows[row][column] == '1')
                DrawRectangle(x + column * scale, y + row * scale, scale, scale, color);
}
