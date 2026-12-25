#pragma once

#include "Renderer.h"

class Handbook {
public:
    static constexpr int pageCount = 8;
    void open();
    // Return true after the player chooses to leave the handbook.
    bool update(float dt);
    void draw(const Renderer& renderer) const;

private:
    enum Page { Controls, Pause, Clock, Hearts, Riders, Traffic, Passes, Junction };
    void select(Page next);
    void resetExample();
    void drawControls() const;
    void drawExample(const Renderer& renderer) const;

    Page page_ = Controls;
    int focus_ = 2;
    int example_ = 0;
    float time_ = 0;
    Simulation passDemo_;
};
