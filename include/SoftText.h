#pragma once

// Draws rounded interface lettering from strokes so no font asset is needed.
#include "raylib.h"
#include <string_view>

// A small procedural monoline alphabet for interface labels and guide copy.
// Each pair is an x/y point on a 5 by 8 grid. Spaces lift the pen.
inline std::string_view softGlyph(char letter) {
    switch (letter) {
    case 'A': return "08 21 48  15 35";
    case 'B': return "08 01 31 42 43 34 04 34 45 47 38 08";
    case 'C': return "41 11 02 07 18 48";
    case 'D': return "08 01 21 42 47 28 08";
    case 'E': return "41 01 08 48  04 34";
    case 'F': return "41 01 08  04 34";
    case 'G': return "41 11 02 07 18 38 47 45 25";
    case 'H': return "01 08  41 48  04 44";
    case 'I': return "11 31  21 28  18 38";
    case 'J': return "11 41 47 38 18 07";
    case 'K': return "01 08  41 04 48";
    case 'L': return "01 08 48";
    case 'M': return "08 01 24 41 48";
    case 'N': return "08 01 48 41";
    case 'O': return "11 31 42 47 38 18 07 02 11";
    case 'P': return "08 01 31 42 43 34 04";
    case 'Q': return "11 31 42 47 38 18 07 02 11  36 49";
    case 'R': return "08 01 31 42 43 34 04  24 48";
    case 'S': return "41 11 02 03 14 34 45 47 38 08";
    case 'T': return "01 41  21 28";
    case 'U': return "01 07 18 38 47 41";
    case 'V': return "01 28 41";
    case 'W': return "01 18 25 38 41";
    case 'X': return "01 48  41 08";
    case 'Y': return "01 24 41  24 28";
    case 'Z': return "01 41 08 48";
    case 'a': return "44 33 13 04 07 18 38 47  43 48";
    case 'b': return "01 08  04 13 33 44 47 38 18 07";
    case 'c': return "43 13 04 07 18 48";
    case 'd': return "41 48  44 33 13 04 07 18 38 47";
    case 'e': return "05 45 44 33 13 04 07 18 38 47";
    case 'f': return "41 21 12 18  03 33";
    case 'g': return "44 33 13 04 06 17 37 46  43 48 39 19";
    case 'h': return "01 08  05 13 33 44 48";
    case 'i': return "21  23 28";
    case 'j': return "31  33 38 29 09";
    case 'k': return "01 08  43 06  25 48";
    case 'l': return "11 17 28 38";
    case 'm': return "08 03 13 24 28  24 33 44 48";
    case 'n': return "08 03  05 13 33 44 48";
    case 'o': return "13 33 44 47 38 18 07 04 13";
    case 'p': return "09 03  04 13 33 44 46 37 17 06";
    case 'q': return "49 43  44 33 13 04 06 17 37 46";
    case 'r': return "08 03  05 13 33";
    case 's': return "43 13 04 15 35 46 47 38 08";
    case 't': return "12 17 28 38  03 33";
    case 'u': return "03 07 18 38 47  43 48";
    case 'v': return "03 28 43";
    case 'w': return "03 18 25 38 43";
    case 'x': return "03 48  43 08";
    case 'y': return "03 07 18 38 47  43 48 39 19";
    case 'z': return "03 43 08 48";
    case '0': return "11 31 42 47 38 18 07 02 11";
    case '1': return "02 21 28  08 48";
    case '2': return "02 11 31 42 43 08 48";
    case '3': return "01 31 42 43 34 14 34 45 47 38 08";
    case '4': return "31 06 46  31 38";
    case '5': return "41 01 04 34 45 47 38 08";
    case '6': return "41 11 02 07 18 38 47 45 34 14 05";
    case '7': return "01 41 18";
    case '8': return "14 02 11 31 42 34 14 05 07 18 38 47 45 34";
    case '9': return "47 38 08  47 42 31 11 02 04 15 35 44";
    case '.': return "28";
    case ',': return "28 19";
    case ':': return "24  27";
    case '\'': return "21 12";
    case '/': return "41 08";
    case '?': return "02 11 31 42 43 24 25  28";
    case '!': return "21 26  28";
    case '-': return "05 45";
    case '+': return "25 29  07 47";
    default: return "";
    }
}

inline float softAdvance(char letter) {
    if (letter==' ') return 3.4f;
    if (letter=='i' || letter=='l' || letter=='.' || letter==',' || letter=='\'' || letter==':')
        return 4.6f;
    return 6.2f;
}

inline int softTextWidth(std::string_view text,int size) {
    float row=0, longest=0;
    for (char letter : text) {
        if (letter=='\n') {
            if (row>longest) longest=row;
            row=0;
        } else row+=softAdvance(letter);
    }
    return int((row>longest ? row : longest)*size/11.f);
}

inline void drawSoftText(std::string_view text,int x,int y,int size,Color color) {
    const float unit=size/11.f;
    const float stroke=unit*.99f;
    Vector2 cursor{float(x),float(y)};
    for (char letter : text) {
        if (letter=='\n') {
            cursor={float(x),cursor.y+size*1.24f};
            continue;
        }
        const auto glyph=softGlyph(letter);
        Vector2 previous{};
        bool joined=false;
        for (std::size_t i=0;i<glyph.size();) {
            if (glyph[i]==' ') {
                // One space separates points. Two start a new stroke.
                if (i+1<glyph.size() && glyph[i+1]==' ') joined=false;
                ++i;
                continue;
            }
            const Vector2 point{cursor.x+(glyph[i]-'0')*unit,cursor.y+(glyph[i+1]-'0')*unit};
            if (joined) DrawLineEx(previous,point,stroke,color);
            DrawCircleV(point,stroke*.5f,color);
            previous=point;
            joined=true;
            i+=2;
        }
        cursor.x+=softAdvance(letter)*unit;
    }
}
