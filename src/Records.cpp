#include "Records.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>

namespace {
bool validGrade(char grade) {
    return grade == 'S' || grade == 'A' || grade == 'B' || grade == 'C';
}
}

Records Records::load(const std::string& path) {
    Records records;
    std::ifstream input(path);
    std::string magic;
    int version = 0;
    if (!(input >> magic >> version) || magic != "BIKERUSH" || (version != 1 && version != 2)) return {};
    const auto readValue = [&](float& value) {
        return (input >> value) && std::isfinite(value) && value >= 0;
    };
    for (float& value : records.missionSeconds) if (!readValue(value)) return {};
    if (!readValue(records.endlessMetres) || !readValue(records.endlessSeconds)) return {};
    if (version == 2) {
        for (std::size_t i = 0; i < records.missionScores.size(); ++i) {
            int& score = records.missionScores[i];
            char& grade = records.missionGrades[i];
            if (!(input >> score >> grade) || score < 0 ||
                (score == 0 ? grade != '-' : !validGrade(grade) || records.missionSeconds[i] <= 0)) return {};
        }
    }
    std::string extra;
    if (input >> extra) return {};
    return records;
}

bool Records::save(const std::string& path) const {
    const std::string temporary = path + ".tmp";
    std::ofstream output(temporary, std::ios::trunc);
    output << "BIKERUSH 2\n" << std::setprecision(9);
    for (float value : missionSeconds) output << value << '\n';
    output << endlessMetres << '\n' << endlessSeconds << '\n';
    for (std::size_t i = 0; i < missionScores.size(); ++i)
        output << missionScores[i] << ' ' << missionGrades[i] << '\n';
    output.close();
    if (!output) return false;
    std::error_code error;
    std::filesystem::rename(temporary, path, error);
    if (!error) return true;
    std::filesystem::remove(temporary, error);
    return false;
}

RecordUpdate Records::update(RideMode mode, bool arrived, float seconds, float metres,
                             int finalScore, char grade) {
    if (!std::isfinite(seconds) || !std::isfinite(metres) || seconds <= 0 || metres < 0) return {};
    RecordUpdate update;
    if (mode == RideMode::Endless) {
        update.endless = metres > endlessMetres || seconds > endlessSeconds;
        if (metres > endlessMetres) endlessMetres = metres;
        if (seconds > endlessSeconds) endlessSeconds = seconds;
        return update;
    }
    const int index = static_cast<int>(mode) - 1;
    if (!arrived || index < 0 || index >= static_cast<int>(missionSeconds.size())) return {};
    float& best = missionSeconds[index];
    if (best == 0 || seconds < best) {
        best = seconds;
        update.bestTime = true;
    }
    if (finalScore > missionScores[index] && validGrade(grade)) {
        missionScores[index] = finalScore;
        missionGrades[index] = grade;
        update.highScore = true;
    }
    return update;
}
