#pragma once

#include "raylib.h"
#include "Simulation.h"
#include "Records.h"

#include <optional>

// Presentation age is separate from the simulation snapshot and can continue after failure.
struct CollisionAnimation {
    CollisionEvent event;
    float elapsed = 2;
    void update(const CollisionEvent& next, float dt);
    float reaction() const;
    bool finished() const { return elapsed >= 0.92f; }
};

enum class MochiPose { Cycling, Celebrating, Fallen, Exhausted };
enum class JunctionZoom { None, PullbackPriority, Combine };
enum class MascotShape { Production, CompactPebble, PlumpOval, RoundMini };
enum class TitleLandmark { SecondGate, Auditorium };
// Candidate visuals for review fixtures. Default values select production artwork.
struct WorldPreview {
    bool warmLighting = false;
    bool compactMascots = false;
    std::optional<bool> rounderCanteen;
    MascotShape mascot = MascotShape::Production;
    bool longerBike = false;
    bool baselineCycling = false;
    bool teachingCourtyard = true;
    bool baselineScenery = false;
};

class Renderer {
public:
    bool trafficVisible(const Simulation& s, const Rider& rider, float perspective = 0.4f) const;
    // Bracket the shared GPU cache between InitWindow and CloseWindow.
    void prepareCampus() const;
    void releaseCampus() const;
    Camera3D comparisonCamera(float cameraX, float elevation, float perspective = 0.4f) const;
    Camera3D reviewRideCamera(const Simulation& s, float elevation, JunctionZoom zoom,
                              bool rushZoom, float* heightChange = nullptr) const;
    void drawPlayerPreview(const Rider& rider, bool mounted) const;
    void drawMochi(Rectangle box,MochiPose pose,float time,WorldPreview preview = {}) const;
    void drawStory(RideMode mode, Rectangle box, float time) const;
    void drawGuideActor(Rectangle box, Personality type, Vehicle vehicle, float time, bool portrait = false) const;
    void drawPostcardPhoto(RideMode mode, Rectangle box) const;
    void drawUnlockCrowd(float time) const;
    void drawCanteenReview(Camera3D camera, bool rounder, bool baseline = false) const;
    void drawTitleLandmark(TitleLandmark landmark) const;
    void drawTeachingReview(Camera3D camera,bool courtyard) const;
    void drawCyclistReview(Camera3D camera,const Rider& rider,bool player,WorldPreview preview) const;
    void drawMenuCampus(const Simulation& background, float time, bool title) const;
    void drawDestination(RideMode mode, Rectangle box, bool locked = false) const;
    // Draw the world from the live or supplied camera. A negative arrival value is normal riding.
    void draw3D(const Simulation& s, float cameraX, float time, float perspective = 0.4f,
                const CollisionAnimation& collision = {}, float arrival = -1,
                const Camera3D* comparison = nullptr, bool showRiders = true,
                WorldPreview preview = {}) const;
    void draw2D(const Simulation& s, float cameraX, float time, const CollisionAnimation& collision = {}) const;
    void drawTrafficCalls(const Simulation& simulation, float perspective, bool projected,
                          const Camera3D* comparison = nullptr) const;
    void drawHud(const Simulation& s, const CollisionAnimation& collision = {},
                 RecordUpdate records = {}, bool saveFailed = false, float arrival = 3,
                 float resultTime = 0, bool showResults = true, int selected = 0,
                 bool offerUnlock = false) const;
};
