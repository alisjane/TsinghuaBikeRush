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
