#pragma once

#include "Renderer.h"

// Bounds serve both input hit testing and drawing in the same logical coordinate system.
namespace Presentation {
inline constexpr float unlockContinueTime=3.55f;
Rectangle titleChoice(int index);
Rectangle pauseChoice(int index);
Rectangle carouselChoice(int index);
Rectangle carouselDot(int index);
Rectangle briefChoice(int index);
Rectangle recordAction(int index);
Rectangle resetChoice(int index);
Rectangle continueChoice();

void drawTitle(int selected, float age);
void drawPause(int selected);
void drawCarousel(const Renderer& renderer, const Records& records, int mission, int focus, float age);
void drawBrief(const Renderer& renderer, RideMode mode, int selected, float time);
void drawRecords(const Renderer& renderer, const Records& records, int focus, bool resetFailed, float age);
void drawResetConfirmation(int selected);
void drawCountdown(float waiting, float goBanner);
void drawPostcard(const Renderer& renderer, RideMode mode, float age);
void drawUnlock(const Renderer& renderer, float time);
void drawClock(Vector2 center, float radius, float hand);
}
