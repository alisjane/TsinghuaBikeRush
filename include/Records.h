#pragma once

#include "Campus.h"

#include <array>
#include <string>

struct RecordUpdate {
    bool highScore = false;
    bool bestTime = false;
    bool endless = false;
    explicit operator bool() const { return highScore || bestTime || endless; }
};

// Timed slots preserve the four legacy route indices. Positive Algebra time unlocks Lunch.
struct Records {
    std::array<float, 4> missionSeconds{};
    std::array<int, 4> missionScores{};
    std::array<char, 4> missionGrades{{'-', '-', '-', '-'}};
    float endlessMetres = 0;
    float endlessSeconds = 0;

    bool lunchUnlocked() const { return missionSeconds[0] > 0; }
    RecordUpdate update(RideMode mode, bool arrived, float seconds, float metres,
                        int finalScore = 0, char grade = '-');
    void clearPlayableMissions();
    bool save(const std::string& path) const;
    static Records load(const std::string& path);
};
