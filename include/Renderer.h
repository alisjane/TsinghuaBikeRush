#pragma once

#include "raylib.h"
#include "Simulation.h"
#include "Records.h"

struct CollisionAnimation {
    CollisionEvent event;
    float elapsed = 2;
    void update(const CollisionEvent& next, float dt);
    float reaction() const;
    bool finished() const { return elapsed >= 0.92f; }
};

class Renderer {
public:
    bool trafficVisible(const Simulation& s, const Rider& rider, float perspective = 0.4f) const;
    void prepareCampus() const;
    void releaseCampus() const;
    Camera3D comparisonCamera(float cameraX, float elevation, float perspective = 0.4f) const;
    void drawPlayerPreview(const Rider& rider, bool mounted) const;
    void drawTrafficGuide(float x, float y, float time, bool vehicles = false) const;
    void drawBumpGuide(float x, float y, float time) const;
    void drawDestination(RideMode mode, Rectangle box, bool locked = false) const;
    void draw3D(const Simulation& s, float cameraX, float time, float perspective = 0.4f,
                const CollisionAnimation& collision = {}, float arrival = -1,
                const Camera3D* comparison = nullptr, bool showRiders = true) const;
    void draw2D(const Simulation& s, float cameraX, float time) const;
    void drawTrafficCalls(const Simulation& simulation, float perspective, bool projected) const;
    void drawHud(const Simulation& s, const CollisionAnimation& collision = {},
                 RecordUpdate records = {}, bool saveFailed = false, float arrival = 3,
                 float resultTime = 0, bool showResults = true, int selected = 0) const;
};
