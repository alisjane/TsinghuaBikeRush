#pragma once

#include "Renderer.h"

class Handbook {
public:
    static constexpr int pageCount = 8;
    void open();
    bool update(float dt);
    void draw(const Renderer& renderer) const;

private:
    enum Page { Controls, Pause, Clock, Hearts, Riders, Traffic, Passes, Junction };
    void select(Page next);
    void resetExample();
    void drawControls(const Renderer& renderer) const;
    void drawExample(const Renderer& renderer) const;
    Page page_ = Controls;
    int focus_ = 2;
    int rider_ = 0, traffic_ = 0, difficulty_ = 0, junctionLesson_ = 0;
    bool paused_ = false;
    float time_ = 0;
    const char* movement_ = "Pedal faster";
    Simulation demo_;
    Simulation fastBump_;
    CollisionAnimation hit_;
};
