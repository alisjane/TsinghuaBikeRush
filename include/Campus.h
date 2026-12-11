#pragma once

#include <array>

enum class Zone { Residence, Teaching, Gate, Qingfen, Zijing, Auditorium, Sports, Avenue, Intersection, Library, AcademicPlaza };
enum class RideMode { Preview, Class, Lunch, Crossing, Dinner, Endless };

struct Route {
    const char* title;
    Zone destination;
    int metres;
    int seconds;
    int startBlock;
    const char* story;
    const char* success;
};

inline constexpr int campusBlockMetres = 24;
inline constexpr std::array<Zone, 32> campusBlocks{{
    Zone::Residence, Zone::Residence, Zone::Residence, Zone::Residence,
    Zone::Sports, Zone::Sports, Zone::Avenue, Zone::Intersection,
    Zone::Avenue, Zone::Avenue, Zone::Auditorium, Zone::Avenue,
    Zone::Zijing, Zone::Zijing, Zone::Zijing, Zone::Avenue,
    Zone::Gate, Zone::Avenue, Zone::Intersection, Zone::Library,
    Zone::Teaching, Zone::Teaching, Zone::Teaching, Zone::Teaching,
    Zone::AcademicPlaza, Zone::Avenue, Zone::Intersection, Zone::Avenue,
    Zone::Qingfen, Zone::Qingfen, Zone::Qingfen, Zone::Qingfen
}};

inline constexpr int campusIndex(int block) {
    constexpr int count = static_cast<int>(campusBlocks.size());
    return (block % count + count) % count;
}

inline constexpr int arrivalDistance(int start, int destination, int offset) {
    return campusIndex(destination - start) * campusBlockMetres + offset;
}

inline constexpr std::array<int, 12> algebraBlocks{{0, 1, 2, 4, 5, 6, 7, 17, 19, 20, 21, 22}};
inline constexpr int teachingEntranceOffset = 11;
// The route travels along +Z, so the rider's right is world -X.
inline constexpr int teachingSide = -1;
inline constexpr float teachingDropOffX = teachingSide * 4.08f;
inline constexpr float teachingEntranceX = teachingSide * 8.47f;
inline constexpr int algebraArrival = (algebraBlocks.size() - 1) * campusBlockMetres + teachingEntranceOffset;

inline constexpr std::array<Route, 6> campusRoutes{{
    {"Residence Ride", Zone::Residence, 540, 90, 0,
     "Warm up on a practice ride.", "Practice complete!"},
    {"Late for Linear Algebra!", Zone::Teaching, algebraArrival, 55, 0,
     "You overslept. Your professor is already taking attendance.",
     "Just in time! Now explain eigenvalues."},
    {"The Lunch Rush", Zone::Qingfen, arrivalDistance(15, 31, 9), 60, 15,
     "Your lecture has ended. So has everyone else's.",
     "Lunch secured!"},
    {"Don't Keep Them Waiting", Zone::Gate, arrivalDistance(22, 16, 14), 90, 22,
     "Your friends are at the Second Gate. You said you were almost there.",
     "Picture perfect!"},
    {"Dinner Emergency", Zone::Zijing, arrivalDistance(24, 14, 9), 75, 24,
     "Lectures are over. Dinner service nearly is, too.",
     "Dinner saved!"},
    {"Endless Ride", Zone::Residence, 0, 0, 0,
     "See how far you can ride across campus.", ""}
}};

inline constexpr const Route& campusRoute(RideMode mode) {
    return campusRoutes[static_cast<int>(mode)];
}

inline constexpr const char* zoneName(Zone zone) {
    constexpr const char* names[]{"Zijing Residence", "Sixth Teaching Building", "Second Gate",
                                  "Qingfen Canteen", "Zijing Canteen", "Great Auditorium",
                                  "Zijing Sports Courts", "Campus Avenue", "Campus Intersection",
                                  "Tsinghua University Main Library", "Academic Plaza"};
    return names[static_cast<int>(zone)];
}

inline constexpr int worldBlock(RideMode mode, int localBlock) {
    if (mode == RideMode::Class && localBlock >= 0 && localBlock < static_cast<int>(algebraBlocks.size()))
        return algebraBlocks[localBlock];
    if (mode == RideMode::Class && localBlock >= static_cast<int>(algebraBlocks.size()))
        return campusIndex(23 + localBlock - static_cast<int>(algebraBlocks.size()));
    return campusIndex(campusRoute(mode).startBlock + localBlock);
}

inline constexpr Zone zoneAt(RideMode mode, int localBlock) {
    return campusBlocks[worldBlock(mode, localBlock)];
}

enum class JunctionLayout { Residential, Library, Dining };
enum class Signal { Go, Prepare, Stop };

struct Junction {
    JunctionLayout layout;
    int block;
    float centre;
    const char* name;
};

inline constexpr std::array<Junction, 3> campusJunctions{{
    {JunctionLayout::Residential, 7, 12.0f, "Residence Crossroads"},
    {JunctionLayout::Library, 18, 14.0f, "Library T-Junction"},
    {JunctionLayout::Dining, 26, 10.0f, "Canteen Junction"}
}};

enum class LandmarkId { Residence, Sports, ZijingField, Auditorium, ZijingCanteen, SecondGate, MainLibrary,
                        TeachingSix, AcademicPlaza, QingfenCanteen };
struct Landmark { LandmarkId id; int block; };
inline constexpr int mainLibraryBlock = 19;
inline constexpr std::array<Landmark, 10> campusLandmarks{{
    {LandmarkId::Residence, 0}, {LandmarkId::Sports, 4}, {LandmarkId::ZijingField, 5}, {LandmarkId::Auditorium, 10},
    {LandmarkId::ZijingCanteen, 14}, {LandmarkId::SecondGate, 16}, {LandmarkId::MainLibrary, mainLibraryBlock},
    {LandmarkId::TeachingSix, 22}, {LandmarkId::AcademicPlaza, 24}, {LandmarkId::QingfenCanteen, 31}
}};

inline constexpr float firstJunctionPosition(RideMode mode, const Junction& junction) {
    if (mode == RideMode::Class) {
        for (int i = 0; i < static_cast<int>(algebraBlocks.size()); ++i)
            if (algebraBlocks[i] == junction.block) return i * campusBlockMetres + junction.centre;
        return 10000;
    }
    return campusIndex(junction.block - campusRoute(mode).startBlock) * campusBlockMetres + junction.centre;
}

inline constexpr bool landmarkAt(LandmarkId id, int block) {
    for (const Landmark& landmark : campusLandmarks)
        if (landmark.id == id && landmark.block == block) return true;
    return false;
}
