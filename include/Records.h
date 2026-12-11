#pragma once

#include "Campus.h"

#include <array>
#include <string>

struct Records {
    std::array<float, 4> missionSeconds{};
    float endlessMetres = 0;
    float endlessSeconds = 0;

    bool lunchUnlocked() const { return missionSeconds[0] > 0; }
    bool update(RideMode mode, bool arrived, float seconds, float metres);
    bool save(const std::string& path) const;
    static Records load(const std::string& path);
};
