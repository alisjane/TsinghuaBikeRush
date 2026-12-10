#include "Records.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>

Records Records::load(const std::string& path) {
    Records records;
    std::ifstream input(path);
    std::string magic;
    int version = 0;
    if (!(input >> magic >> version) || magic != "BIKERUSH" || version != 1) return {};
    const auto readValue = [&](float& value) {
        return (input >> value) && std::isfinite(value) && value >= 0;
    };
    for (float& value : records.missionSeconds) if (!readValue(value)) return {};
    if (!readValue(records.endlessMetres) || !readValue(records.endlessSeconds)) return {};
    std::string extra;
    if (input >> extra) return {};
    return records;
}

bool Records::save(const std::string& path) const {
    const std::string temporary = path + ".tmp";
    std::ofstream output(temporary, std::ios::trunc);
    output << "BIKERUSH 1\n" << std::setprecision(9);
    for (float value : missionSeconds) output << value << '\n';
    output << endlessMetres << '\n' << endlessSeconds << '\n';
    output.close();
    if (!output) return false;
    std::error_code error;
    std::filesystem::rename(temporary, path, error);
    return !error;
}

bool Records::update(RideMode mode, bool arrived, float seconds, float metres) {
    if (!std::isfinite(seconds) || !std::isfinite(metres) || seconds <= 0 || metres < 0) return false;
    if (mode == RideMode::Endless) {
        const bool improved = metres > endlessMetres || seconds > endlessSeconds;
        if (metres > endlessMetres) endlessMetres = metres;
        if (seconds > endlessSeconds) endlessSeconds = seconds;
        return improved;
    }
    if (!arrived || mode == RideMode::Preview) return false;
    float& best = missionSeconds[static_cast<int>(mode) - 1];
    if (best > 0 && best <= seconds) return false;
    best = seconds;
    return true;
}
