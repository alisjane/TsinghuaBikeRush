// Projects the same campus layout and simulation onto a flat canvas for F1.
#include "Renderer.h"

#include "RenderDrawing.h"
#include "RiderArt.h"

using namespace RenderDrawing;

namespace {
void quad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color col) {
    DrawTriangle(a, c, b, col);
    DrawTriangle(a, d, c, col);
}
void sprite(const Projection& projection,const Rider& r,Color color,bool mounted,bool player=false,float lift=0) {
    const float unit = projection.scale(r.z);
    const bool scooter = r.personality == Personality::Delivery;
    const float radius = scooter ? .23f : .32f;
    const Color bodyColor = player ? mochiLavender : color;
    const Vector2 ground = projection.p(r.x,r.z);
    DrawEllipse(ground.x,ground.y,unit*.43f,unit*.16f,{74,106,142,65});
    const auto project = [&](float x,float z,float height) { return projection.p(r.x+x,r.z+z,height+lift); };
    const Vector2 rear = project(0,-.59f,radius), front = project(0,.59f,radius);
    const Vector2 seat = project(0,-.24f,.77f), handle = project(0,.43f,1);
    for (Vector2 hub : {rear,front}) {
        DrawEllipse(hub.x,hub.y,unit*(scooter ? .15f : .10f),unit*radius,dark);
        DrawEllipse(hub.x,hub.y,unit*.063f,unit*radius*.71f,cream);
        DrawLineEx(hub,{hub.x+std::cos(r.wheel)*unit*.06f,hub.y+std::sin(r.wheel)*unit*.16f},2,dark);
    }
    if (scooter) {
        DrawLineEx(project(0,-.48f,.39f),project(0,.32f,.34f),unit*.15f,dark);
        DrawLineEx(rear,seat,unit*.23f,scooterPaint);
        DrawLineEx(front,handle,unit*.13f,scooterPaint);
    } else {
        DrawLineEx(rear,seat,unit*.07f,color);
        DrawLineEx(seat,front,unit*.07f,color);
        DrawLineEx(rear,front,unit*.07f,color);
        DrawLineEx(front,handle,unit*.04f,dark);
        DrawRectangleRounded({handle.x-unit*.17f,handle.y,unit*.34f,unit*.22f},.3f,6,{205,181,141,255});
    }
    if (!mounted) return;
    for (int side : {-1,1}) {
        const Vector3 pedal = scooter ? Vector3{side*.17f,.40f,.15f} : pedalPosition(r.crank,side);
        const Vector2 platform = project(pedal.x,pedal.z,pedal.y);
        const Vector2 foot = project(pedal.x,pedal.z,pedal.y+pedalThickness/2+shoeHalfHeight);
        if (!scooter) DrawLineEx(project(0,crankCenterZ,crankCenterHeight),platform,unit*.025f,dark);
        DrawLineEx(project(side*.22f,-.12f,.76f),foot,unit*.10f,bodyColor);
        DrawCircleV(foot,unit*.065f,bodyColor);
    }
    const Vector2 body = project(0,-.19f,1.16f);
    DrawEllipse(body.x,body.y,unit*.40f*bunWidth,unit*.40f,bodyColor);
    if (scooter) DrawEllipse(body.x,body.y-unit*.31f,unit*.31f,unit*.12f,trafficColor(Personality::Delivery));
}
}
void Renderer::draw2D(const Simulation &s, float cx, float time, const CollisionAnimation &collision) const {
    ClearBackground({ 183, 220, 231, 255 });
    int w = arcadeWidth, h = arcadeHeight;
    DrawRectangle(0, h * .34f, w, h, grass);
    Projection p{ cx, s.player.z };
    float near = s.player.z - 1, far = s.player.z + 80;
    // Extend the ground beyond the bottom edge and use Raylib's counterclockwise winding.
    float groundNear = s.player.z - 3.0f;
    quad(p.p(-3.3f, groundNear), p.p(3.3f, groundNear), p.p(3.3f, far), p.p(-3.3f, far), road);
    for (float x : { -3.95f, 3.95f }) {
        quad(p.p(x - .65f, groundNear), p.p(x + .65f, groundNear), p.p(x + .65f, far), p.p(x - .65f, far),
             { 224, 210, 192, 255 });
    }
    // Draw scenery from far to near so later shapes cover more distant details.
    float start = std::floor(s.player.z / 40) * 40;
    for (int j = 1; j >= 0; j--) {
        float z = start + j * 40;
        for (int k = 5; k >= 0; k--) {
            float zz = z + 8 + k * 2.1f;
            if (zz < near)
                continue;
            quad(p.p(-4.5f, zz), p.p(-4.5f, zz + 2.1f), p.p(-4.5f, zz + 2.1f, 9), p.p(-4.5f, zz, 9), cream);
            for (int f = 0; f < 5; f++) {
                float y = 1.3f + f * 1.45f;
                quad(p.p(-4.45f, zz + .3f, y), p.p(-4.45f, zz + 1.8f, y), p.p(-4.45f, zz + 1.8f, y + 1),
                     p.p(-4.45f, zz + .3f, y + 1), { 130, 164, 190, 255 });
            }
        }
        for (int i = 2; i >= 0; i--) {
            float zz = z + 5 + i * 12;
            if (zz < near)
                continue;
            float x = i == 1 ? -3.8f : 4.8f, k = p.scale(zz), height = i == 1 ? 3.5f : i == 2 ? 1.8f : 2.7f;
            Vector2 b = p.p(x, zz), top = p.p(x, zz, height);
            DrawEllipse(b.x, b.y, k, k * .25f, { 74, 106, 142, 50 });
            DrawLineEx(b, top, k * .15f, { 159, 130, 103, 255 });
            for (int n = 0; n < 4; n++)
                DrawEllipse(top.x + std::cos(n * 1.57f) * k * .45f + std::sin(time + zz) * k * .04f,
                            top.y + std::sin(n * 1.57f) * k * .3f, k * .7f, k * .65f,
                            n == 0   ? jade
                            : n == 2 ? sun
                                     : lime);
        }
        for (int i = 0; i < 3; i++) {
            float zz = z + 12 + i * 1.2f;
            if (zz >= near)
                sprite(p, Rider{ 4.5f, zz, 0 }, violet, false);
        }
        if (z + 19 >= near) {
            Vector2 b = p.p(5, z + 19, .48f);
            float k = p.scale(z + 19);
            DrawRectangle(b.x - k * .75f, b.y, k * 1.5f, k * .15f, { 177, 145, 112, 255 });
            DrawEllipse(b.x, b.y - k * .1f, k * .14f, k * .1f, cream);
        }
        if (z + 8 >= near)
            DrawLineEx(p.p(-3.8f, z + 8), p.p(-3.8f, z + 8, 3.1f), 3, dark);
    }
    if (s.mode() == RideMode::Lunch) {
        const auto arm = [&](float z, int side) {
            if (z < near || z > far)
                return;
            const float outer = side * 24.f, inner = side * campusRoadHalfWidth;
            const float left = std::min(outer, inner), right = std::max(outer, inner);
            quad(p.p(left, z - 2.5f), p.p(right, z - 2.5f), p.p(right, z + 2.5f), p.p(left, z + 2.5f), road);
            for (float x : { -2.6f, -1.9f, -1.2f, -.5f, .2f, .9f, 1.6f, 2.3f })
                quad(p.p(x, z + 2.8f, .02f), p.p(x + .30f, z + 2.8f, .02f), p.p(x + .30f, z + 4.2f, .02f),
                     p.p(x, z + 4.2f, .02f), cream);
        };
        arm(lunchEarlyCrossing, lunchFirstArm);
        arm(lunchSecondCrossing, lunchSecondArm);
        arm(lunchJunction, 1);
        arm(lunchJunction, -1);
        for (float parked : lunchBikeBay)
            if (parked >= near && parked < far)
                sprite(p, Rider{ 4.68f, parked }, violet, false);
        for (float bump : lunchBumps) {
            if (bump < near || bump > far)
                continue;
            for (int i = 0; i < 12; ++i) {
                const float x = -3.27f + i * .55f;
                quad(p.p(x, bump - .11f, .09f), p.p(x + .54f, bump - .11f, .09f),
                     p.p(x + .54f, bump + .11f, .09f), p.p(x, bump + .11f, .09f), i % 2 ? sun : dark);
            }
        }
    }
    // Sort a copy for painter order. Simulation slots keep their original order and IDs.
    auto riders = s.traffic;
    std::sort(riders.begin(), riders.begin() + s.trafficCount(),
              [](const Rider &a, const Rider &b) { return a.z > b.z; });
    for (int i = 0; i < s.trafficCount(); ++i) {
        const auto &rider = riders[i];
        if (!rider.active || rider.z < near || rider.z > far)
            continue;
        if (rider.vehicle != Vehicle::None) {
            const Vector2 at = p.p(rider.x, rider.z, .7f);
            const float scale = p.scale(rider.z);
            const bool shuttle = rider.vehicle == Vehicle::Shuttle;
            const float length = vehicleLength(rider.vehicle) * scale;
            const float height = (shuttle ? 1.35f : .84f) * scale;
            DrawRectangleRounded({ at.x - length / 2, at.y - height / 2, length, height }, .28f, 8,
                                 shuttle ? shuttlePaint : carPaint);
            const int windows = shuttle ? 5 : 2;
            for (int i = 0; i < windows; ++i) {
                const float bay = length / (windows + 1.f);
                DrawRectangle(int(at.x - length / 2 + bay * (i + .48f)), int(at.y - height * .36f),
                              int(bay * .71f), int(height * .39f), { 117, 157, 177, 255 });
            }
        } else if (onFoot(rider.personality)) {
            const Vector2 pos = p.p(rider.x, rider.z, 0.47f);
            const float scale = p.scale(rider.z);
            DrawEllipse(pos.x, pos.y, scale * .32f * bunWidth, scale * .32f, trafficColor(rider.personality));
            if (rider.personality == Personality::Controller) {
                DrawEllipse(pos.x, pos.y - scale * .28f, scale * .23f, scale * .102f, controllerCap);
                DrawRectangle(pos.x - scale * .24f, pos.y, scale * .48f, scale * .077f, sun);
            }
        } else {
            sprite(p, rider, trafficColor(rider.personality), !rider.obstacle);
            if (rider.personality == Personality::Delivery) {
                const float scale = p.scale(rider.z);
                const Vector2 cargo = p.p(rider.x, rider.z - .52f, .76f);
                DrawRectangle(int(cargo.x - scale * .23f), int(cargo.y - scale * .21f), int(scale * .46f),
                              int(scale * .39f), { 233, 169, 65, 255 });
                for (const auto &puff : rider.dust) {
                    if (puff.remaining <= 0)
                        continue;
                    const float f = puff.remaining / deliveryDustSeconds;
                    DrawCircleV(p.p(puff.x, puff.z, .17f), p.scale(puff.z) * (.14f + .22f * (1 - f)),
                                Fade(arcadePaper, f));
                }
                if (rider.deliveryBurst > 0) {
                    const float angle = rider.deliveryHeading * tau / 360;
                    for (int i = -2; i <= 2; ++i) {
                        const float x = rider.x + i * .19f;
                        const Vector2 at = p.p(x, rider.z, .58f + i * .058f);
                        const Vector2 tail =
                            p.p(x - std::sin(angle) * 2.f, rider.z - std::cos(angle) * 2.f, .48f);
                        DrawTriangle({ at.x, at.y - 2.5f }, tail, { at.x, at.y + 2.5f }, arcadeGold);
                        DrawTriangle({ at.x, at.y + 2.5f }, tail, { at.x, at.y - 2.5f }, arcadeGold);
                    }
                }
            }
        }
    }
    if (collision.event.serial && (!collision.finished() || collision.event.final)) {
        const float fall = std::clamp((collision.elapsed - .10f) / .34f, 0.f, 1.f);
        const float recover =
            collision.event.final ? 0.f : std::clamp((collision.elapsed - .51f) / .40f, 0.f, 1.f);
        const float progress = fall * (1 - recover);
        Rider bike = s.player;
        bike.x = collision.event.x + (s.player.x - collision.event.x) * recover -
                 .30f * progress * collision.event.direction;
        bike.z = collision.event.z + (s.player.z - collision.event.z) * recover;
        const Vector2 at = p.p(bike.x, bike.z);
        rlPushMatrix();
        rlTranslatef(at.x, at.y, 0);
        rlRotatef(collision.event.direction * 65.f * progress, 0, 0, 1);
        rlTranslatef(-at.x, -at.y, 0);
        sprite(p, bike, violet, progress < .13f, true, .10f * progress);
        rlPopMatrix();
        if (progress >= .13f) {
            const Vector2 rider = p.p(bike.x + collision.event.direction * .87f * progress, bike.z + .21f,
                                      .50f + .65f * std::sin(fall * tau * .5f));
            const float scale = p.scale(bike.z);
            DrawEllipse(rider.x, rider.y, scale * .47f, scale * .33f, { 177, 157, 221, 255 });
            for (float side : { -1.f, 1.f })
                DrawCircleV({ rider.x + side * scale * .17f, rider.y - scale * .08f }, scale * .037f,
                            arcadeInk);
            DrawCircleV({ at.x - 17 * progress, at.y + 16 * progress }, 6.f + 7 * progress,
                        Fade(arcadePaper, .8f * (1 - recover)));
        }
        if (collision.elapsed < .46f)
            comicBurst({ at.x + 95.f * collision.event.direction, at.y - 96 }, "OUCH!", 40,
                       Color{ 252, 161, 188, 255 });
    } else
        sprite(p, s.player, violet, true, true, s.bumpLift());
    if (s.bumpSurprised()) {
        const Vector2 cue = p.p(s.player.x + .5f, s.player.z, 1.9f + s.bumpLift());
        comicBurst(cue, "!!!", 33, arcadeGold);
    }
}
