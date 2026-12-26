// Draws the procedural campus, actors, ride HUD, and cached native illustrations.
// Ride distance grows along world +Z. From behind the rider, world -X is screen-right.
#include "Renderer.h"
#include "ArcadeUi.h"
#include "RiderArt.h"
#include "raymath.h"
#include "rlgl.h"
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <vector>
#include <string_view>
namespace {
constexpr float tau = 6.2831853f;
constexpr float rideElevation = 60.f;
constexpr float crankCenterHeight = .42f;
constexpr float crankCenterZ = -.02f;
constexpr float pedalThickness = .035f;
constexpr float shoeHalfHeight = .041f;
const Color road={151,163,181,255}, grass={183,209,128,255}, cream={246,233,215,255}, jade={75,154,140,255}, lime={179,209,107,255}, sun={240,239,160,255}, violet={166,161,216,255}, dark={72,88,109,255};

// Native culling and overlay positions use the same view and lens as the scene.
struct ScreenProjection {
    Matrix view, lens;

    explicit ScreenProjection(Camera3D camera) : view(MatrixLookAt(camera.position,camera.target,camera.up)) {
        constexpr double aspect = double(arcadeWidth)/arcadeHeight;
        const double near = rlGetCullDistanceNear(), far = rlGetCullDistanceFar();
        const double half = camera.fovy*.5;
        lens = camera.projection==CAMERA_ORTHOGRAPHIC ? MatrixOrtho(-half*aspect,half*aspect,-half,half,near,far) :
                                                       MatrixPerspective(camera.fovy*DEG2RAD,aspect,near,far);
    }

    Vector2 project(Vector3 position) const {
        const Vector4 world{position.x,position.y,position.z,1};
        const Vector4 clip=QuaternionTransform(QuaternionTransform(world,view),lens);
        if (clip.w<=0) return {-1e5f,-1e5f};
        return {(clip.x/clip.w+1)*arcadeWidth*.5f,(1-clip.y/clip.w)*arcadeHeight*.5f};
    }
    bool seesBox(Vector3 minimum,Vector3 maximum) const {
        float left=1e9f, right=-1e9f, top=1e9f, bottom=-1e9f;
        for (float x : {minimum.x,maximum.x}) {
            for (float y : {minimum.y,maximum.y}) {
                for (float z : {minimum.z,maximum.z}) {
                    const Vector2 screen=project({x,y,z});
                    // A box straddling the camera plane is conservatively kept.
                    if (screen.x < -90000) return true;
                    left=std::min(left,screen.x);
                    right=std::max(right,screen.x);
                    top=std::min(top,screen.y);
                    bottom=std::max(bottom,screen.y);
                }
            }
        }
        return left<=arcadeWidth && right>=0 && top<=arcadeHeight && bottom>=0;
    }
};

void comicBurst(Vector2 center,const char* label,int size,Color tone,float opacity=1,float tilt=-7) {
    const float radiusX = MeasureText(label,size)*.57f+16.f;
    const float radiusY = size*.76f+8.f;
    center.x = std::clamp(center.x,radiusX+7,arcadeWidth-radiusX-7);
    center.y = std::clamp(center.y,radiusY+7,arcadeHeight-radiusY-7);
    rlPushMatrix();
    rlTranslatef(center.x,center.y,0);
    rlRotatef(tilt,0,0,1);
    const auto layer = [&](float scale,Vector2 drop,Color fill) {
        for (int i=0;i<24;++i) {
            const auto point = [&](int n) {
                const float angle = -n*tau/24.f;
                const float r = n%2 ? .70f : .91f+.09f*std::sin(n*4.f);
                return Vector2{drop.x+std::cos(angle)*radiusX*r*scale,
                               drop.y+std::sin(angle)*radiusY*r*scale};
            };
            DrawTriangle(drop,point(i),point(i+1),Fade(fill,opacity));
        }
    };
    layer(1.07f,{4,5},arcadeInk);
    layer(1.055f,{},arcadeInk);
    layer(.96f,{},ColorLerp(tone,arcadePaper,.38f));
    for (float side : {-1.f,1.f}) {
        DrawLineEx({side*(radiusX-5),-radiusY*.63f},{side*(radiusX+7),-radiusY*.84f},3.f,Fade(tone,opacity));
        DrawLineEx({side*(radiusX-1),-radiusY*.42f},{side*(radiusX+8),-radiusY*.45f},2.f,Fade(arcadeInk,opacity));
    }
    const float shear[]{1,0,0,0,-.16f,1,0,0,0,0,1,0,0,0,0,1};
    rlMultMatrixf(shear);
    const int x = -MeasureText(label,size)/2, y = -size/2;
    DrawText(label,x+3,y+4,size,Fade(arcadeViolet,opacity));
    for(int dx : {-2,0,2})
        for(int dy : {-2,0,2}) DrawText(label,x+dx,y+dy,size,Fade(arcadeInk,opacity));
    DrawText(label,x,y,size,Fade(tone,opacity));
    rlPopMatrix();
}

void speechBubble(Vector2 anchor,const char* words,float alpha = 1) {
    constexpr int size = 17;
    const float width = MeasureText(words,size) + 27.f;
    const float x = std::clamp(anchor.x-width/2,12.f,arcadeWidth-width-12);
    const float y = std::max(12.f,anchor.y-51);
    const float tail = std::clamp(anchor.x,x+12,x+width-12);
    DrawRectangleRounded({x+2,y+3,width,32},.65f,8,Fade(arcadeInk,.45f*alpha));
    DrawTriangle({tail-7,y+25},{tail+3,y+42},{tail+8,y+25},Fade(arcadePaper,alpha));
    DrawRectangleRounded({x,y,width,32},.65f,8,Fade(arcadePaper,alpha));
    DrawText(words,int(x+13),int(y+7),size,Fade(arcadeInk,alpha));
}

// Pedals and shoes share these endpoints in bike-local metres. Opposite sides are half a turn apart.
Vector3 pedalPosition(float crank, int side) {
    const float angle = crank + (side == 1 ? 0 : tau / 2);
    // A slightly longer, wider crank exposes each alternating stroke at the ride camera.
    constexpr float pedalHalfWidth = .38f;
    constexpr float crankRadius = .145f;
    // Local +Z points forward. On the top half of the stroke, the pedal moves toward +Z.
    return {side * pedalHalfWidth, crankCenterHeight - crankRadius * std::sin(angle),
            crankCenterZ + crankRadius * std::cos(angle)};
}


void tube(Vector3 a, Vector3 b, float radius, Color color) {
    DrawCylinderEx(a, b, radius, radius, 6, color);
}
// Map the road and actors onto the 1280 × 720 canvas. Depth controls sprite scale.
struct Projection {
    float x, z;
    Vector2 p(float a, float b, float h = 0) const {
        float d = std::max(1.f, b - z + 6);
        float k = 570 / d;
        return { arcadeWidth * .5f - (a - x) * k, arcadeHeight * .34f + (3.5f - h) * k };
    }
    float scale(float b) const {
        return 570 / std::max(1.f, b - z + 6);
    }
};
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

namespace {
constexpr Color brick{192, 131, 118, 255};
constexpr Color glass{117, 157, 177, 255};
constexpr Color paving{227, 210, 189, 255};
constexpr Color roof{127, 145, 161, 255};
WorldPreview worldPreview{};
Shader campusFog{};

Color tint(Color color, float light) {
    return ColorLerp(color, light < 0 ? Color{112, 104, 162, 255}
                                      : Color{255, 248, 216, 255}, std::abs(light));
}

// The same generated surface is used for bodies, foliage and small accessories.
// Position and normal are evaluated together so the pastel shading has no texture.
template <int rings = 10, int sides = 16>
void softShape(Vector3 center, Vector3 size, Color color, bool pebble = false, bool coarse = false, float taper = -0.19f,
               float posture = 0.0f) {
    using NormalRows = std::array<std::array<Vector3, sides>, rings + 1>;
    static const NormalRows normals = [] {
        NormalRows rows{};
        for (int r = 0; r <= rings; ++r) {
            const float a = r * tau / (2 * rings);
            for (int v = 0; v < sides; ++v) {
                const float b = v * tau / sides;
                rows[r][v] = {std::sin(a) * std::cos(b), std::cos(a), std::sin(a) * std::sin(b)};
            }
        }
        return rows;
    }();
    Vector3 points[rings + 1][sides];
    Color colors[rings + 1][sides];
    const int stride = coarse || (size.x < 0.31f && size.y < 0.3f) ? 2 : 1;
    for (int ring = 0; ring <= rings; ring += stride) {
        for (int side = 0; side < sides; side += stride) {
            const Vector3 normal = normals[ring][side];
            const float x = normal.x, y = normal.y, z = normal.z;
            const float profile = pebble ? 1 + taper * y + 0.07f * z - 0.06f * x : 1;
            points[ring][side] = {center.x + size.x * x * profile + (pebble ? 0.07f * y : 0),
                                  center.y + size.y * y, center.z + size.z * z * profile + posture * y};
            if (worldPreview.warmLighting) {
                const float key=-.41f*x+.79f*y-.46f*z;
                const float facing=std::abs(.15f*x+.87f*y-.45f*z);
                const float rim=1-std::min(1.f,facing);
                const Color lit=tint(color,.32f*key);
                colors[ring][side]=ColorLerp(lit,Color{255,238,194,255},.12f*rim*rim*rim);
            } else colors[ring][side] = tint(color,.23f*(-.37f*x+.81f*y-.44f*z));
        }
    }
    rlBegin(RL_TRIANGLES);
    const auto vertex = [&](int ring, int side) {
        const Color c = colors[ring][side];
        const Vector3 p = points[ring][side];
        rlColor4ub(c.r, c.g, c.b, c.a);
        rlVertex3f(p.x, p.y, p.z);
    };
    for (int ring = 0; ring < rings; ring += stride) {
        for (int side = 0; side < sides; side += stride) {
            const int next = (side + stride) % sides;
            vertex(ring, side); vertex(ring, next); vertex(ring + stride, side);
            vertex(ring, next); vertex(ring + stride, next); vertex(ring + stride, side);
        }
    }
    rlEnd();
}

// The centre is darkest. Radii are in metres on the receiving surface.
void contactShadow(float x,float z,float radiusX,float radiusZ,float ground=0,
                   unsigned char opacity=95,float angle=0) {
    constexpr float shadowLift = .018f;
    const float height = ground + shadowLift;
    const float alongX = std::cos(angle), alongZ = std::sin(angle);
    static const auto rim = [] {
        std::array<Vector2,18> points{};
        for (int i=0;i<18;++i) points[i]={std::cos(tau*i/18),std::sin(tau*i/18)};
        return points;
    }();
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < 18; ++i) {
        const Vector2 a = rim[i], b = rim[(i+1)%rim.size()];
        rlColor4ub(78,93,142,opacity);
        rlVertex3f(x, height, z);
        rlColor4ub(78, 93, 142, 0);
        rlVertex3f(x+radiusX*b.x*alongX-radiusZ*b.y*alongZ,height,z+radiusX*b.x*alongZ+radiusZ*b.y*alongX);
        rlVertex3f(x+radiusX*a.x*alongX-radiusZ*a.y*alongZ,height,z+radiusX*a.x*alongZ+radiusZ*a.y*alongX);
    }
    rlEnd();
}

template <int segments = 16>
void tire(float z, float rotation) {
    constexpr float radius = 0.30f;
    constexpr float thickness = 0.028f;
    struct TireVertex { Vector3 point; Color shade; };
    static const auto ring = [] {
        std::array<std::array<TireVertex, 7>, segments + 1> result{};
        for (int segment = 0; segment <= segments; ++segment) {
            const float around = segment * tau / segments;
            for (int side = 0; side <= 6; ++side) {
                const float across = side * tau / 6;
                const float r = radius + thickness * std::cos(across);
                result[segment][side] = {
                    {thickness * std::sin(across), 0.328f + r * std::cos(around), r * std::sin(around)},
                    tint(dark, 0.15f * std::cos(around) + 0.10f * std::sin(across))
                };
            }
        }
        return result;
    }();
    const auto vertex = [z](int segment, int side) {
        const auto& sample = ring[segment][side];
        rlColor4ub(sample.shade.r, sample.shade.g, sample.shade.b, 255);
        rlVertex3f(sample.point.x, sample.point.y, z + sample.point.z);
    };
    rlBegin(RL_TRIANGLES);
    for (int segment = 0; segment < segments; ++segment) {
        for (int side = 0; side < 6; ++side) {
            vertex(segment, side); vertex(segment + 1, side); vertex(segment, side + 1);
            vertex(segment + 1, side); vertex(segment + 1, side + 1); vertex(segment, side + 1);
        }
    }
    rlEnd();
    for (int i = 0; i < 6; ++i) {
        const float angle = rotation + i * tau / 6;
        DrawLine3D({0, 0.328f, z},
                   {0, 0.328f + 0.276f * std::cos(angle), z + 0.276f * std::sin(angle)},
                   {107, 121, 139, 255});
    }
}

Vector3 mountedPedal(float wheel,float crank,int side) {
    if (!worldPreview.baselineCycling) return pedalPosition(crank,side);
    const float angle=wheel+(side==1 ? 0 : tau/2);
    return {side*.44f,.34f+.15f*std::sin(angle),-.02f+.15f*std::cos(angle)};
}

void cyclistFoot(const Rider& rider, int side, Vector3 hip, Color color) {
    const Vector3 pedal=mountedPedal(rider.wheel,rider.crank,side);
    const float soleHeight = pedal.y + pedalThickness / 2;
    const float shoeHeight = worldPreview.baselineCycling ? pedal.y+.054f : soleHeight+shoeHalfHeight;
    const float wheelbaseScale = worldPreview.longerBike ? 1.14f : 1.f;
    const Vector3 foot{pedal.x,shoeHeight,pedal.z*wheelbaseScale};
    if (worldPreview.baselineCycling) tube(hip,{pedal.x,pedal.y+.066f,pedal.z},.061f,color);
    else {
        // The belly covers the top of the leg. A rounded knee stays close to
        // the shoe, while the shoe rests on the level pedal through the turn.
        const Vector3 knee{(hip.x + foot.x) * .5f + side * .025f,
                           (hip.y + foot.y) * .5f, foot.z + .075f};
        tube(hip,knee,.073f,color);
        tube(knee,foot,.070f,color);
        softShape(knee,{.077f,.086f,.085f},color,false,true);
    }
    const float shoeWidth = worldPreview.baselineCycling ? .101f : .112f;
    softShape(foot, {shoeWidth, shoeHalfHeight, .110f}, tint(color, .20f));
}

struct MountedBody {
    Vector3 scale;
    float drop;
};

MountedBody mountedBody() {
    switch (worldPreview.mascot) {
    case MascotShape::CompactPebble: return {{1.01f,.95f,1.06f},.055f};
    case MascotShape::PlumpOval: return {{1.14f,1.26f,1.22f},.105f};
    case MascotShape::RoundMini: return {{.85f,1.03f,.94f},.080f};
    default: return {{1,1,1},worldPreview.baselineCycling ? 0.f : .070f};
    }
}

void commuter(float wheel, Color frame, bool cargo, Personality style = Personality::Leisure,
              bool player = false, float crankPhase = 0) {
    constexpr Vector3 rear{0, 0.328f, -0.55f};
    constexpr Vector3 front{0, 0.328f, 0.55f};
    const Vector3 crank{0,worldPreview.baselineCycling ? .34f : crankCenterHeight,crankCenterZ};
    constexpr Vector3 seat{0, 0.76f, -0.24f};
    constexpr Vector3 stem{0, 0.73f, 0.38f};
    if (cargo) {
        for (float z : {-.62f,.62f}) {
            rlPushMatrix();
            rlTranslatef(0,0,z);
            rlScalef(1.92f,.72f,.72f);
            tire(0,wheel);
            rlPopMatrix();
        }
        softShape({0,.35f,-.37f},{.23f,.225f,.37f},scooterPaint,true,true);
        DrawCube({0,.32f,.11f},.43f,.125f,.59f,dark);
        softShape({0,.56f,.43f},{.21f,.27f,.145f},scooterPaint,true,true);
        tube(front,{0,.91f,.34f},.055f,dark);
        tube({-.33f,.92f,.33f},{.33f,.92f,.33f},.031f,dark);
        DrawCube({0,.76f,-.25f},.34f,.11f,.43f,dark);
        DrawCube({0,.71f,.52f},.24f,.17f,.08f,cream);
        DrawCube({0,.55f,-.75f},.17f,.11f,.08f,{193,100,75,255});
        DrawCube({0,.865f,-.88f},.54f,.43f,.44f,{240,178,56,255});
        DrawCube({0,1.10f,-.88f},.57f,.07f,.48f,tint(sun,-.12f));
        DrawCube({0,.89f,-1.106f},.30f,.075f,.01f,cream);
        return;
    }
    if (player) {
        tire<32>(rear.z, wheel);
        tire<32>(front.z, wheel);
    } else {
        tire(rear.z, wheel);
        tire(front.z, wheel);
    }
    tube(rear, crank, 0.031f, frame);
    tube(rear, seat, 0.025f, frame);
    tube(crank, seat, 0.039f, frame);
    tube(crank, stem, 0.040f, frame);
    tube(seat, {0, 0.59f, 0.16f}, 0.030f, frame);
    tube(front, {0, 0.91f, 0.34f}, 0.029f, frame);
    tube({-0.19f, 0.91f, 0.33f}, {0.19f, 0.91f, 0.33f}, 0.026f, dark);
    for (float side : {-1.0f, 1.0f}) {
        tube({side * 0.19f, 0.91f, 0.33f}, {side * 0.31f, 0.95f, 0.29f}, 0.034f, dark);
    }
    DrawCube({0, 0.79f, -0.24f}, 0.22f, 0.06f, 0.30f, dark);
    for (int sign : {-1, 1}) {
        const Vector3 pedal=mountedPedal(wheel,crankPhase,sign);
        if (worldPreview.baselineCycling) tube(crank,pedal,.016f,dark);
        else {
            const Vector3 axle{sign*.21f,crank.y,crank.z};
            const Vector3 arm{axle.x,pedal.y,pedal.z};
            tube(crank,axle,.023f,dark);
            tube(axle,arm,.025f,dark);
            tube(arm,pedal,.018f,dark);
        }
        DrawCube(pedal,.13f,pedalThickness,.083f,cream);
    }
    if (style == Personality::Late || style == Personality::Distracted || style == Personality::Racer) {
        if (style == Personality::Racer) {
            for (float side : {-1.0f, 1.0f})
                tube({side * 0.27f, 0.95f, 0.29f}, {side * 0.29f, 0.78f, 0.43f}, 0.024f, dark);
        } else DrawCube({0, 0.64f, -0.56f}, 0.30f, 0.055f, 0.47f, frame);
    }
    const Color wicker{201, 164, 111, 255};
    if (player) {
        // Rounded rims and a book in the wire basket identify the campus commuter.
        for (float side : {-1.0f, 1.0f}) {
            tube({side * 0.21f, 0.88f, 0.42f}, {side * 0.21f, 0.88f, 0.75f}, 0.023f, wicker);
            tube({-0.21f, 0.88f, 0.58f + side * 0.16f}, {0.21f, 0.88f, 0.58f + side * 0.16f}, 0.023f, wicker);
        }
        DrawCube({0, 0.738f, 0.59f}, 0.29f, 0.035f, 0.21f, cream);
        DrawCube({0, 0.76f, 0.59f}, 0.31f, 0.018f, 0.23f, violet);
    }
    DrawCube({0, 0.69f, 0.58f}, 0.43f, 0.045f, 0.32f, wicker);
    for (float side : {-1.0f, 1.0f}) {
        DrawCube({side * 0.21f, 0.78f, 0.58f}, 0.034f, 0.17f, 0.33f, wicker);
        DrawCube({0, 0.78f, 0.58f + side * 0.16f}, 0.43f, 0.17f, 0.029f, wicker);
        DrawCube({side * 0.21f, 0.87f, 0.58f}, 0.052f, 0.032f, 0.36f, cream);
    }
}

struct MountedStroke {
    float rise = 0.f;
    float shift = 0.f;
};

// Keep the seated body almost still. Only the legs follow the crank cadence.
MountedStroke mountedStroke(const Rider& rider, float time, float comparisonAmplitude) {
    if (worldPreview.baselineCycling) return {comparisonAmplitude * std::sin(rider.wheel * 2.f)};
    if (rider.personality == Personality::Delivery) return {};
    constexpr float swayHz = .55f;
    constexpr float comfortableSpeed = 24.f / 3.6f; // Metres per second.
    const float amount = std::clamp(rider.speed / comfortableSpeed, 0.f, 1.f);
    const float sway = amount * std::sin(time * tau * swayHz);
    return {.003f * sway, .012f * sway};
}

void mascot(const Rider& rider, Color color, float time, bool coarse = false) {
    const bool walking = onFoot(rider.personality);
    const bool hurried = rider.personality == Personality::Late;
    // Cyclists share the same vertical and lateral envelope. Taper redistributes
    // the volume around the equator, and posture shifts the upper silhouette.
    float taper = -0.18f;
    float posture = 0.0f;
    float depth = 0.385f;
    switch (rider.personality) {
    case Personality::Late:       taper = -0.34f; posture = 0.13f; depth = 0.39f; break;
    case Personality::Distracted: taper =  0.29f; posture = -0.07f; depth = 0.35f; break;
    case Personality::Social:     taper =  0.15f; posture = rider.variant % 2 ? 0.04f : -0.03f; break;
    case Personality::Delivery:   taper = -0.28f; posture = -0.12f; depth = 0.40f; break;
    case Personality::Racer:      taper =  0.03f; posture = 0.23f; depth = 0.40f; break;
    default: break;
    }
    const MountedBody fit=mountedBody();
    const float y=walking ? .58f : 1.18f-fit.drop;
    const float z = walking ? 0 : -0.19f;
    const bool production = worldPreview.mascot == MascotShape::Production && !worldPreview.baselineCycling;
    Vector3 body = walking ? Vector3{0.32f, 0.40f, 0.27f}
                           : Vector3{0.530f - 0.15f * taper * taper, 0.395f, depth};
    if (production) {
        const float radius = walking ? .365f : .399f;
        body = {radius*bunWidth,radius,radius*bunDepth};
        posture *= .54f;
    }
    if (worldPreview.compactMascots) {
        body.x*=walking ? 1.17f : .96f;
        body.y*=walking ? .96f : .90f;
    }
    if (!walking) {
        body.x*=fit.scale.x;
        body.y*=fit.scale.y;
        body.z*=fit.scale.z;
    }
    const MountedStroke stroke = walking ? MountedStroke{.015f * std::sin(rider.wheel * 2.f)}
                                          : mountedStroke(rider, time, .015f);
    const float turn = rider.personality == Personality::Distracted
        ? (rider.state==TrafficState::Drifting ? 24.f : 9.f) * std::sin(time * 2.2f) :
          rider.personality == Personality::Social
        ? (rider.variant % 2 == 0 ? -21 : 21) * std::max(0.0f, std::sin(time * 1.8f)) : 0;
    rlPushMatrix();
    rlTranslatef(stroke.shift, y + stroke.rise, z);
    rlRotatef(turn, 0, 1, 0);
    softShape({0, 0, 0}, body, color, !production, coarse, taper, posture);
    const bool blink = std::fmod(time + rider.homeX + 10, 3.8f) > 3.68f;
    for (float side : {-1.0f, 1.0f}) {
        softShape({side*body.x*.36f,body.y*.43f,body.z*.84f+posture*.43f},
                  {.035f,blink ? .008f : .035f,.024f},riderEyes);
    }
    rlPopMatrix();
    for (int side : {-1, 1}) {
        const float phase = rider.wheel + (side > 0 ? tau / 2 : 0);
        if (walking) {
            const Vector3 foot{side * 0.13f, 0.11f + 0.06f * std::sin(phase), 0.18f * std::cos(phase)};
            tube({side * 0.15f, y - body.y * 0.82f, z}, foot, 0.052f, color);
            softShape(foot, {0.074f, 0.062f, 0.083f}, color);
        } else {
            const Vector3 hip{side*.22f + stroke.shift, y + stroke.rise - (worldPreview.baselineCycling ? .31f : body.y*.91f),
                              z+.04f};
            if (rider.personality == Personality::Delivery) {
                const Vector3 foot{side * .17f, .424f, .15f};
                tube(worldPreview.baselineCycling ? hip : Vector3{hip.x,hip.y-.04f,foot.z-.055f},foot,.072f,color);
                softShape(foot,{.091f,.05f,.10f},color);
            } else cyclistFoot(rider, side, hip, color);
            const bool phone = side > 0 && rider.personality == Personality::Distracted;
            const Vector3 hand{side * 0.29f, phone ? 1.31f : 0.92f, phone ? 0.21f : 0.33f};
            const Vector3 arm=worldPreview.baselineCycling ? Vector3{side*body.x*.68f,y-.06f,z} :
                                                               Vector3{hand.x + stroke.shift, y-.12f, hand.z-.15f};
            tube(arm,hand,.052f,color);
            if (!worldPreview.baselineCycling) softShape(hand,{.066f,.061f,.069f},color,false,true);
            if (phone) {
                DrawCube(hand, 0.17f, 0.09f, 0.25f, dark);
                DrawCube({hand.x, hand.y + 0.048f, hand.z}, 0.13f, 0.009f, 0.19f, {170, 220, 231, 255});
            }
        }
    }
    if (hurried) {
        softShape({stroke.shift, y + 0.01f, z - body.z * 0.89f}, {0.24f, 0.25f, 0.17f}, jade, true);
        DrawCube({stroke.shift, y - 0.09f, z - 0.357f}, 0.12f, 0.028f, 0.015f, cream);
    }
    if (rider.personality == Personality::Racer && !production) {
        softShape({stroke.shift, y + 0.27f, z + 0.13f}, {0.29f, 0.11f, 0.36f}, cream);
        DrawCube({stroke.shift, y + 0.37f, z + 0.13f}, 0.087f, 0.028f, 0.37f, violet);
    }
    if (rider.personality == Personality::Delivery) {
        softShape({0,y+.348f,z-.045f},{.34f,.127f,.32f},tint(sun,-.03f),false,true);
        DrawCube({0,y-.06f,z-.37f},.32f,.09f,.06f,cream);
    }
    if (rider.personality == Personality::Controller) {
        const bool stop = rider.state == TrafficState::Waiting;
        const float paddle = stop ? 1.32f + (rider.protesting ? 0.16f * std::sin(time * 18) : 0) : 0.80f;
        softShape({0,y+.343f,-.03f},{.29f,.112f,.26f},controllerCap);
        softShape({0,y-.112f,0},{body.x*.96f,.069f,body.z*.96f},sun);
        softShape({.32f,y-.07f,.18f},{.09f,.085f,.087f},color);
        tube({.34f,y-.075f,.18f},{.51f,paddle,.18f},.028f,dark);
        softShape({.51f,paddle,.18f},{.135f,.135f,.056f},stop ? brick : jade);
        DrawCube({.51f,paddle,.238f},.133f,.029f,.012f,cream);
    } else if (walking && rider.personality != Personality::WalkGroup) {
        const float swing = 0.08f * std::sin(rider.wheel);
        DrawCube({0.28f, y + 0.09f + swing, 0.18f}, 0.22f, 0.095f, 0.27f, violet);
        DrawCube({0.28f, y + 0.113f + swing, 0.20f}, 0.19f, 0.06f, 0.22f, cream);
    }
    if (rider.personality == Personality::Social) {
        softShape({stroke.shift, y + body.y * 0.91f, z}, {body.x * 0.74f, 0.092f, 0.24f}, jade);
    }
}

void mochiPebble(const Rider& rider, bool walking, float impact = 0, float joy = 0,
                 float forward = 0, float time = 0) {
    constexpr Color lavender=mochiLavender;
    constexpr Color eyes=riderEyes;
    const MountedBody fit=mountedBody();
    const MountedStroke stroke = walking ? MountedStroke{} : mountedStroke(rider, time, .013f);
    const float y = walking ? .53f : 1.19f - fit.drop + stroke.rise;
    const float z = walking ? 0.0f : -0.19f;
    const float squash = std::abs(impact);
    const bool production = worldPreview.mascot == MascotShape::Production && !worldPreview.baselineCycling;
    const float bodyX=(production ? .423f*bunWidth : .553f)*(walking ? 1.f : fit.scale.x);
    const float bodyY=(production ? .423f : .395f)*(walking ? 1.f : fit.scale.y);
    const float bodyDepth=(production ? .423f*bunDepth : .373f)*(walking ? 1.f : fit.scale.z);
    softShape<16,28>({stroke.shift,y-.06f*forward,z+.10f*forward},
                     {bodyX*(1+.18f*squash),bodyY*(1-.24f*squash),bodyDepth},lavender,!production);
    for (int side : {-1, 1}) {
        // Both eyes have circular faces and sit flush with the curved front.
        rlPushMatrix();
        rlTranslatef(stroke.shift + side*.315f*bodyX, y+bodyY*.33f*(1-.24f*squash)-.06f*forward,
                     z+.89f*bodyDepth+.10f*forward);
        rlRotatef(side * 13.0f, 0, 1, 0);
        rlRotatef(-15, 1, 0, 0);
        softShape<8,12>({0, 0, 0}, {.038f,.038f,.027f}, eyes);
        rlPopMatrix();
        if (walking) {
            const Vector3 foot{side * 0.19f,
                0.083f + 0.05f * std::max(0.0f, side * std::sin(rider.wheel)),
                side * 0.08f * std::sin(rider.wheel)};
            softShape({side * (0.40f+.12f*joy), y - 0.14f + .38f*joy, z + 0.13f},
                      {0.087f, 0.105f, 0.079f}, lavender);
            softShape({foot.x, foot.y + 0.08f, foot.z},
                      {0.088f, 0.100f, 0.094f}, lavender);
            softShape(foot, {0.105f, 0.083f, 0.12f}, lavender);
        } else {
            const float thigh=worldPreview.baselineCycling ? .31f : bodyY*.91f;
            cyclistFoot(rider,side,{side*.22f+stroke.shift,y-thigh-.045f*forward,z+.08f*forward},lavender);
            const Vector3 hand{side * 0.29f, 0.965f, 0.275f};
            tube({stroke.shift + side*.31f,y-.13f,z+(worldPreview.baselineCycling ? .19f : .31f)+.07f*forward},
                 hand,.055f,lavender);
            softShape(hand, {0.064f, 0.063f, 0.067f}, lavender);
        }
    }
}

void actor(const Rider& rider, float base, float time, bool player, float response = 0,
           float impactDirection = 1, bool final = false, float ground = 0, float pitch = 0,
           float forward = 0) {
    const bool walking = onFoot(rider.personality);
    const float z = rider.z - base;
    const float heading = rider.junctionMotion != JunctionMotion::Road ? rider.heading :
                          walking ? rider.direction * 90.0f :
                          rider.direction < 0 ? 180.0f : 0.0f;
    if (worldPreview.baselineCycling) {
        if (player) {
            contactShadow(rider.x+.25f,z+.27f,.90f,walking ? .68f : 1.17f);
            if (!walking) {
                contactShadow(rider.x,z-.55f,.21f,.30f);
                contactShadow(rider.x,z+.55f,.21f,.30f);
            }
        } else contactShadow(rider.x+.12f,z+.10f,.57f,walking ? .42f : .91f,ground);
    } else {
        // Ground the shadow at the contact surface and align with the actual
        // heading. Airborne wheels lose their two concentrated contact spots.
        const float surface=player && !walking ? 0.f : ground;
        const float axis=heading*tau/360;
        const float offset=.55f*(worldPreview.longerBike ? 1.14f : 1.f);
        if (player) {
            rlDrawRenderBatchActive();
            rlDisableDepthMask();
        }
        const float breadth=walking ? .43f : .45f+.22f*std::abs(std::sin(axis));
        const float length=walking ? .36f : .45f+.27f*std::abs(std::cos(axis));
        contactShadow(rider.x+.08f,z+.10f,breadth,length,surface);
        if (player && !walking && ground<.09f) {
            for (float sign : {-1.f,1.f})
                contactShadow(rider.x+sign*offset*std::sin(axis),z+sign*offset*std::cos(axis),
                              .20f,.23f,surface+.002f);
        }
        if (player) {
            rlDrawRenderBatchActive();
            rlEnableDepthMask();
        }
    }
    rlPushMatrix();
    rlTranslatef(rider.x,ground,z);
    rlRotatef(heading, 0, 1, 0);
    rlRotatef(pitch,1,0,0);
    const float tip = final ? 70.0f * response : 24.0f * response;
    rlTranslatef(impactDirection * std::abs(response) * 0.15f, std::abs(response) * 0.07f, 0);
    // Ordinary roll comes from steering. Impact and bump poses still apply their own motion.
    float comparisonSway = 0.f;
    if (worldPreview.baselineCycling && !walking) {
        const float pace = rider.pace < 0 ? rider.speed : rider.pace;
        comparisonSway = std::sin(rider.wheel * 2.f) * std::min(1.f, pace * .32f) *
                         (rider.personality == Personality::Leisure ? 2.2f : 1.2f);
    }
    rlRotatef(-rider.lean * (player ? 88.0f : 57.2958f) + impactDirection * tip + comparisonSway, 0, 0, 1);
    if (!walking) {
        rlPushMatrix();
        if (worldPreview.longerBike) rlScalef(1,1,1.14f);
        commuter(rider.wheel,player ? violet : trafficColor(rider.personality),
                 rider.personality==Personality::Delivery,
                 player ? Personality::Leisure : rider.personality,player,rider.crank);
        rlPopMatrix();
    }
    if (walking) rlScalef(1 + 0.12f * std::abs(response), 1 - 0.16f * std::abs(response), 1);
    if (player) mochiPebble(rider, walking, response, 0, forward, time);
    else mascot(rider, trafficColor(rider.personality), time, std::abs(z) > 7.0f);
    rlPopMatrix();
}

void dustCloud(float x,float z,float age,float strength) {
    const float radius = (.12f+.25f*age)*strength;
    const Color powder = Fade(arcadePaper,.89f*(1-age*age));
    DrawSphereEx({x-.09f*age,.11f+.17f*age,z},radius,6,8,powder);
    DrawSphereEx({x+radius*.74f,.08f+.11f*age,z+.10f},radius*.69f,5,7,
                 Fade(ColorLerp(arcadePaper,arcadeGold,.23f),.89f*(1-age*age)));
}

void deliveryEffects(const Rider& rider, float baseZ, float time) {
    for (const DeliveryDust& dust : rider.dust)
        if (dust.remaining>0) dustCloud(dust.x,dust.z-baseZ,1-dust.remaining/deliveryDustSeconds,1.22f);
    if (rider.deliveryBurst <= 0) return;
    const float alpha = std::min(1.f,rider.deliveryBurst/.24f);
    rlPushMatrix();
    rlTranslatef(rider.x,0,rider.z-baseZ);
    rlRotatef(rider.deliveryHeading,0,1,0);
    for (int line=0;line<5;++line) {
        const float x = (line-2)*.31f;
        const float y = .52f+.19f*(line%3);
        const float z = -.43f-.10f*(line%2);
        const float length = 1.7f+.32f*(line%3)+.17f*std::sin(time*29.f+line);
        const Vector3 a{x-.062f,y,z}, b{x+.062f,y+.105f,z-.17f}, c{x+.055f,y-.08f,z-length};
        const Color motion = Fade(line%2 ? arcadeGold : arcadePaper,alpha);
        DrawTriangle3D(a,b,c,motion);
        DrawTriangle3D(c,b,a,motion);
    }
    rlPopMatrix();
}

void personalityMotion(const Rider& rider,float gap,float time,bool showcase=false) {
    if (rider.state == TrafficState::Braking || rider.state == TrafficState::Following)
        DrawSphere({rider.x, 0.59f, gap - rider.direction * 0.61f}, 0.085f, brick);
    if (rider.state == TrafficState::Drifting && std::abs(rider.x - rider.homeX) < 0.46f)
        DrawSphere({rider.x, 1.66f, gap}, 0.08f, sun);
    const float pace = rider.pace < 0 ? rider.speed : rider.pace;
    if (rider.personality == Personality::Racer && rider.state == TrafficState::Passing) {
        rlPushMatrix();
        rlTranslatef(rider.x,.72f,gap);
        rlRotatef(rider.junctionMotion!=JunctionMotion::Road ? rider.heading : rider.direction<0 ? 180.f : 0.f,
                  0,1,0);
        for (float x : {-.42f,-.24f,.27f}) {
            const Vector3 a{x,0,-.46f}, b{x+.08f,.07f,-.68f}, c{x+.01f,.01f,-1.97f};
            DrawTriangle3D(a,b,c,arcadePaper);
            DrawTriangle3D(c,b,a,arcadePaper);
        }
        rlPopMatrix();
    }
    if (rider.personality == Personality::Late && pace > 4.1f && std::sin(rider.wheel*2) > .2f &&
        (showcase || (gap > 1.2f && gap < 11.f))) {
        for (float x : {rider.x - .25f,rider.x - .08f}) {
            tube({x,1.78f,gap-.12f},{x-.07f,2.05f,gap+.02f},.037f,sun);
            DrawSphereEx({x,1.68f,gap-.16f},.046f,4,6,sun);
        }
    }
    if (onFoot(rider.personality) && rider.yieldTime > .62f) {
        DrawCube({rider.x, 1.07f + 0.045f * std::sin(time * 6), gap}, 0.14f, 0.21f, 0.14f, sun);
    }
}

void impactStars(Vector3 center,float age,float opacity) {
    for (int i=0;i<3;++i) {
        const float angle = i*tau/3 + 10.f*age;
        const Vector3 at{center.x+.61f*std::cos(angle),center.y+.095f*std::sin(angle*2),
                         center.z+.37f*std::sin(angle)};
        const float size = (.115f+.027f*std::sin(angle))*std::sqrt(opacity);
        rlPushMatrix();
        rlTranslatef(at.x,at.y,at.z);
        rlRotatef(55,1,0,0);
        rlRotatef(30+i*17+age*80,0,0,1);
        arcadeQuad({0,-size},{size*.28f,0},{0,size},{-size*.28f,0},Fade(arcadeGold,opacity));
        arcadeQuad({-size*.82f,0},{0,-size*.25f},{size*.82f,0},{0,size*.25f},Fade(arcadeGold,opacity));
        rlPopMatrix();
    }
}

float blendCycle(float from,float to,float progress) {
    return from + std::remainder(to-from,tau)*progress;
}

void drawImpactPose(const Rider& player,const CollisionAnimation& animation,float time) {
    const CollisionEvent& hit = animation.event;
    const float direction = hit.direction;
    const bool mounted = !hit.final && hit.kind != ImpactKind::RecoverableMotor;
    if (mounted) {
        const float progress = std::clamp((animation.elapsed-.09f)/.70f,0.f,1.f);
        const float follow = std::clamp((animation.elapsed-.09f)/.40f,0.f,1.f);
        const float recoil = std::sin(progress*tau*.5f)*(1-progress*.34f);
        const float wobble = std::sin(progress*2.5f*tau)*(1-progress);
        Rider bounce = player;
        bounce.x = hit.x+(player.x-hit.x)*follow+direction*.41f*recoil;
        bounce.z = hit.z+(player.z-hit.z)*follow;
        bounce.wheel = blendCycle(hit.wheel,player.wheel,follow);
        bounce.crank = blendCycle(hit.crank,player.crank,follow);
        actor(bounce,player.z,time,true,.60f*recoil+.42f*wobble,direction,false,.31f*recoil,-14.f*recoil);
        const float stars = std::clamp((.83f-animation.elapsed)/.27f,0.f,1.f);
        if (stars > 0 && animation.elapsed > .11f)
            impactStars({bounce.x,1.61f+.31f*recoil,bounce.z-player.z},animation.elapsed,stars);
        if (animation.elapsed < .55f)
            dustCloud(hit.x,hit.z-player.z-.48f,std::min(1.f,animation.elapsed/.55f),1.1f);
        return;
    }
    const float stage = std::clamp((animation.elapsed-.10f)/.34f,0.f,1.f);
    const float recover = hit.final ? 0.f : std::clamp((animation.elapsed-.51f)/.40f,0.f,1.f);
    const float settle = 1-recover*recover*(3-2*recover);
    const float tip = (hit.final ? 82.f : 70.f)*stage*settle;
    const float x = hit.x+(player.x-hit.x)*recover;
    const float z = (hit.z-player.z)*(1-recover);
    const float fallX = x+direction*.69f*stage*settle;
    const float fallZ = z+.30f*stage*settle;
    const float flight = .68f*std::sin(stage*tau*.5f);
    const float wheel = blendCycle(hit.wheel,player.wheel,recover);
    const float crank = blendCycle(hit.crank,player.crank,recover);
    contactShadow(fallX,fallZ,.80f,.58f);
    contactShadow(x,z,.53f,1.10f);
    rlPushMatrix();
    rlTranslatef(x-direction*.31f*stage*settle,.14f*stage*settle,z-.16f*stage*settle);
    rlRotatef(-direction*tip,0,0,1);
    rlRotatef(-direction*12.f*stage*settle,0,1,0);
    commuter(wheel,violet,false,Personality::Leisure,true,crank);
    rlPopMatrix();
    rlPushMatrix();
    rlTranslatef(fallX,.14f*stage*settle+flight,fallZ);
    rlRotatef(direction*(stage<1 ? 145.f*std::sin(stage*tau*.25f) : 145.f)*settle,0,0,1);
    if (stage<.18f || recover>.82f) {
        Rider mounted=player;
        mounted.wheel=wheel;
        mounted.crank=crank;
        mochiPebble(mounted,false,.35f*settle);
    } else mochiPebble(player,true,.63f*settle);
    rlPopMatrix();
    if (animation.elapsed>.15f && animation.elapsed<.89f) {
        const float age=std::clamp((animation.elapsed-.15f)/.74f,0.f,1.f);
        for(int puff=0;puff<4;++puff)
            dustCloud(hit.x+direction*puff*.24f,hit.z-player.z-.26f*puff,age,.75f+.23f*puff);
    }
    if (stage>.72f && (hit.final || animation.elapsed<.84f))
        impactStars({fallX,.89f,fallZ},time,hit.final ? .88f : .71f*settle);
}

template <typename Box>
void dorm(float side, float z, int block, Box box) {
    const float x = side * (8.7f + (block % 2 != 0 ? 0.45f : 0));
    const float front = x - side * 2.4f;
    constexpr float height = 7.9f;
    const float length = 13.0f + (std::abs(block) % 3) * 1.15f;
    box({x, height / 2, z}, 4.8f, height, length, cream);
    box({x, 0.40f, z}, 4.86f, 0.80f, length + 0.13f, brick);
    box({x, height, z}, 5.04f, 0.22f, length + 0.23f, roof);
    box({x, height + 0.2f, z}, 4.65f, 0.20f, length - 0.35f, tint(roof, 0.22f));
    // Low roof structures and parapets stay visible from the runner camera.
    for (float edge : {-1.0f, 1.0f}) {
        box({x + edge * 2.38f, height + 0.21f, z}, 0.17f, 0.29f, length, cream);
        box({x, height + 0.21f, z + edge * (length / 2 - 0.08f)}, 4.85f, 0.29f, 0.16f, cream);
    }
    const float stairEnd = block % 2 == 0 ? -3.4f : 3.4f;
    box({x + side * 0.7f, height + 0.65f, z + stairEnd}, 1.58f, 0.76f, 2.08f, brick);
    box({x + side * 0.7f, height + 1.05f, z + stairEnd}, 1.72f, 0.14f, 2.18f, cream);
    for (int i = 0; i < 3; ++i) {
        box({x - side * 0.48f, height + 0.36f, z - stairEnd + i * 0.66f},
                 0.98f, 0.16f, 0.37f, tint(roof, -0.22f));
        box({x - side * 0.52f, height + 0.45f, z - stairEnd + i * 0.66f},
                 0.80f, 0.058f, 0.29f, glass);
    }
    box({x, 3.95f, z - length / 2 - 0.015f}, 4.7f, 7.7f, 0.035f, tint(cream, -0.17f));

    // Five window levels. Larger balcony bays alternate with narrow window bays.
    for (int floor = 0; floor < 5; ++floor) {
        const float y = 1.17f + floor * 1.47f;
        for (int bay = 0; bay < 6; ++bay) {
            const float w = z + ((bay + 0.5f) / 6 - 0.5f) * (length - 0.45f);
            const bool balcony = (bay + std::abs(block)) % 3 != 2 && floor > 0;
            if (floor == 0 && (bay == 2 || bay == 3)) continue;
            box({front - side * 0.07f, y, w}, 0.14f, 1.10f, 1.72f,
                     balcony ? brick : tint(cream, -0.22f));
            box({front - side * 0.15f, y + 0.04f, w}, 0.039f, 0.85f, 1.29f, glass);
            box({front - side * 0.18f, y + 0.04f, w}, 0.035f, 0.86f, 0.04f, cream);
            if (balcony) {
                box({front - side * 0.33f, y - 0.46f, w}, 0.68f, 0.14f, 1.76f, cream);
                box({front - side * 0.61f, y - 0.22f, w}, 0.07f, 0.31f, 1.63f, tint(glass, -0.19f));
                box({front - side * 0.65f, y - 0.065f, w}, 0.10f, 0.046f, 1.72f, cream);
                if ((bay + floor + block) % 4 == 0) {
                    box({front - side * 0.67f, y - 0.15f, w + 0.27f}, 0.034f, 0.42f, 0.39f, violet);
                }
            }
        }
    }
    for (float end : {-length * 0.43f, length * 0.43f}) {
        box({front - side * 0.05f, 3.78f, z + end}, 0.15f, 7.45f, 0.34f, brick);
    }
    box({front - side * 0.10f, 0.91f, z}, 0.24f, 1.82f, 3.75f, dark);
    box({front - side * 0.52f, 1.90f, z}, 1.1f, 0.18f,
             block % 2 == 0 ? 4.1f : 3.15f, block % 2 == 0 ? roof : brick);
    box({front - side * 0.78f, 0.11f, z}, 1.55f, 0.22f, 4.35f, paving);
    for (float post : {-1.85f, 1.85f}) {
        box({front - side * 0.92f, 0.98f, z + post}, 0.17f, 1.77f, 0.17f, cream);
    }
}


std::array<std::array<Model, 12>, 2> dormModels{};
bool dormsPrepared = false;
RenderTexture2D sliceTarget{};
RenderTexture2D mochiTarget{};
RenderTexture2D lessonTarget{};
constexpr int swarmTile=112;
constexpr int swarmPhases=6;
constexpr Personality swarmRoles[]{Personality::Delivery,Personality::Racer,Personality::Late,
                                  Personality::Distracted,Personality::Leisure,Personality::Social};
RenderTexture2D swarmAtlas{};
std::array<RenderTexture2D, 2> destinations{};
std::array<RenderTexture2D, 2> postcardPhotos{};

Model uploadCampusMesh(const std::vector<Vector3>& vertices,const std::vector<Color>& colors) {
    Mesh mesh{};
    mesh.vertexCount = static_cast<int>(vertices.size());
    mesh.triangleCount = mesh.vertexCount / 3;
    mesh.vertices = static_cast<float*>(MemAlloc(mesh.vertexCount * 3 * sizeof(float)));
    mesh.colors = static_cast<unsigned char*>(MemAlloc(mesh.vertexCount * 4));
    for (int i = 0; i < mesh.vertexCount; ++i) {
        mesh.vertices[3*i] = vertices[i].x;
        mesh.vertices[3*i+1] = vertices[i].y;
        mesh.vertices[3*i+2] = vertices[i].z;
        mesh.colors[4*i] = colors[i].r;
        mesh.colors[4*i+1] = colors[i].g;
        mesh.colors[4*i+2] = colors[i].b;
        mesh.colors[4*i+3] = colors[i].a;
    }
    UploadMesh(&mesh, false);
    return LoadModelFromMesh(mesh);
}

std::array<std::array<Model,5>,2> canopyModels{};
std::array<std::array<std::array<Model,6>,2>,2> rearCampusModels{};

Model compileCanopy(float side,int variant) {
    std::vector<Vector3> vertices;
    std::vector<Color> colors;
    constexpr int rings=9, segments=14;
    const Color leafy=tint(lime,.04f*(variant-2));
    const auto lobe = [&](Vector3 center,Vector3 size,Color foliage) {
        const auto vertex = [&](int ring,int segment) {
            const float latitude=ring*tau/(2*rings), angle=segment*tau/segments;
            const float x=std::sin(latitude)*std::cos(angle);
            const float y=std::cos(latitude);
            const float z=std::sin(latitude)*std::sin(angle);
            const float shape=1+.04f*std::sin(angle*5.f)*std::sin(latitude);
            vertices.push_back({center.x+size.x*x*shape,center.y+size.y*y,center.z+size.z*z*shape});
            colors.push_back(tint(foliage,.24f*(-.37f*x+.81f*y-.44f*z)));
        };
        for(int r=0;r<rings;++r) for(int j=0;j<segments;++j) {
            vertex(r,j); vertex(r,j+1); vertex(r+1,j);
            vertex(r,j+1); vertex(r+1,j+1); vertex(r+1,j);
        }
    };
    lobe({-side*.66f,.53f,-1.13f},{2.27f,1.46f,2.11f},ColorLerp(jade,leafy,.58f));
    lobe({side*.59f,.85f,1.24f},{2.08f,1.69f,2.18f},leafy);
    lobe({-side*.38f,1.70f,.33f},{2.09f,1.40f,1.95f},tint(leafy,.15f));
    lobe({-side*1.21f,1.14f,.95f},{1.22f,1.08f,1.02f},ColorLerp(leafy,jade,.21f));
    lobe({side*1.14f,1.38f,-.91f},{1.37f,1.12f,1.40f},tint(leafy,.13f));
    return uploadCampusMesh(vertices,colors);
}

template <typename Draw>
Model compileCampusBoxes(Draw draw) {
    std::vector<Vector3> vertices;
    std::vector<Color> colors;
    const auto box = [&](Vector3 center,float width,float height,float length,Color color) {
        const float x=width/2, y=height/2, z=length/2;
        const Vector3 corners[]{
            {-x,-y,-z},{x,-y,-z},{x,y,-z},{-x,y,-z},
            {-x,-y,z},{x,-y,z},{x,y,z},{-x,y,z}
        };
        constexpr int triangles[]{
            0,2,1,0,3,2,4,5,6,4,6,7,0,4,7,0,7,3,
            1,2,6,1,6,5,3,7,6,3,6,2,0,1,5,0,5,4
        };
        for (int index : triangles) {
            const Vector3 corner=corners[index];
            vertices.push_back({center.x+corner.x,center.y+corner.y,center.z+corner.z});
            colors.push_back(color);
        }
    };
    draw(box);
    return uploadCampusMesh(vertices,colors);
}

Model compileDorm(float side,int block) {
    return compileCampusBoxes([&](auto box) { dorm(side,0,block,box); });
}

void foliage(float x, float z, int kind) {
    const float h = 1.65f + kind * 0.39f;
    const float width = kind == 1 ? 0.67f : 1.02f;
    contactShadow(x + 0.46f, z + 0.48f, width * 1.35f, 1.25f);
    tube({x, 0, z}, {x + 0.11f, h, z + 0.06f}, 0.12f, {161, 129, 105, 255});
    softShape({x - 0.40f * width, h + 0.11f, z + 0.25f}, {width * 0.80f, 0.72f, 0.74f}, jade, true);
    softShape({x + 0.33f * width, h + 0.26f, z - 0.22f}, {width * 0.79f, 0.82f, 0.79f}, lime, true);
    softShape({x - 0.12f, h + 0.66f + 0.17f * kind, z + 0.08f},
              {width * 0.71f, 0.69f, 0.69f}, tint(lime, 0.24f), true);
}

void streetFurniture(float side, float z, int block) {
    const float x = side * 4.55f;
    foliage(side * 5.28f, z - 5.8f, std::abs(block) % 3);
    foliage(side * 5.65f, z + 8.6f, (std::abs(block) + 1) % 3);
    for (int i = 0; i < 4; ++i) {
        softShape({side * 5.64f, 0.36f, z + 2.8f + 0.65f * i},
                  {0.41f, 0.36f, 0.58f}, i % 2 == 0 ? lime : tint(jade, 0.22f), true);
    }
    DrawCube({x, 0.46f, z - 2.6f}, 0.47f, 0.12f, 1.63f, brick);
    DrawCube({x + side * 0.19f, 0.69f, z - 2.6f}, 0.09f, 0.34f, 1.63f, brick);
    for (float leg : {-0.57f, 0.57f}) {
        DrawCube({x, 0.26f, z - 2.6f + leg}, 0.32f, 0.36f, 0.11f, dark);
    }
    tube({x, 0, z + 5.8f}, {x, 2.35f, z + 5.8f}, 0.055f, dark);
    tube({x, 2.35f, z + 5.8f}, {x - side * 0.43f, 2.35f, z + 5.8f}, 0.045f, dark);
    softShape({x - side * 0.44f, 2.31f, z + 5.8f}, {0.19f, 0.09f, 0.13f}, sun);

    DrawCube({side * 5.22f, 0.04f, z - 0.5f}, 1.20f, 0.08f, 3.3f, tint(paving, -0.18f));
    const int parked = std::abs(block) % 3 == 1 ? 1 : 2;
    for (int i = 0; i < parked; ++i) {
        rlPushMatrix();
        rlTranslatef(side * 5.21f, 0.08f, z - 1.18f + i * 1.24f);
        rlRotatef(side * 54.0f, 0, 1, 0);
        commuter(0, i == 0 ? jade : violet, false);
        rlPopMatrix();
    }
}

void campusBuilding(Zone zone, float side, float z) {
    const float x = side * 8.9f;
    const float face = x - side * 2.65f;
    if (zone == Zone::Qingfen) {
        DrawCube({x, 2.42f, z}, 5.3f, 4.84f, 13.3f, brick);
        DrawCube({x, 4.87f, z}, 5.5f, 0.16f, 13.45f, tint(brick, 0.25f));
        DrawCube({face - side * 0.065f, 1.25f, z}, 0.13f, 2.25f, 9.75f, glass);
        DrawCube({face - side * 0.47f, 2.45f, z - 1}, 1.02f, 0.18f, 8.9f, dark);
        DrawCube({face - side * 0.13f, 2.78f, z - 1}, 0.17f, 0.45f, 5.02f, violet);
        for (int row = 0; row < 4; ++row) {
            for (int hole = 0; hole < 13; ++hole) {
                DrawCube({face - side * 0.018f, 3.21f + row * 0.34f,
                          z - 5.35f + hole * 0.85f + (row % 2) * 0.22f},
                         0.044f, 0.14f, 0.31f, tint(brick, -0.35f));
            }
        }
    } else {
        DrawCube({x, 2.70f, z}, 5.3f, 5.4f, 14.6f, glass);
        DrawCube({x + side * 0.27f, 5.69f, z}, 5.0f, 0.63f, 13.75f, cream);
        DrawCube({x, 5.4f, z}, 5.52f, 0.23f, 14.9f, cream);
        for (int floor = 0; floor < 4; ++floor)
            DrawCube({face - side * 0.12f, 0.65f + floor * 1.38f, z}, 0.23f, 0.22f, 14.7f, cream);
        for (int bay = -4; bay <= 4; ++bay)
            DrawCube({face - side * 0.12f, 2.72f, z + bay * 1.79f}, 0.22f, 5.43f, 0.14f, cream);
        DrawCube({face - side * 0.59f, 1.94f, z}, 1.25f, 0.16f, 5.72f, tint(sun, -0.20f));
        DrawCube({face - side * 0.72f, 2.20f, z}, 0.18f, 0.37f, 5.7f, tint(dark, -0.10f));
    }
}

void secondGate(float z) {
    constexpr Color stone{234,229,215,255};
    constexpr Color base{126,137,146,255};
    constexpr float cap=4.06f;
    const auto face=[](Vector3 a,Vector3 b,Vector3 c,Vector3 d,Color color) {
        DrawTriangle3D(a,b,c,color);
        DrawTriangle3D(a,c,d,color);
        DrawTriangle3D(c,b,a,color);
        DrawTriangle3D(d,c,a,color);
    };
    struct Arch { float x,radius,spring; };
    constexpr Arch spans[]{{-2.76f,.91f,1.91f},{0,1.36f,2.35f},{2.76f,.91f,1.91f}};
    constexpr int segments=18;
    for (const Arch& arch : spans)
        for (int i=0;i<segments;++i) {
            const float a=tau*.5f*i/segments, b=tau*.5f*(i+1)/segments;
            const auto point=[&](float angle,float dist,float depth) {
                return Vector3{arch.x-std::cos(angle)*dist,arch.spring+std::sin(angle)*dist,z+depth};
            };
            for (float side : {-1.f,1.f}) {
                const Vector3 low=point(a,arch.radius,side*.53f);
                const Vector3 high=point(b,arch.radius,side*.53f);
                face(low,high,{high.x,cap,high.z},{low.x,cap,low.z},stone);
                face(point(a,arch.radius,side*.60f),point(b,arch.radius,side*.60f),
                     point(b,arch.radius+.17f,side*.60f),point(a,arch.radius+.17f,side*.60f),
                     tint(stone,i%2 ? .14f : -.05f));
            }
            face(point(a,arch.radius,-.53f),point(b,arch.radius,-.53f),
                 point(b,arch.radius,.53f),point(a,arch.radius,.53f),tint(stone,-.15f));
        }
    for (float side : {-1.f,1.f}) {
        for (float pier : {1.60f,3.97f}) {
            const float x=side*pier;
            DrawCube({x,2,z},pier>3 ? .62f : .49f,4.06f,1.06f,stone);
            DrawCube({x,.22f,z},.72f,.44f,1.17f,base);
            for (float depth : {-1.f,1.f}) {
                DrawCube({x,.51f,z+depth*.54f},.54f,.17f,.25f,tint(stone,-.07f));
                for (float paired : {-.105f,.105f})
                    DrawCylinderEx({x+paired,.59f,z+depth*.62f},
                                   {x+paired,3.51f,z+depth*.62f},.105f,.126f,10,stone);
                DrawCube({x,3.54f,z+depth*.61f},.58f,.17f,.26f,tint(stone,.13f));
            }
        }
    }
    DrawCube({0,4.08f,z},8.60f,.18f,1.22f,stone);
    DrawCube({0,4.23f,z},8.76f,.13f,1.31f,tint(stone,-.12f));
    DrawCube({0,4.46f,z},3.74f,.41f,1.14f,stone);
    DrawCube({0,4.70f,z},3.91f,.13f,1.26f,tint(stone,.15f));
    for (float side : {-1.f,1.f})
        DrawCylinderEx({side*2.07f,4.37f,z-.56f},{side*2.07f,4.37f,z+.56f},.17f,.17f,16,stone);
    // Stroke-built 清华园 plaque, facing approaching riders. No font asset.
    const auto stroke = [&](float base, float x, float y, float u, float v) {
        DrawLine3D({base - x * 0.24f, 4.30f + y * 0.31f, z - 0.584f},
                   {base - u * 0.24f, 4.30f + v * 0.31f, z - 0.584f}, dark);
    };
    const float q = 0.49f, h = 0, yuan = -0.48f;
    stroke(q,0,0.9f,0.15f,0.78f); stroke(q,0,0.63f,0.15f,0.5f); stroke(q,0,0.06f,0.19f,0.4f);
    for (float height : {0.92f,0.76f,0.61f}) stroke(q,0.32f,height,0.96f,height);
    stroke(q,0.65f,1,0.65f,0.60f); stroke(q,0.38f,0.06f,0.38f,0.5f);
    stroke(q,0.38f,0.5f,0.9f,0.5f); stroke(q,0.9f,0.5f,0.9f,0.06f);
    stroke(q,0.39f,0.36f,0.89f,0.36f); stroke(q,0.39f,0.22f,0.89f,0.22f);
    stroke(h,0.1f,0.6f,0.35f,0.97f); stroke(h,0.22f,0.77f,0.22f,0.47f);
    stroke(h,0.52f,0.92f,0.55f,0.59f); stroke(h,0.51f,0.59f,0.91f,0.58f);
    stroke(h,0.91f,0.58f,0.98f,0.72f); stroke(h,0.55f,0.69f,0.85f,0.88f);
    stroke(h,0,0.39f,1,0.39f); stroke(h,0.49f,0.48f,0.49f,0.05f);
    for (float edge : {0.02f,0.98f}) {
        stroke(yuan,edge,0.04f,edge,0.95f);
        stroke(yuan,0.02f,edge,0.98f,edge);
    }
    stroke(yuan,0.28f,0.72f,0.74f,0.72f); stroke(yuan,0.22f,0.54f,0.80f,0.54f);
    stroke(yuan,0.43f,0.52f,0.24f,0.22f); stroke(yuan,0.60f,0.52f,0.62f,0.25f);
    stroke(yuan,0.62f,0.25f,0.80f,0.25f); stroke(yuan,0.80f,0.25f,0.84f,0.36f);
}

void auditorium(float z, bool sculptedPediment = false) {
    const float x = 10.4f;
    DrawCube({x, 2.2f, z}, 6.0f, 4.4f, 8.3f, brick);
    DrawCube({x + 1.5f, 2.35f, z}, 5.2f, 4.7f, 9.6f, tint(brick, -0.10f));
    DrawCylinder({x,4.18f,z},2.72f,2.72f,sculptedPediment ? 1.24f : .72f,26,
                 sculptedPediment ? brick : cream);
    const float base = sculptedPediment ? 5.42f : 4.78f;
    if (sculptedPediment) DrawCylinder({x,base-.07f,z},2.79f,2.78f,.13f,28,tint(brick,-.28f));
    softShape({x,base,z},{2.65f,sculptedPediment ? 1.02f : 1.37f,2.65f},{124,167,154,255});
    DrawCube({x - 3.13f, 2.0f, z}, 0.16f, 3.24f, 5.8f, tint(brick, -0.28f));
    for (int door = -1; door <= 1; ++door) {
        const float dz = z + door * 1.49f;
        DrawCube({x - 3.24f, 1.12f, dz}, 0.07f, 2.06f, 0.91f, dark);
        softShape({x-3.24f,2.06f,dz},{.06f,.49f,.47f},dark);
        if (sculptedPediment) {
            DrawCube({x-3.242f,2.88f,dz},.075f,.41f,.42f,tint(brick,-.60f));
            DrawCube({x-3.26f,2.625f,dz},.12f,.063f,.55f,cream);
        }
    }
    for (float dz : {-2.60f, -0.87f, 0.87f, 2.60f}) {
        DrawCylinder({x - 4.32f, 0.41f, z + dz}, 0.17f, 0.22f, 2.94f, 9, cream);
        DrawCube({x - 4.32f, 3.38f, z + dz}, 0.48f, 0.20f, 0.43f, cream);
    }
    DrawCube({x - 3.75f, 3.59f, z}, 1.70f, 0.30f, 6.55f, cream);
    if (sculptedPediment) {
        const Vector3 a{x-3.21f,3.92f,z+3.28f};
        const Vector3 b{x-3.21f,3.92f,z-3.28f};
        const Vector3 peak{x-3.21f,5.18f,z};
        DrawTriangle3D(a,b,peak,brick);
        DrawTriangle3D(b,a,peak,brick);
        tube(a,peak,.085f,cream);
        tube(b,peak,.085f,cream);
        DrawCube({x-4.07f,3.94f,z},1.32f,.39f,5.35f,cream);
        DrawCube({x-4.38f,4.14f,z},.80f,.10f,5.45f,tint(cream,.15f));
    } else DrawTriangle3D({x-4.62f,3.71f,z+3.28f},{x-4.62f,3.71f,z-3.28f},
                          {x-4.62f,4.55f,z},cream);
    for (int step = 0; step < 4; ++step)
        DrawCube({x - 4.2f - step * 0.16f, 0.22f - step * 0.048f, z},
                 1.4f + step * 0.52f, 0.43f - step * 0.08f, 6.8f, paving);
    DrawCube({x - 5.8f, 0, z}, 1.4f, 0.025f, 6.7f, paving);
}

void plantedTree(float x, float z, int seed, int family, bool simple = false, float canopy = 1, float lift = 0) {
    const float jitter = ((seed * 73) % 37 - 18) / 24.0f;
    const float h = lift + (family == 1 ? 2.85f : family == 3 ? 1.42f : 2.21f + 0.35f * jitter);
    const float w = family == 1 ? 0.55f : family == 3 ? 0.57f : 1.08f + 0.29f * jitter;
    const float depth = w * canopy;
    contactShadow(x + 0.32f, z + 0.38f, w * 1.6f, w * 1.45f);
    tube({x, 0, z}, {x + jitter * 0.29f, h, z + 0.09f}, 0.09f + w * 0.03f, {161,129,105,255});
    if (family == 2) {
        for (int layer = 0; layer < 3; ++layer) {
            const float radius = w * (0.91f - layer * 0.23f);
            DrawCylinder({x, h * 0.48f + layer * 0.46f, z}, 0.10f, radius, h * 0.74f,
                         10, layer == 0 ? jade : tint(lime, 0.11f * layer));
        }
    } else {
        const Color spring = tint(lime, jitter * .16f);
        softShape<16,20>({x - w * 0.35f, h + 0.06f, z + depth * 0.30f},
                  {w * 0.79f, w * 0.70f, depth * 0.72f}, tint(jade,.12f), true, simple);
        softShape<16,20>({x + w * 0.29f, h + 0.28f, z - depth * 0.34f},
                  {w * 0.82f, w * 0.78f, depth * 0.81f}, spring, true, simple);
        softShape<16,20>({x, h + w * 0.72f, z + depth * 0.13f},
                  {w * 0.70f, w * 0.70f, depth * 0.72f}, tint(spring, 0.22f), true, simple);
    }
}

void basketballCourt(float x, float z, float time, int courtIndex) {
    // The miniature courts use the owner-selected purple palette and lighter keys.
    const Color court = worldPreview.baselineScenery ? Color{110, 166, 150, 255}
                                                     : Color{132, 111, 172, 255};
    const Color keyColor = worldPreview.baselineScenery ? tint(court, -.18f)
                                                        : Color{179, 156, 212, 255};
    // The raised slab keeps the court lines and actors on the playing surface.
    constexpr float courtTop = 0.055f;
    constexpr float lineHeight = 0.008f;
    DrawCube({x, courtTop / 2, z}, 8, courtTop, 12, court);
    for (float edge : {-1.0f, 1.0f}) {
        DrawCube({x + edge * 3.82f, courtTop + lineHeight / 2, z}, 0.065f, lineHeight, 11.6f, cream);
        DrawCube({x, courtTop + lineHeight / 2, z + edge * 5.80f}, 7.7f, lineHeight, 0.065f, cream);
        tube({x, 0, z + edge * 5.82f}, {x, 2.6f, z + edge * 5.82f}, 0.075f, dark);
        DrawCube({x, 2.50f, z + edge * 5.68f}, 1.3f, 0.77f, 0.08f, cream);
        DrawCircle3D({x, 2.18f, z + edge * 5.25f}, 0.28f, {1, 0, 0}, 90, brick);
    }
    for (float end : {-1.f, 1.f}) {
        const float key = z + end * 4.35f;
        DrawCube({x, courtTop + .002f, key}, 2.3f, .004f, 2.65f, keyColor);
        DrawCircle3D({x,courtTop+lineHeight,z+end*3.05f},1.16f,{1,0,0},90,cream);
    }
    DrawCube({x, courtTop + lineHeight / 2, z}, 7.7f, lineHeight, 0.061f, cream);
    DrawCircle3D({x, courtTop + lineHeight, z}, 1.18f, {1, 0, 0}, 90, cream);
    for (int i = 0; i < 3; ++i) {
        const float phase = time * (1.25f + .23f * i) + courtIndex;
        const float run = i == 2 ? 0 : std::sin(phase);
        Rider student{x + (i - 1) * 1.72f + .48f * run, z - 2.6f + 2.23f * i + run};
        student.personality = Personality::WalkGroup;
        student.variant = i;
        student.wheel = i == 2 ? 0 : time * 3.1f;
        actor(student, 0, time, false, 0, 1, false, courtTop);
    }
    const float cycle = std::fmod(time + courtIndex * .73f, 3.6f);
    const float launch = std::clamp((cycle - 1.8f) / 1.15f, 0.f, 1.f);
    const float drop = std::max(0.f, cycle - 2.95f);
    const float ballHeight = cycle < 1.8f ? .21f + .67f * std::abs(std::sin(cycle * 7.f))
        : std::max(.20f, .86f + 1.32f * launch + 6.0f * launch * (1-launch) - 4.6f * drop * drop);
    DrawSphereEx({x - 1.72f * (1-launch), ballHeight, z - 2.6f - 2.65f * launch},
                 .15f, 5, 8, {218, 149, 96, 255});
}

void roofHip(float x, float y, float z, float width, float length, float rise) {
    const float a = width / 2, b = length / 2;
    const Vector3 leftNear{x - a, y, z - b}, rightNear{x + a, y, z - b};
    const Vector3 leftFar{x - a, y, z + b}, rightFar{x + a, y, z + b};
    const Vector3 ridgeNear{x, y + rise, z - b * 0.62f}, ridgeFar{x, y + rise, z + b * 0.62f};
    DrawTriangle3D(leftNear, ridgeNear, rightNear, tint(roof, -0.11f));
    DrawTriangle3D(rightFar, ridgeFar, leftFar, roof);
    DrawTriangle3D(leftNear, leftFar, ridgeFar, roof);
    DrawTriangle3D(leftNear, ridgeFar, ridgeNear, roof);
    DrawTriangle3D(rightNear, ridgeNear, ridgeFar, tint(roof, -0.14f));
    DrawTriangle3D(rightNear, ridgeFar, rightFar, tint(roof, -0.14f));
}

void libraryWindows(float x, float z, int bays, int levels, bool arched) {
    for (int floor = 0; floor < levels; ++floor) {
        const float y = 1.22f + floor * 1.22f;
        for (int bay = 0; bay < bays; ++bay) {
            const float zz = z + (bay - (bays - 1) * 0.5f) * 1.13f;
            if (arched && floor == 0 && bay == bays / 2) continue;
            DrawCube({x, y, zz}, 0.095f, 0.76f, 0.76f, tint(paving, 0.12f));
            DrawCube({x - 0.07f, y, zz}, 0.050f, 0.65f, 0.62f, glass);
            if (arched && floor == 1) {
                softShape({x - 0.085f, y + 0.30f, zz}, {0.047f, 0.32f, 0.31f}, glass);
            }
            DrawCube({x - 0.11f, y, zz}, 0.041f, 0.71f, 0.048f, cream);
        }
    }
}

void mainLibrary(float z, float time) {
    // One compressed compound. The West wing is behind the Old Library from
    // the riding corridor; the North wing is across the connected court.
    constexpr Color masonry{180, 118, 100, 255};
    constexpr Color stone{219, 214, 197, 255};
    DrawCube({12.0f, 0.003f, z + 12}, 13.6f, 0.04f, 21.7f, stone);
    DrawCube({9.30f, 2.02f, z + 6.7f}, 4.8f, 4.04f, 11.0f, masonry);
    DrawCube({9.30f, 4.03f, z + 6.7f}, 5.04f, 0.15f, 11.26f, stone);
    roofHip(9.30f, 4.09f, z + 6.7f, 5.12f, 11.35f, 1.09f);
    libraryWindows(6.88f, z + 6.7f, 9, 3, true);
    DrawCube({6.65f, 0.82f, z + 6.7f}, 0.18f, 1.64f, 1.89f, dark);
    softShape({6.57f, 1.48f, z + 6.7f}, {0.09f, 0.66f, 0.95f}, dark);
    DrawCube({6.48f, 2.37f, z + 6.7f}, 0.16f, 0.55f, 3.45f, stone);
    for (int i = 0; i < 3; ++i)
        DrawCube({6.31f - i * 0.24f, 0.22f - i * 0.056f, z + 6.7f},
                 0.75f + i * 0.38f, 0.42f - i * 0.11f, 3.96f, stone);

    DrawCube({13.5f, 1.61f, z + 6.6f}, 4.0f, 3.22f, 10.6f, masonry);
    roofHip(13.5f, 3.25f, z + 6.6f, 4.17f, 10.77f, 0.83f);
    DrawCube({16.15f, 3.07f, z + 7.2f}, 4.35f, 6.14f, 10.8f, masonry);
    roofHip(16.15f, 6.17f, z + 7.2f, 4.55f, 11.1f, 1.06f);
    libraryWindows(13.95f, z + 7.2f, 9, 5, false);
    DrawCube({13.1f, 1.03f, z + 13.6f}, 2.3f, 2.06f, 3.6f, masonry);
    DrawCube({12.0f, 1.0f, z + 13.75f}, 0.17f, 1.78f, 1.7f, glass);

    DrawCube({12.0f, 2.38f, z + 18.9f}, 7.5f, 4.76f, 7.15f, stone);
    DrawCube({12.54f, 5.02f, z + 20.0f}, 6.25f, 0.53f, 4.63f, tint(roof, 0.18f));
    DrawCube({8.19f, 2.36f, z + 18.9f}, 0.16f, 4.10f, 6.37f, glass);
    for (int bay = -3; bay <= 3; ++bay)
        DrawCube({8.04f, 2.4f, z + 18.9f + bay * 1.03f}, 0.27f, 4.61f, 0.13f, stone);
    for (int floor = 1; floor <= 3; ++floor)
        DrawCube({8.10f, floor * 1.13f, z + 18.9f}, 0.26f, 0.14f, 6.46f, stone);
    DrawCube({7.69f, 2.17f, z + 18.9f}, 1.21f, 0.17f, 3.69f, tint(roof, -0.13f));
    DrawCube({9.8f, 1.77f, z + 13.2f}, 3.9f, 1.93f, 2.0f, stone);
    DrawCube({9.8f, 1.77f, z + 12.19f}, 3.8f, 1.39f, 0.075f, glass);

    constexpr float treeOffsets[]{1.14f, 11.75f, 22.3f};
    for (int i = 0; i < 3; ++i) plantedTree(5.9f, z + treeOffsets[i], 39 + i * 11, 1);
    for (int i = 0; i < 3; ++i) {
        const float rackZ = z + 14.43f + i * 0.72f;
        tube({5.43f, 0, rackZ}, {5.43f, 0.56f, rackZ}, 0.041f, roof);
        tube({5.43f, 0.56f, rackZ}, {5.83f, 0.56f, rackZ}, 0.041f, roof);
        if (i == 1) continue;
        rlPushMatrix();
        rlTranslatef(5.72f, 0.04f, rackZ);
        rlRotatef(71, 0, 1, 0);
        commuter(0, i == 0 ? violet : jade, false);
        rlPopMatrix();
    }
    DrawCube({5.7f, 0.48f, z + 10.0f}, 0.49f, 0.13f, 2.17f, tint(brick, 0.1f));
    for (int i = 0; i < 3; ++i) {
        const float movement = i == 1 ? 0.0f : 0.45f * std::sin(time * 1.8f + i);
        Rider reader{5.53f + movement, z + 8.5f + i * 1.18f};
        reader.personality = Personality::Pedestrian;
        reader.direction = i % 2 ? 1 : -1;
        reader.wheel = i == 1 ? 0 : time * 2.6f;
        actor(reader, 0, time, false);
    }
}

float junctionArmWidth(const Junction& junction, int singleArm) {
    if (singleArm == lunchSecondArm) return 3.9f;
    if (junction.layout == JunctionLayout::Residential) return 5.10f;
    if (junction.layout == JunctionLayout::Library) return 3.45f;
    return 4.20f;
}

bool hasJunctionArm(const Junction& junction, float side, int singleArm) {
    if (singleArm) return side == singleArm;
    return junction.layout != JunctionLayout::Library || side > 0;
}

float junctionArmOffset(const Junction& junction, float side) {
    return junction.layout == JunctionLayout::Dining && side < 0 ? 1.85f : 0.f;
}

void drawJunction(const Junction& junction, float centre, Signal signal, int singleArm,
                  bool lunch, float time, bool overhead) {
    const bool residential = junction.layout == JunctionLayout::Residential;
    const bool library = junction.layout == JunctionLayout::Library;
    const float width = junctionArmWidth(junction,singleArm);
    for (float side : {-1.0f, 1.0f}) {
        if (!hasJunctionArm(junction,side,singleArm)) continue;
        const float arm = centre + junctionArmOffset(junction,side);
        const float reach = lunch || overhead ? lunchArmEndX-campusRoadHalfWidth :
                            residential ? 17.0f : library ? 12.4f : 14.0f;
        // The arm meets the main road at the same height. The roadside strips
        // leave an opening of this same width.
        DrawCube({side * (campusRoadHalfWidth + reach / 2), -.10f, arm},reach,.20f,width,road);
        if (lunch || overhead) {
            const int outerStripe = width < 4.f ? 2 : 3;
            for (int stripe = -outerStripe; stripe <= outerStripe; ++stripe)
                DrawCube({side*4.45f,.009f,arm+stripe*.63f},1.64f,.008f,.29f,cream);
        }
        constexpr float sidewalkOuterEdge = 5.20f;
        const float sidewalkLength = campusRoadHalfWidth + reach - sidewalkOuterEdge;
        const float sidewalkX = side*(sidewalkOuterEdge+sidewalkLength/2);
        for (float edge : {-1.f,1.f}) {
            DrawCube({sidewalkX,.001f,arm+edge*(width/2+.65f)},sidewalkLength,.09f,1.30f,paving);
            DrawCube({sidewalkX,.048f,arm+edge*(width/2+.07f)},sidewalkLength,.10f,.14f,cream);
        }
        DrawCube({side * 6.24f,.009f,arm},.11f,.008f,width-.45f,cream);
        for (int i = 0; i < 3; ++i) {
            const float x = side * (7.1f + i * 1.25f);
            DrawCube({x,.009f,arm},.70f,.008f,.075f,cream);
        }
        plantedTree(side * (residential ? 9.5f : 10.2f), arm + width / 2 + 2.05f,
                    junction.block * 9 + (side > 0 ? 7 : 2), residential ? 0 : 1);
        constexpr float bikePadHeight = .062f;
        DrawCube({side * 7.13f,bikePadHeight/2,centre-4.02f},3.46f,bikePadHeight,1.82f,tint(grass,-.13f));
        for (int i = 0; i < 3; ++i) {
            const float x = side * (6.1f + i * 0.8f);
            DrawCylinder({x, 0, centre - 4.02f}, 0.042f, 0.047f, 0.52f, 6, roof);
        }
        rlPushMatrix();
        rlTranslatef(side * 7.18f,bikePadHeight,centre-4.13f);
        rlRotatef(side * 42, 0, 1, 0);
        commuter(0, residential ? violet : jade, false);
        rlPopMatrix();
    }
    for (float cross : {-4.25f, 4.25f}) {
        if (!overhead && cross < 0) continue;
        for (int i = -4; i <= 4; ++i)
            DrawCube({.74f*i,.013f,centre+cross},.41f,.012f,1.88f,cream);
        DrawCube({0,.013f,centre+cross+std::copysign(1.22f,cross)},6.43f,.012f,.18f,cream);
    }
    const Color lamp = signal == Signal::Stop ? Color{234, 112, 105, 255} :
                       signal == Signal::Prepare ? sun : jade;
    if (overhead) {
        const float z = centre - 3.1f;
        const float y = 3.27f;
        tube({3.72f,0,z},{3.72f,y,z},.095f,dark);
        tube({3.72f,y,z},{-.25f,y,z},.077f,dark);
        DrawCube({0,y-.03f,z-.10f},1.40f,.51f,.29f,arcadeInk);
        const bool flash = std::fmod(time*5.4f,1.f) < .56f;
        constexpr Signal phases[]{Signal::Stop,Signal::Prepare,Signal::Go};
        for (int i=0;i<3;++i) {
            const bool lit = phases[i] == signal && (signal != Signal::Prepare || flash);
            DrawSphereEx({(1-i)*.43f,y-.02f,z-.27f},.155f,7,12,lit ? lamp : Color{100,103,124,255});
        }
        return;
    }
    for (float side : {-1.0f, 1.0f}) {
        tube({side * 3.63f, 0, centre - side * 3.22f},
             {side * 3.63f, 1.95f, centre - side * 3.22f}, 0.053f, dark);
        DrawCube({side * 3.63f, 1.95f, centre - side * 3.22f}, 0.31f, 0.51f, 0.31f, dark);
        DrawSphereEx({side * 3.63f, 2.23f, centre - side * 3.22f}, 0.145f, 5, 10, lamp);
        if (lunch) continue;
        DrawCube({side * 5.77f, 0.72f, centre + 4.88f}, 0.14f, 1.45f, 0.15f, dark);
        DrawCube({side * 5.77f, 1.54f, centre + 4.88f}, 0.19f, 0.43f, 1.22f, jade);
    }
    if (library) {
        DrawCube({6.15f, 0.044f, centre + 7.5f}, 2.6f, 0.051f, 4.77f, paving);
        plantedTree(-6.5f, centre + 0.8f, 61, 2);
        DrawCube({-6.9f, 0.24f, centre + 2.62f}, 1.21f, 0.49f, 2.31f, paving);
    } else if (!residential) {
        DrawCube({8.9f, 0.032f, centre + 5.33f}, 4.45f, 0.053f, 3.80f, paving);
        DrawCube({8.20f, 1.98f, centre + 5.24f}, 2.65f, 0.21f, 2.63f, violet);
        for (float edge : {-1.0f, 1.0f})
            tube({8.2f + edge, 0, centre + 4.63f}, {8.2f + edge, 1.98f, centre + 4.63f}, 0.077f, dark);
    }
}

void groundName(float x, float height, float z, const char* label, float scale, Color color,
                bool siteIsTurned = false) {
    rlPushMatrix();
    rlTranslatef(x, height, z);
    rlRotatef(90, 1, 0, 0);
    if (!siteIsTurned) rlRotatef(180, 0, 0, 1);
    rlScalef(scale, scale, scale);
    DrawText(label, -MeasureText(label, 20) / 2, -10, 20, color);
    rlPopMatrix();
}

void academicWing(float x, float z, float width, float length, float height, Color wall, float side = 1) {
    DrawCube({x, height / 2, z}, width, height, length, wall);
    DrawCube({x, height + .10f, z}, width + .16f, .20f, length + .16f, tint(wall, .31f));
    const int floors = static_cast<int>(height / .94f);
    const float face = x - side * width / 2;
    DrawCube({x+side*width*.19f,height+.23f,z-length*.19f},width*.44f,.29f,length*.21f,roof);
    for (int floor = 1; floor < floors; ++floor) {
        const float y = .38f + floor * .94f;
        DrawCube({face - side * .025f, y, z}, .07f, .39f, length - .86f, tint(glass, -.22f));
        DrawCube({face - side * .09f, y - .24f, z}, .21f, .095f, length - .67f, cream);
    }
}

void teachingSix(float roadsideZ,float time,bool pedestrians=true) {
    // Turn the entire site around its entrance axis, including signs and paths.
    rlPushMatrix();
    rlTranslatef(0, 0, roadsideZ);
    if (teachingSide < 0) rlRotatef(180, 0, 1, 0);
    constexpr float z = 0;
    constexpr Color clay{193, 100, 75, 255};
    constexpr int segments = 12;
    const Vector3 corner{16.0f, 0, z - 3.8f};
    const auto arc = [&](int point, float radius, float y) {
        const float angle = point * tau / (4 * segments);
        return Vector3{corner.x + radius * std::cos(angle), y, corner.z + radius * std::sin(angle)};
    };
    if (worldPreview.teachingCourtyard) {
        // The courtyard is a compressed interpretation of the sunken plaza.
        // The path and game arrival coordinates continue past its near edge.
        DrawCube({12.8f,.068f,-4.65f},16.f,.13f,13.2f,paving);
        DrawCube({12.8f,.068f,8.58f},16.f,.13f,5.34f,paving);
        DrawCube({7.02f,.068f,3.94f},4.45f,.13f,3.98f,paving);
        DrawCube({17.55f,.068f,3.94f},6.50f,.13f,3.98f,paving);
        DrawCube({11.77f,.014f,3.94f},5.05f,.025f,3.98f,tint(paving,-.17f));
        DrawCube({11.77f,.080f,5.89f},5.05f,.15f,.19f,clay);
        for (int step=0;step<3;++step)
            DrawCube({11.77f,.078f-.024f*step,2.08f+.29f*step},4.85f,.068f,.30f,
                     tint(paving,.10f-.055f*step));
    } else DrawCube({12.8f,.039f,z},16.f,.08f,22.5f,paving);
    DrawCube({6.04f,.031f,z}, 5.48f,.052f,3.45f,tint(paving,.20f));
    DrawCube({10.6f,.082f,z}, 10.7f,.06f,5.2f,tint(paving,.20f));
    academicWing(10.4f,z-7.2f,8.1f,6.0f,5.15f,clay);
    academicWing(14.4f,z+7.65f,12.4f,6.3f,7.35f,tint(clay,-.10f));
    // Crisp angled ends and a connecting gallery frame the open entry plaza.
    rlPushMatrix();
    rlTranslatef(10.9f,0,z-3.9f);
    rlRotatef(23,0,1,0);
    DrawCube({0,1.95f,0},4.3f,3.9f,2.4f,clay);
    rlPopMatrix();
    DrawCube({14.7f,2.86f,z-.6f},2.05f,.44f,6.9f,clay);
    DrawCube({14.7f,3.68f,z-.6f},2.0f,1.19f,6.75f,glass);
    const Vector3 crown{corner.x,3.82f,corner.z};
    for (int i=0; i<segments; ++i) {
        DrawTriangle3D(crown,arc(i+1,6.5f,crown.y),arc(i,6.5f,crown.y),tint(clay,.30f));
        // Recessed horizontal window bands follow the curved wall.
        const Vector3 a=arc(i,6.42f,0), b=arc(i+1,6.42f,0);
        rlPushMatrix();
        rlTranslatef((a.x+b.x)*.5f,0,(a.z+b.z)*.5f);
        rlRotatef(-std::atan2(b.z-a.z,b.x-a.x)*57.29578f,0,1,0);
        const float length=std::hypot(b.x-a.x,b.z-a.z);
        DrawCube({0,1.89f,0},length+.016f,3.78f,.17f,clay);
        for (float y : {1.05f,2.13f,3.12f})
            DrawCube({0,y,worldPreview.teachingCourtyard ? -.12f : .12f},
                     length*.86f,.36f,.08f,glass);
        rlPopMatrix();
    }
    DrawCube({corner.x,1.87f,corner.z+3.25f},.18f,3.74f,6.5f,clay);
    DrawCube({corner.x+3.25f,1.87f,corner.z},6.5f,3.74f,.18f,clay);
    for(float side : {-1.f,1.f}) {
        DrawCube({8.18f,1.15f,z+side*1.20f},.25f,2.2f,.26f,clay);
        tube({5.68f,0,z+side*3.1f},{5.68f,2.25f,z+side*3.1f},.04f,dark);
        softShape({5.68f,2.22f,z+side*3.1f},{.16f,.105f,.16f},sun);
    }
    DrawCube({8.25f,2.25f,z},.78f,.22f,3.05f,clay);
    const float door = std::abs(teachingEntranceX) + .12f;
    DrawCube({door,1.16f,z},.22f,2.16f,2.85f,tint(clay,-.18f));
    DrawCube({door-.12f,1.12f,z},.055f,1.98f,1.86f,tint(glass,-.24f));
    DrawCube({door-.16f,1.12f,z},.065f,1.98f,.055f,cream);
    DrawCube({6.42f,.119f,z-.73f},2.45f,.011f,.54f,tint(clay,-.12f));
    groundName(10.4f,5.36f,z-7.2f,"A",.048f,cream,true);
    groundName(14.4f,7.56f,z+7.65f,"B",.048f,cream,true);
    groundName(18.45f,3.83f,z-1.15f,"C",.044f,cream,true);
    for(int i=0;i<5;++i) {
        const float x=10.0f+.91f*i;
        const float pz=z+(worldPreview.teachingCourtyard ? 5.67f+(i%2)*.66f : 2.55f+(i%2)*.95f);
        DrawCube({x,.15f,pz},.96f,.19f,.93f,tint(paving,-.15f));
        tube({x,.18f,pz},{x,2.6f,pz},.12f,{125,104,87,255});
        for(int layer=0;layer<3;++layer)
            DrawCylinder({x,1.25f+.54f*layer,pz},.04f,.63f-.12f*layer,1.04f,9,
                         layer==1 ? jade : tint(jade,layer==2?.18f:-.1f));
    }
    for(int i=0;i<3;++i) {
        const float rackZ = z-2.75f-i*.79f;
        tube({6.45f,.09f,rackZ-.22f},{6.45f,.56f,rackZ-.22f},.04f,dark);
        tube({6.45f,.56f,rackZ-.22f},{6.45f,.56f,rackZ+.22f},.04f,dark);
        tube({6.45f,.56f,rackZ+.22f},{6.45f,.09f,rackZ+.22f},.04f,dark);
        rlPushMatrix();
        rlTranslatef(6.06f,.09f,rackZ);
        rlRotatef(90,0,1,0);
        commuter(0,i%2 ? violet : jade,false);
        rlPopMatrix();
    }
    for(int i=0;pedestrians && i<2;++i) {
        Rider student{9.5f+i*1.7f+.65f*std::sin(time+i),z+1.78f-i*.46f};
        student.personality=Personality::WalkGroup;
        student.wheel=time*2;
        actor(student,0,time,false,0,1,false,.11f);
    }
    rlPopMatrix();
}

constexpr int trackPoints = 36;

Vector2 trackPoint(float width, float length, float radius, int index, bool historical) {
    if (!historical) {
        // Two bowed ends connect the straight sides. Insetting both width and
        // radius keeps the joins aligned across the eight lanes.
        constexpr int curveSegments = 12;
        constexpr int straightSegments = 6;
        constexpr int halfTrack = curveSegments + straightSegments;
        const int step = index % trackPoints;
        const int halfStep = step % halfTrack;
        const float side = step < halfTrack ? 1.f : -1.f;
        const float center = (width - radius) * side;
        if (halfStep >= curveSegments) {
            const float fraction = (halfStep - curveSegments) / float(straightSegments);
            return {center * (1 - 2 * fraction), length * side};
        }
        const float angle = (halfStep / float(curveSegments) - .5f) * (tau / 2);
        return {center + side * radius * std::cos(angle), side * length * std::sin(angle)};
    }
    constexpr int perCorner = 8;
    constexpr float halfPi = tau / 4;
    const int corner = (index / (perCorner + 1)) % 4;
    const float angle = (corner + (index % (perCorner + 1)) / float(perCorner)) * halfPi;
    return {(corner==0||corner==3 ? 1 : -1)*(width-radius)+radius*std::cos(angle),
            (corner<2 ? 1 : -1)*(length-radius)+radius*std::sin(angle)};
}

void trackRing(float x,float z,float width,float length,float radius,float stripe,float height,Color color,
               bool historical) {
    for(int i=0;i<trackPoints;++i) {
        const auto point = [&](int j, float inset) {
            const Vector2 p = trackPoint(width-inset,length-inset,radius-inset,j,historical);
            return Vector3{x+p.x,height,z+p.y};
        };
        const Vector3 a=point(i,0),b=point(i+1,0),c=point(i+1,stripe),d=point(i,stripe);
        DrawTriangle3D(a,c,b,color);
        DrawTriangle3D(a,d,c,color);
    }
}

void eastSportsField(float z,float time) {
    constexpr float x=-23.0f;
    constexpr float trackWidth = 16.5f;
    constexpr float trackLength = 12.8f;
    constexpr float trackSurface = 2.9f;
    constexpr Color turf{110,162,104,255};
    const bool historical = worldPreview.baselineScenery;
    const float radius = historical ? 3.3f : 5.0f;
    DrawCube({x,.005f,z},35,.045f,27.6f,paving);
    if (historical) {
        DrawCube({x,.03f,z},32,.012f,24.6f,turf);
    } else {
        // Fill the infield up to the track. The marked playing surface stays rectangular.
        constexpr float infieldInset = trackSurface - .03f;
        const auto infieldEdge = [&](int index) {
            const Vector2 p = trackPoint(trackWidth-infieldInset,trackLength-infieldInset,
                                         radius-infieldInset,index,false);
            return Vector3{x+p.x,.036f,z+p.y};
        };
        for (int i = 0; i < trackPoints; ++i)
            DrawTriangle3D({x,.036f,z},infieldEdge(i+1),infieldEdge(i),turf);
    }
    const int laneCount = historical ? 5 : 8;
    const float laneWidth = historical ? .54f : .3425f;
    trackRing(x,z,trackWidth,trackLength,radius,trackSurface,.044f,{185,99,94,255},historical);
    for (int boundary = 0; boundary <= laneCount; ++boundary) {
        const float inset = .08f + laneWidth * boundary;
        const float stripeWidth = historical ? .04f : .065f;
        trackRing(x,z,trackWidth-inset,trackLength-inset,radius-inset,stripeWidth,.051f,cream,historical);
    }
    for(int strip=0;strip<6;++strip)
        DrawCube({x+(strip-2.5f)*4.0f,.039f,z},4,.004f,18.4f,
                 strip%2 ? Color{118,170,110,255} : Color{126,177,116,255});
    if (historical) {
        for (int row=0;row<3;++row)
            DrawCube({x-17.3f-row*.35f,.12f+row*.16f,z},.44f,.25f+row*.30f,15,tint(paving,-.15f));
    } else {
        // The real East Sports Field has stands along both straight sides.
        // These fit inside the site's compressed footprint beside the outer lanes.
        for (float side : {-1.f,1.f})
            for (int row=0;row<3;++row) {
                const float height=.18f*(row+1);
                DrawCube({x,height/2,z+side*(13.0f+row*.32f)},19.f,height,.35f,tint(paving,-.15f));
            }
    }
    for(float side : {-1.f,1.f}) {
        DrawCube({x+side*11.97f,.044f,z},.07f,.005f,18.35f,cream);
        DrawCube({x,.044f,z+side*9.16f},24,.005f,.07f,cream);
        DrawCube({x+side*8.1f,.044f,z},.055f,.005f,18.3f,cream);
        // Retain the old entrance slabs for the historical comparison.
        if (historical)
            DrawCube({x+side*15.0f,.054f,z+side*11.8f},2.0f,.06f,1.5f,paving);
        DrawLine3D({x+side*10.9f,1.03f,z-1.5f},{x+side*10.9f,1.03f,z+1.5f},cream);
        for(float edge : {-1.f,1.f})
            tube({x+side*10.9f,.04f,z+edge*1.5f},{x+side*10.9f,1.58f,z+edge*1.5f},.04f,cream);
    }
    DrawCube({x,.044f,z},.055f,.005f,18.3f,cream);
    // One paved entrance connects the roadside sidewalk to the field fence gap.
    DrawCube({-5.42f,.027f,z},2.10f,.054f,2.3f,paving);
    for (float side : {-1.f,1.f}) {
        const float open = z + side * 1.40f;
        const float end = z + side * 11.6f;
        for (int i=0;i<4;++i) {
            const float pz = open + (end-open) * i / 3;
            tube({-6.16f,.05f,pz},{-6.16f,.83f,pz},.048f,jade);
        }
        for (float y : {.40f,.79f}) DrawLine3D({-6.16f,y,open},{-6.16f,y,end},jade);
    }
    for(int i=0;i<3;++i) {
        const float travel=std::fmod(time*.60f+i*11.5f,36.f);
        const float runnerInset = .08f + laneWidth * (1.5f + 2 * i);
        const float laneHalfWidth = historical ? 15.95f - .54f * i : trackWidth - runnerInset;
        const float laneHalfLength = historical ? 12.25f - .54f * i : trackLength - runnerInset;
        const float laneRadius = historical ? 2.75f - .54f * i : radius - runnerInset;
        const Vector2 p=trackPoint(laneHalfWidth,laneHalfLength,laneRadius,int(travel),historical);
        const Vector2 q=trackPoint(laneHalfWidth,laneHalfLength,laneRadius,int(travel)+1,historical);
        const float f=travel-std::floor(travel);
        Rider runner{x+p.x+(q.x-p.x)*f,z+p.y+(q.y-p.y)*f};
        runner.personality=Personality::WalkGroup;
        runner.junctionMotion=JunctionMotion::Turning;
        runner.heading=std::atan2(q.x-p.x,q.y-p.y)*57.29578f;
        runner.wheel=time*5;
        actor(runner,0,time,false,0,1,false,.044f);
    }
}

void basketballComplex(float z,float time) {
    DrawCube({19.25f,.004f,z},27.5f,.074f,20.3f,paving);
    for(int row=0;row<2;++row) {
        for(int column=0;column<2;++column) {
            const int court=row*2+column;
            rlPushMatrix();
            rlTranslatef(12.4f+13.65f*column,0,z+(row==0?-4.6f:4.6f));
            rlRotatef(90,0,1,0);
            basketballCourt(0,0,time+court*.63f,court);
            rlPopMatrix();
        }
    }
    // Long boundaries and a road-facing gate keep the way to the courts clear.
    for(float edge : {-1.f,1.f}) {
        const float ez=z+edge*10.85f;
        for(int i=0;i<10;++i)
            tube({6.8f+i*2.88f,-.015f,ez},{6.8f+i*2.88f,1.0f,ez},.045f,jade);
        DrawLine3D({6.8f,.92f,ez},{32.72f,.92f,ez},jade);
        DrawLine3D({6.8f,.45f,ez},{32.72f,.45f,ez},jade);
    }
    for (float half : {-1.f,1.f}) {
        const float open = z + 1.35f * half;
        const float corner = z + 10.85f * half;
        for (int i = 0; i < 4; ++i) {
            const float pz = open + (corner - open) * i / 3;
            tube({6.8f,-.015f,pz},{6.8f,1.0f,pz},.045f,jade);
        }
        for (float y : {.45f,.92f}) DrawLine3D({6.8f,y,open},{6.8f,y,corner},jade);
    }
    DrawCube({5.73f,.046f,z},1.75f,.06f,2.2f,paving);
    for(float side : {-1.f,1.f}) {
        const float benchZ = z + 4.2f*side;
        DrawCube({6.02f,.37f,benchZ},.55f,.16f,1.52f,brick);
        for (float leg : {-.53f,.53f})
            DrawCube({6.02f,.164f,benchZ+leg},.34f,.25f,.12f,dark);
        plantedTree(6.1f,z+8.2f*side,31+int(side),1);
    }
}

void avenueTree(float side,float z,int seed) {
    const float x = side*(5.50f+.12f*(seed%3));
    const float height = 4.38f+.17f*(seed%5);
    const Color bark{161,129,105,255};
    tube({x,0,z},{x, height,z},.18f,bark);
    for (float branch : {-1.f,1.f})
        tube({x,height-.85f,z},{x+branch*.88f,height+.26f,z+branch*.76f},.102f,bark);
    const Model& canopy=canopyModels[side>0 ? 1 : 0][seed%5];
    if (canopy.meshCount) DrawModelEx(canopy,{x,height,z},{0,1,0},0,
                                     worldPreview.baselineScenery ? Vector3{1,1,1} : Vector3{1.12f,1,1.20f},WHITE);
    if (worldPreview.baselineScenery) {
        const float shadeX=x-side*1.29f+1.36f;
        contactShadow(shadeX,z+1.52f,3.63f,3.05f,.005f);
        contactShadow(shadeX-.44f,z+.64f,1.92f,2.08f,.008f);
        contactShadow(x+.28f,z+.41f,1.05f,1.34f,.036f);
    } else {
        // Stretch one canopy shadow back to the trunk in the direction opposite
        // the spring key light (-.37, .81, -.44). The road and lawn receive it
        // below the raised sidewalks and planters.
        constexpr float shadowAngle = .872f;
        const float offset = height * .49f;
        const float shadeX=x+offset*.64f, shadeZ=z+offset*.77f;
        const float bias=(seed%11)*.00008f;
        contactShadow(shadeX,shadeZ,3.65f,2.05f,bias,66,shadowAngle);
    }

}

void plantedFrontage(float side, float z, int block, bool residential) {
    // Mature crowns overlap lengthwise. Their roots and branches stay behind the sidewalk.
    const float path = residential ? (side < 0 ? 9.0f : 11.0f) : 11.5f;
    for (float end : {0.f, 24.f}) {
        const float edge = path + (end == 0 ? -1.58f : 1.58f);
        const float center = (edge + end) * .5f;
        const float bedLength = std::abs(edge - end) - .65f;
        DrawCube({side * 5.98f, .028f, z + center}, 1.61f, .06f, bedLength, tint(grass,-.13f));
        softShape({side*5.65f,.24f,z+center},{.37f,.29f,bedLength*.40f},
                  tint(jade,.24f),true,true);
    }
    for (int i=0;i<4;++i) {
        const int seed = block*41+i*17+int(side>0);
        const float along = z+2.2f+i*6.1f+.15f*(seed%5);
        if (residential && std::abs(along-z-path)<2.2f) continue;
        avenueTree(side,along,seed);
    }
    DrawCube({side*6.42f,.047f,z+path},2.5f,.088f,3.15f,paving);
    if (!residential) {
        const bool tall=(block+int(side>0))%2==0;
        const float x=side*(tall?10.05f:10.6f);
        academicWing(x,z+11.5f,4.8f,tall?8.8f:11.4f,tall?4.1f:2.85f,
                     tall?tint(brick,.32f):cream,side);
        DrawCube({side*7.12f,.045f,z+path},2.15f,.085f,3.0f,paving);
        DrawCube({side*(std::abs(x)-2.43f),.77f,z+11.5f},.11f,1.48f,1.4f,dark);
        const float court = block % 2 ? 20.2f : 3.7f;
        DrawCube({side*9.10f,.029f,z+court},4.9f,.056f,5.1f,paving);
        for (float end : {-1.f,1.f}) {
            DrawCube({side*10.88f,.21f,z+court+end*.79f},.76f,.24f,1.4f,brick);
            softShape({side*10.88f,.44f,z+court+end*.79f},{.34f,.27f,.67f},lime,true,true);
        }
        DrawCube({side*8.6f,.38f,z+court},.56f,.14f,1.8f,roof);
    }
}

void studentCenter(float z) {
    // The university guide identifies this light grey, curved Student Activity Center.
    constexpr Color wall{191,194,189,255};
    constexpr int panels = 23;
    constexpr float panelAngle = .112f;
    constexpr float innerRadius = 10.61f, outerRadius = 14.56f;
    constexpr float roofHeight = 3.58f;
    const auto point = [z](float angle,float radius,float height) {
        return Vector3{3.f+radius*std::cos(angle),height,z+radius*std::sin(angle)};
    };
    DrawCube({8.15f,.031f,z},8.95f,.06f,16.f,paving);
    DrawCube({5.05f,.063f,z},3.45f,.022f,3.4f,tint(paving,.19f));
    for (int i=0;i<panels;++i) {
        const float start=(i-panels/2.f)*panelAngle;
        const float end=(i+1-panels/2.f)*panelAngle;
        const Vector3 innerStart = point(start,innerRadius,roofHeight);
        const Vector3 innerEnd = point(end,innerRadius,roofHeight);
        const Vector3 outerStart = point(start,outerRadius,roofHeight);
        const Vector3 outerEnd = point(end,outerRadius,roofHeight);
        DrawTriangle3D(innerStart,innerEnd,outerEnd,tint(wall,.20f));
        DrawTriangle3D(innerStart,outerEnd,outerStart,tint(wall,.20f));
        // Use the same segment endpoints for adjacent walls and roof. Independent
        // tangent boxes left notches and open seams on the outer edge.
        const Vector3 innerBase = point(start,innerRadius,0);
        const Vector3 innerNext = point(end,innerRadius,0);
        const Vector3 outerBase = point(start,outerRadius,0);
        const Vector3 outerNext = point(end,outerRadius,0);
        DrawTriangle3D(innerBase,innerNext,innerEnd,wall);
        DrawTriangle3D(innerBase,innerEnd,innerStart,wall);
        DrawTriangle3D(outerBase,outerEnd,outerNext,wall);
        DrawTriangle3D(outerBase,outerStart,outerEnd,wall);
        if (i==0) {
            DrawTriangle3D(innerBase,innerStart,outerStart,wall);
            DrawTriangle3D(innerBase,outerStart,outerBase,wall);
        }
        if (i==panels-1) {
            DrawTriangle3D(innerNext,outerEnd,innerEnd,wall);
            DrawTriangle3D(innerNext,outerNext,outerEnd,wall);
        }
        const float angle=(start+end)/2;
        const Vector3 windowOrigin=point(angle,innerRadius-.025f,0);
        rlPushMatrix();
        rlTranslatef(windowOrigin.x,windowOrigin.y,windowOrigin.z);
        rlRotatef(-angle*RAD2DEG,0,1,0);
        for (int floor=0;floor<3;++floor)
            DrawCube({0,.77f+floor*1.02f,0},.055f,.54f,.74f,glass);
        rlPopMatrix();
    }
    for (float side : {-1.f,1.f}) {
        DrawCube({9.4f,.23f,z+side*3.5f},2.0f,.36f,.54f,tint(wall,-.18f));
        plantedTree(7.5f,z+side*6.9f,side > 0 ? 31 : 12,1);
        for (int bike = 0; bike < 3; ++bike) {
            rlPushMatrix();
            rlTranslatef(4.56f,.069f,z+side*(4.6f+bike*1.34f));
            rlRotatef(26,0,1,0);
            commuter(0,bike%2 ? violet : jade,false);
            rlPopMatrix();
        }
    }
}

void canteenSign(float y, float z) {
    // Stylized strokes for 紫荆园, built in world space to avoid a font dependency.
    const auto stroke = [y,z](int character, float x, float v, float endX, float endV) {
        const float left = (1-character)*1.12f + .44f;
        constexpr Color gold{255,215,107,255};
        tube({left-.88f*x,y+.62f*v,z},
             {left-.88f*endX,y+.62f*endV,z},.033f,gold);
    };
    stroke(0,.23f,1,.23f,.62f); stroke(0,.23f,.86f,.48f,.86f);
    stroke(0,.08f,.85f,.08f,.65f); stroke(0,.02f,.63f,.48f,.72f);
    stroke(0,.58f,1,.58f,.66f); stroke(0,.59f,.79f,.94f,.93f);
    stroke(0,.58f,.66f,.93f,.66f);
    stroke(0,.49f,.60f,.30f,.43f); stroke(0,.30f,.43f,.58f,.44f);
    stroke(0,.73f,.54f,.31f,.26f); stroke(0,.31f,.26f,.78f,.32f);
    stroke(0,.74f,.40f,.92f,.23f); stroke(0,.55f,.26f,.55f,.02f);
    stroke(0,.34f,.20f,.13f,.05f); stroke(0,.70f,.19f,.91f,.06f);
    stroke(1,.05f,.80f,.96f,.80f); stroke(1,.28f,1,.28f,.67f);
    stroke(1,.69f,1,.69f,.67f); stroke(1,.08f,.56f,.62f,.56f);
    stroke(1,.04f,.35f,.67f,.35f); stroke(1,.24f,.54f,.23f,.30f);
    stroke(1,.23f,.30f,.11f,.04f); stroke(1,.50f,.53f,.50f,.04f);
    stroke(1,.77f,.58f,.77f,.24f); stroke(1,.94f,.65f,.94f,.05f);
    stroke(1,.94f,.05f,.81f,.05f);
    for (float edge : {.05f,.95f}) {
        stroke(2,edge,.05f,edge,.95f);
        stroke(2,.05f,edge,.95f,edge);
    }
    stroke(2,.28f,.71f,.72f,.71f); stroke(2,.20f,.53f,.81f,.53f);
    stroke(2,.41f,.52f,.29f,.25f); stroke(2,.61f,.52f,.61f,.27f);
    stroke(2,.61f,.27f,.78f,.27f);
}

constexpr Color canteenWall{211,209,204,255}, canteenBands{243,235,213,255};
constexpr Color canteenGlass{62,118,152,255}, canteenDarkGlass{48,86,113,255};
std::array<Model,2> canteenShells{};

Model compileCanteenShell(bool rounder) {
    constexpr float roofHeight=6.92f;
    const float radiusX=rounder ? 10.65f : 11.55f;
    const float radiusZ=rounder ? 6.25f : 5.45f;
    const float middle=2.30f+radiusZ;
    std::vector<Vector3> vertices;
    std::vector<Color> colors;
    const auto triangle=[&](Vector3 a,Vector3 b,Vector3 c,Color tone) {
        vertices.insert(vertices.end(),{a,b,c});
        colors.insert(colors.end(),3,tone);
    };
    const auto quad=[&](Vector3 a,Vector3 b,Vector3 c,Vector3 d,Color tone) {
        triangle(a,b,c,tone);
        triangle(a,c,d,tone);
        triangle(c,b,a,tone);
        triangle(d,c,a,tone);
    };
    const auto ring=[&](float angle,float height,float edge) {
        return Vector3{(radiusX+edge)*std::cos(angle),height,middle+(radiusZ+edge)*std::sin(angle)};
    };
    constexpr int bays=64;
    for (int i=0;i<bays;++i) {
        const float a=tau*i/bays, b=tau*(i+1)/bays;
        const float shade=.068f*std::cos(a+tau/8);
        const auto ribbon=[&](float low,float high,float edge,Color color) {
            quad(ring(a,low,edge),ring(b,low,edge),ring(b,high,edge),ring(a,high,edge),tint(color,shade));
        };
        for (int level=0;level<4;++level) {
            const float floor=.24f+level*1.60f;
            ribbon(floor,floor+1.55f,0,level==3 ? canteenGlass : tint(canteenDarkGlass,.065f*((i+level)%4)));
            ribbon(floor-.03f,floor+.37f,.11f,canteenBands);
            ribbon(floor+1.42f,floor+1.56f,.095f,canteenBands);
            const float mullion=a+(b-a)*.088f;
            quad(ring(a,floor+.38f,.023f),ring(mullion,floor+.38f,.023f),
                 ring(mullion,floor+1.42f,.023f),ring(a,floor+1.42f,.023f),tint(canteenGlass,.27f));
        }
        // The top screened level and roof wrap around both wings.
        for (float y : {5.63f,5.92f,6.22f,6.52f}) ribbon(y,y+.105f,.14f,canteenBands);
        ribbon(6.63f,roofHeight,.17f,canteenBands);
        triangle({0,roofHeight,middle},ring(b,roofHeight,.17f),ring(a,roofHeight,.17f),tint(canteenWall,.13f));
    }
    return uploadCampusMesh(vertices,colors);
}

void lunchCanteen(float z,bool miniature=false,bool rounder=true) {
    // The signed entry is shared by both shell variants and every view of the canteen.
    constexpr Color wall=canteenWall, bands=canteenBands, blue=canteenGlass, glassShade=canteenDarkGlass;
    const float front=z+2.30f;
    const float centreWidth=rounder ? 3.24f : 3.08f;
    const float pierHeight=rounder ? 9.42f : 9.14f;
    DrawCube({0,.035f,z-.14f},miniature ? 22.5f : 27.f,.070f,8.4f,paving);
    DrawCube({0,.097f,front-.78f},5.86f,.13f,2.07f,bands);
    DrawCube({0,.152f,front-.52f},5.43f,.11f,1.65f,paving);
    DrawModel(canteenShells[rounder],{0,0,z},1,WHITE);
    const float glassFront=front-.25f;
    DrawCube({0,4.23f,glassFront+.44f},centreWidth,8.40f,.86f,blue);
    DrawCube({0,1.15f,glassFront-.13f},centreWidth,.052f+2.21f,.39f,glassShade);
    for (float side : {-1.f,1.f}) {
        const float x=side*(centreWidth*.5f+.81f);
        DrawCube({x,pierHeight/2,glassFront+.91f},1.68f,pierHeight,2.38f,wall);
        DrawCube({x,pierHeight+.07f,glassFront+.91f},1.75f,.15f,2.46f,bands);
        for (int i=0;i<8;++i) {
            const float y=.63f+i*.99f;
            DrawCube({x,y,glassFront-.293f},.88f,.55f,.048f,glassShade);
            DrawCube({x,y+.01f,glassFront-.325f},.72f,.40f,.036f,tint(blue,.22f));
            DrawCube({x,y,glassFront-.35f},.048f,.43f,.035f,wall);
        }
        for (int bike=0;bike<4;++bike) {
            const float xBike=side*(5.01f+bike*1.0f);
            rlPushMatrix();
            rlTranslatef(xBike,.077f,front-.63f+.14f*bike);
            rlRotatef(13.f*side,0,1,0);
            commuter(0,bike%2 ? violet : jade,false);
            rlPopMatrix();
        }
        for (int hedge=0;hedge<3;++hedge)
            softShape({side*(4.20f+.76f*hedge),.39f,front+.67f},{.56f,.39f,.34f},
                      ColorLerp(jade,lime,.50f),true,true);
    }
    for (int beam=0;beam<7;++beam) {
        const float y=2.84f+beam*.84f;
        DrawCube({0,y,glassFront-.055f},centreWidth+.058f,.18f,.34f,bands);
    }
    for (int bar=-2;bar<=2;++bar) {
        const float x=bar*centreWidth*.158f;
        DrawCube({x,4.25f,glassFront-.08f},.041f,7.95f,.075f,tint(blue,.36f));
        DrawCube({x,1.12f,glassFront-.345f},.063f,2.07f,.050f,bands);
        if (bar!=0) DrawCube({x+.085f,.89f,glassFront-.38f},.042f,.25f,.039f,wall);
    }
    DrawCube({0,8.47f,glassFront+.52f},centreWidth+.18f,.20f,2.47f,bands);
    DrawCube({0,2.31f,glassFront-.40f},centreWidth+.20f,.13f,.75f,wall);
    DrawCylinderEx({0,7.68f,glassFront-.15f},{0,7.68f,glassFront-.38f},.53f,.53f,32,arcadePaper);
    canteenSign(2.44f,glassFront-.215f);
}

void roadsideBicycleBay(float baseZ) {
    const float center = lunchBikeBay[1] - baseZ;
    DrawCube({4.89f,.025f,center},2.95f,.06f,10.4f,tint(paving,-.14f));
    DrawCube({6.08f,.04f,center},1.36f,.08f,10.65f,paving);
    DrawCube({3.36f,.09f,center},.12f,.18f,10.4f,cream);
    for (float edge : {-5.2f,5.2f})
        DrawCube({4.5f,.09f,center+edge},2.4f,.18f,.12f,cream);
    for (float position : lunchBikeBay) {
        const float z = position - baseZ;
        tube({5.12f,.06f,z-.43f},{5.12f,.58f,z-.43f},.045f,roof);
        tube({5.12f,.58f,z-.43f},{5.12f,.58f,z+.43f},.045f,roof);
        tube({5.12f,.58f,z+.43f},{5.12f,.06f,z+.43f},.045f,roof);
        rlPushMatrix();
        rlTranslatef(4.68f,.06f,z);
        rlRotatef(11.f,0,1,0);
        commuter(0,violet,false);
        rlPopMatrix();
    }
}

void lunchSpeedBump(float z) {
    for (int i=0;i<12;++i) {
        const float x=-3.27f+i*.55f;
        DrawCylinderEx({x,0,z},{x+.54f,0,z},.112f,.112f,10,
                       i%2 ? Color{234,189,56,255} : Color{58,54,58,255});
    }
    for(float side : {-1.f,1.f})
        DrawCube({side*2.37f,.006f,z-.9f},.83f,.01f,.15f,cream);
}

void crossingVehicle(const Rider& rider,float z,float time=0) {
    const bool shuttle=rider.vehicle==Vehicle::Shuttle;
    const float length = vehicleLength(rider.vehicle);
    const float height=shuttle ? 1.86f : 1.25f;
    contactShadow(rider.x,z,length*.65f,1.01f);
    rlPushMatrix();
    rlTranslatef(rider.x,0,z);
    rlRotatef(rider.heading,0,1,0);
    const bool headlights=rider.flashingHeadlights && std::fmod(time*5.4f,1.f)<.56f;
    const Color body=shuttle ? shuttlePaint : carPaint;
    DrawCube({0,.54f,0},vehicleWidth,.68f,length,body);
    DrawCube({0,height*.65f,shuttle ? 0.f : -.12f},1.44f,height*.59f,length*(shuttle?.94f:.57f),body);
    for(float side : {-1.f,1.f}) {
        for(int window=0;window<(shuttle ? 5 : 2);++window)
            DrawCube({side*.728f,height*.74f,(window-(shuttle ? 2.f : .5f))*.87f},.038f,.45f,.70f,glass);
        for(float end : {-1.f,1.f}) {
            tube({side*.68f,.28f,end*length*.31f},{side*.81f,.28f,end*length*.31f},.255f,dark);
            const Vector3 hub{side*.824f,.28f,end*length*.31f};
            for (int spoke=0;spoke<4;++spoke) {
                const float angle=rider.wheel+spoke*tau/4;
                DrawLine3D(hub,{hub.x,hub.y+.18f*std::sin(angle),hub.z+.18f*std::cos(angle)},cream);
            }
        }
        DrawCube({side*.50f,.50f,length*.503f},.21f,.16f,.03f,headlights ? arcadeGold : cream);
        if (headlights) {
            const float front=length*.52f;
            DrawTriangle3D({side*.47f,.158f,front},
                           {side*.49f-.43f,.156f,front+16.f},
                           {side*.49f+.43f,.156f,front+16.f},Fade(arcadeGold,.28f));
        }
    }
    DrawCube({0,height*.71f,length*(shuttle?.474f:.249f)},1.25f,.40f,.05f,glass);
    rlPopMatrix();
}

float ease(float x) {
    const float t = std::clamp(x,0.f,1.f);
    return t*t*(3.f-2.f*t);
}

void drawAmbulance(float x, float z, float elapsed) {
    contactShadow(x,z,1.15f,2.3f);
    rlPushMatrix();
    rlTranslatef(x,0,z);
    DrawCube({0,.72f,0},1.66f,.92f,3.85f,cream);
    DrawCube({0,1.38f,-.44f},1.62f,1.0f,2.9f,cream);
    DrawCube({0,1.25f,1.21f},1.51f,.60f,1.25f,cream);
    DrawCube({0,1.34f,1.84f},1.33f,.32f,.055f,glass);
    for (float side : {-1.f,1.f}) {
        DrawCube({side*.834f,.88f,0},.055f,.18f,3.89f,brick);
        DrawCube({side*.848f,1.44f,-.40f},.055f,.48f,.15f,brick);
        DrawCube({side*.848f,1.44f,-.40f},.055f,.15f,.48f,brick);
        DrawCube({side*.76f,1.38f,1.28f},.05f,.27f,.55f,glass);
        for (float end : {-1.f,1.f})
            tube({side*.71f,.25f,end*1.25f},{side*.85f,.25f,end*1.25f},.26f,dark);
    }
    const bool blink = std::fmod(elapsed*5.f,2.f) < 1.f;
    DrawCube({-.30f,1.98f,.67f},.45f,.18f,.24f,blink ? SKYBLUE : glass);
    DrawCube({.30f,1.98f,.67f},.45f,.18f,.24f,blink ? brick : RED);
    rlPopMatrix();
}

void crashScene(const Simulation& simulation, float time) {
    const Rider& player = simulation.player;
    const float elapsed = simulation.rescueTime();
    const float tumble = ease(elapsed/.63f);
    const float direction = simulation.impact().direction;
    const float fallenX = std::clamp(player.x+direction*.62f,-2.8f,2.8f);
    const RescuePosition ambulance = simulation.rescuePosition();
    const float ambulanceX = ambulance.x;
    const float ambulanceZ = ambulance.z - player.z;
    const float load = ease((elapsed-2.72f)/.91f);
    const float patientX = fallenX + (ambulanceX - fallenX)*load;
    const float patientZ = .30f + (ambulanceZ-.30f)*load;

    rlPushMatrix();
    rlTranslatef(player.x-direction*.23f,.13f,-.27f);
    rlRotatef(direction*73.f*tumble,0,0,1);
    commuter(player.wheel,violet,false);
    rlPopMatrix();

    if (elapsed >= .55f) drawAmbulance(ambulanceX,ambulanceZ,elapsed);
    if (elapsed >= 2.08f && elapsed < 3.64f) {
        const float reach = ease((elapsed-2.08f)/.61f);
        const float stretcherX = ambulanceX + (fallenX-ambulanceX)*reach*(1-load);
        const float stretcherZ = ambulanceZ + (.30f-ambulanceZ)*reach*(1-load);
        DrawCube({stretcherX,.19f+load*.44f,stretcherZ},.60f,.11f,1.22f,cream);
        for (float edge : {-1.f,1.f}) {
            Rider medic{stretcherX+edge*.52f,simulation.player.z+stretcherZ};
            medic.personality = Personality::WalkGroup;
            medic.wheel = time*14.f;
            medic.junctionMotion = JunctionMotion::Turning;
            medic.heading = -edge*90.f;
            actor(medic,simulation.player.z,time,false);
        }
    }
    if (load < 1.f) {
        const float slidingX = player.x + (patientX-player.x)*tumble;
        rlPushMatrix();
        rlTranslatef(slidingX,.074f+.28f*std::sin(tumble*tau/2)+load*.52f,patientZ*tumble);
        rlRotatef(direction*115.f*tumble,0,0,1);
        mochiPebble(player,true,tumble*.65f);
        rlPopMatrix();
    }
}

template <typename Box>
void rearCampusBuilding(float side,float z,int variant,bool halls,Box box) {
    const float x=side*(halls ? 19.8f : 20.5f);
    const float buildingLength=variant%2==0 ? 15.2f : 16.8f;
    const float height=halls ? 4.6f+variant%3*.65f : 6.6f+variant%3*.50f;
    const Color wall=halls ? tint(cream,-.06f) : tint(brick,.22f+.05f*(variant%3));
    const float face=x-side*2.1f;
    box({x,.022f,z},8.5f,.05f,buildingLength+3.1f,paving);
    box({x,height/2,z},4.2f,height,buildingLength,wall);
    box({x,height,z},4.56f,.21f,buildingLength+.4f,tint(wall,.16f));
    box({face-side*.032f,1.30f,z},.08f,1.92f,2.3f,glass);
    for (int floor=1;floor<=4;++floor) {
        const float y=height*floor/5;
        box({face,y,z},.105f,.47f,buildingLength*.83f,tint(glass,-.10f));
        for (int bay=-3;bay<=3;++bay)
            box({face-side*.045f,y,z+bay*2.03f},.13f,.55f,.13f,wall);
        box({x,y,z-buildingLength*.5f-.012f},2.47f,.47f,.035f,tint(glass,.16f));
        box({x,y,z-buildingLength*.5f-.040f},.14f,.55f,.035f,wall);
    }
}

void rearCampusBlock(float side,float z,int variant,bool halls) {
    const Model& model=rearCampusModels[side>0 ? 1 : 0][halls ? 1 : 0][variant%6];
    DrawModel(model,{0,0,z},1,WHITE);
    const float buildingX=side*(halls ? 19.8f : 20.5f);
    // The paving under this building sits at 0.047 m.
    contactShadow(buildingX+1.25f,z+1.48f,3.15f,8.3f,.047f,72);
}

void canteenResidentialFrontage(float side,float z) {
    const float x=side*12.1f;
    DrawCube({x,.034f,z-1.7f},5.8f,.063f,8.6f,tint(paving,.15f));
    DrawCube({side*14.5f,.039f,z-8.0f},3.4f,.067f,7.2f,paving);
    DrawCube({side*15.7f,1.32f,z-1.35f},3.2f,2.64f,5.2f,cream);
    DrawCube({side*15.7f,2.66f,z-1.35f},3.45f,.18f,5.55f,tint(jade,.10f));
    DrawCube({side*14.06f,1.28f,z-1.35f},.07f,1.30f,3.3f,glass);
    for (int i=0;i<3;++i) {
        const float bay=z-3.8f+i*.84f;
        rlPushMatrix();
        rlTranslatef(x,.069f,bay);
        rlRotatef(side*78.f,0,1,0);
        commuter(0,i%2 ? violet : jade,false);
        rlPopMatrix();
    }
    DrawCube({side*11.0f,.68f,z-.32f},.07f,1.22f,.74f,jade);
    const float signX=side*10.956f, signZ=z-.32f;
    DrawLine3D({signX,.51f,signZ-.10f},{signX,.96f,signZ-.10f},cream);
    DrawLine3D({signX,.96f,signZ-.10f},{signX,.96f,signZ+.13f},cream);
    DrawLine3D({signX,.96f,signZ+.13f},{signX,.76f,signZ+.13f},cream);
    DrawLine3D({signX,.76f,signZ+.13f},{signX,.76f,signZ-.10f},cream);
    for (int i=0;i<2;++i) {
        DrawCube({side*10.7f,.14f,z-6.1f+i*2.4f},.83f,.25f,1.96f,tint(paving,-.12f));
        softShape({side*10.7f,.35f,z-6.1f+i*2.4f},{.40f,.25f,.94f},tint(jade,.24f),true,true);
    }
    rearCampusBlock(side,z+2.8f,2,false);
    plantedTree(side*17.4f,z-5.5f,53+int(side),0,true,1.12f);
}

void canteenDistrict(float z,float time,const ScreenProjection* projection=nullptr) {
    if (!projection || projection->seesBox({-13.51f,0,z-4.36f},{13.51f,9.66f,z+15.f}))
        lunchCanteen(z,false,worldPreview.rounderCanteen.value_or(true));
    for (float side : {-1.f,1.f}) {
        DrawCube({side*12.7f,.031f,z+.6f},9.5f,.056f,15.2f,paving);
        DrawCube({side*10.8f,.038f,z-7.0f},5.6f,.064f,14.4f,paving);
        DrawCube({side*12.15f,.12f,z+3.0f},1.1f,.23f,5.3f,tint(grass,-.13f));
        const float inner=side>0 ? 7.5f : -28.f, outer=side>0 ? 28.f : -7.5f;
        if (!worldPreview.baselineScenery && (!projection ||
            projection->seesBox({inner,-.1f,z-16.f},{outer,9.f,z+31.f}))) {
            canteenResidentialFrontage(side,z);
            rearCampusBlock(side,z+19.3f,side<0 ? 3 : 4,false);
            DrawCube({side*12.6f,.039f,z+14.5f},3.2f,.06f,15.2f,paving);
            DrawCube({side*7.8f,.037f,z+20.5f},8.8f,.059f,2.1f,paving);
            plantedTree(side*8.6f,z+17.1f,75+int(side),0,true,1.13f);
        }
        const auto dormVisible = [&](float x,float along) {
            const float left=side>0 ? x+4.7f : x-15.f;
            const float right=side>0 ? x+15.f : x-4.7f;
            return !projection || projection->seesBox({left,-.1f,along-12.f},{right,11.f,along+12.f});
        };
        if (dormVisible(side*6.3f,z+4.f))
            DrawModel(dormModels[side>0 ? 1 : 0][3],{side*6.3f,0,z+4.f},1,WHITE);
        if (dormVisible(side*12.3f,z-9.f))
            DrawModel(dormModels[side>0 ? 1 : 0][7],{side*12.3f,0,z-9.f},1,WHITE);
        for (int i = 0; i < 2; ++i) {
            plantedTree(side*(12.25f+i*1.8f),z+1.1f-i*5.35f,31+i*24+int(side),1);
        }
        Rider diner{side * (3.6f + .5f * std::sin(time * .6f)), z + 1.2f};
        diner.personality = Personality::Pedestrian;
        diner.direction = side > 0 ? -1 : 1;
        diner.wheel = time * 3.f;
        actor(diner,0,time,false,0,1,false,.05f);
    }
}

void sidewalkStrip(float side, float start, float length) {
    if (length <= 0) return;
    DrawCube({side*4.25f,.001f,start+length/2},1.9f,.09f,length,paving);
}

// The curb stops at doors and road arms. Draw the paving with the same gap as the asphalt.
void roadFrontage(float side,float z,float roadLength,bool teaching,const Junction* junction,int singleArm) {
    float openingStart = roadLength;
    float openingEnd = roadLength;
    if (junction && hasJunctionArm(*junction,side,singleArm)) {
        const float armCentre = junction->centre + junctionArmOffset(*junction,side);
        const float halfWidth = junctionArmWidth(*junction,singleArm)/2;
        openingStart = armCentre - halfWidth;
        openingEnd = armCentre + halfWidth;
    }
    sidewalkStrip(side,z,openingStart);
    sidewalkStrip(side,z+openingEnd,roadLength-openingEnd);
    if (roadLength < campusBlockMetres) return;
    if (teaching && side==teachingSide) {
        openingStart=teachingEntranceOffset-1.7f;
        openingEnd=teachingEntranceOffset+1.7f;
    }
    if (openingStart > 0)
        DrawCube({side*3.36f,.048f,z+openingStart/2},.13f,.10f,openingStart,tint(cream,-.16f));
    if (openingEnd < roadLength)
        DrawCube({side*3.36f,.048f,z+(roadLength+openingEnd)/2},.13f,.10f,roadLength-openingEnd,tint(cream,-.16f));
    for (int square = 0; square < 12; ++square) {
        const float along=1+2*square;
        if (junction && along>=openingStart && along<=openingEnd) continue;
        DrawCube({side*4.31f,.049f,z+along},1.71f,.011f,.025f,tint(paving,-.12f));
    }
}

void roadSection(float z,int block,Zone zone,float time,bool algebra=false,bool lunch=false,
                 const ScreenProjection* projection=nullptr,const Junction* junction=nullptr,int singleArm=0) {
    const bool teaching = landmarkAt(LandmarkId::TeachingSix, block);
    const bool courts = landmarkAt(LandmarkId::Sports, block);
    const bool field = landmarkAt(LandmarkId::EastSportsField, block);
    const float roadLength = lunch && block == 14 ? 7.2f : float(campusBlockMetres);
    DrawCube({0,-.10f,z+roadLength/2},2*campusRoadHalfWidth,.20f,roadLength,road);
    for (float side : {-1.0f, 1.0f}) {
        roadFrontage(side,z,roadLength,teaching,junction,singleArm);
        if (lunch && block == 14) continue;
        const float buildingZ = z + (side < 0 ? 9 : 11);
        if (!worldPreview.baselineScenery && (algebra || lunch) && !teaching &&
            !(lunch && (block==1 || (block==6 && side==lunchFirstArm) ||
                        (block==2 && side==lunchSecondArm))) &&
            (zone==Zone::Residence || zone==Zone::Teaching || (zone==Zone::Avenue && block%2==0)))
            rearCampusBlock(side,buildingZ+2.4f,block+(side>0 ? 2 : 0),zone==Zone::Teaching);
        if ((side == (lunch ? -1 : 1) && courts) || (field && (lunch || side < 0)) || (lunch && (block == 14 || block == 1 || (block == 6 && side == lunchFirstArm) ||
            (block == 2 && side == lunchSecondArm) || (courts && side > 0))) ||
            (side == teachingSide && teaching)) continue;
        if (algebra && zone == Zone::Residence && ((block == 1 && side < 0) || (block == 2 && side > 0))) {
            DrawCube({side * 7.85f, 0.025f, buildingZ}, 5.0f, 0.050f, 12.0f, paving);
            DrawCube({side * 9.3f, 1.0f, buildingZ + 2.4f}, 3.8f, 2.0f, 5.2f, cream);
            DrawCube({side * 9.3f, 2.05f, buildingZ + 2.4f}, 4.13f, 0.18f, 5.5f, jade);
            for (int i = 0; i < 3; ++i) {
                plantedTree(side * (6.9f + i * 1.09f), buildingZ - 4 + i * 0.40f, 43 + 15*i, i % 2);
                DrawCube({side * (6.9f + i * 1.09f), 0.20f, buildingZ - 4 + i * 0.40f},
                         0.95f, 0.4f, 1.3f, brick);
            }
        } else if (zone == Zone::Residence) {
            const int variant = (block + (side > 0 ? 1 : 0) + 12) % 12;
            if (dormsPrepared) DrawModel(dormModels[side > 0 ? 1 : 0][variant], {0, 0, buildingZ}, 1, WHITE);
            else dorm(side, buildingZ, variant, DrawCube);
        }
        else if (zone == Zone::Teaching) {
            const bool studio = (block + (side > 0 ? 1 : 0)) % 2 == 0;
            academicWing(side * (studio ? 9.2f : 10.1f), buildingZ, studio ? 5.1f : 6.8f,
                         studio ? 12.8f : 10.8f, studio ? 4.15f : 6.15f, studio ? cream : tint(brick,.24f),side);
            DrawCube({side*5.95f,.033f,buildingZ},2.15f,.06f,2.6f,paving);
        } else if (side < 0 && (landmarkAt(LandmarkId::QingfenCanteen,block) ||
                                landmarkAt(LandmarkId::ZijingCanteen,block))) {
            campusBuilding(zone, side, buildingZ);
            if (side < 0) {
                for (int i = 0; i < 3; ++i) {
                    Rider student{side * (5.62f + i * 0.24f), buildingZ + 0.62f * i};
                    student.personality = Personality::WalkGroup;
                    student.variant = i;
                    actor(student, 0, time, false);
                }
            }
        }
        if (zone == Zone::Residence || zone == Zone::Avenue) {
            if (lunch) {
                for (int tree = 0; tree < 4; ++tree) {
                    const float along = z+2.2f+tree*6.1f;
                    avenueTree(side,along,block*31+tree*27+int(side));
                    softShape({side*5.65f,.23f,along},{.36f,.28f,2.35f},tint(jade,.17f),true,true);
                }
            } else plantedFrontage(side,z,block,zone == Zone::Residence);
        }
        if (algebra && zone == Zone::Sports && (side >= 0) == (block % 2 == 0)) {
            DrawCube({side * 6.6f, 0.017f, z + 9.4f}, 2.40f, 0.028f, 12.1f, paving);
            for (int i = 0; i < 3; ++i) {
                const float dz = 4.4f + i * 4.2f;
                plantedTree(side * (6.0f + (i % 2) * 1.4f), z + dz, block * 13 + i, (block + i) % 4);
                if (i == 1) DrawCube({side * 7.04f, 0.46f, z + dz + 1.0f}, 0.53f, 0.12f, 1.42f, brick);
            }
        } else if (zone == Zone::Residence || zone == Zone::Teaching || zone == Zone::Qingfen || zone == Zone::Zijing) {
            streetFurniture(side, buildingZ, block + (side > 0 ? 1 : 0));
            if (zone == Zone::Residence && side > 0) {
                DrawCube({5.15f, 0.93f, z + 15}, 0.11f, 1.02f, 1.28f, jade);
                DrawCube({5.06f, 1.03f, z + 15}, 0.08f, 0.40f, 0.82f, cream);
            }
        } else if (zone != Zone::Intersection && zone != Zone::Avenue) {
            for (int tree = 0; tree < 2; ++tree) {
                const int seed = block * 31 + tree * 71 + (side > 0 ? 15 : 2);
                plantedTree(side * (5.45f + (seed % 5) * 0.31f),
                            z + 3 + tree * 8 + (seed % 7) * 0.39f, seed, seed % 4);
            }
            DrawCube({side * 5.5f, 0.31f, z + 20}, 0.42f, 0.63f, 0.46f, jade);
        }
    }
    if (landmarkAt(LandmarkId::MainLibrary,block)) {
        mainLibrary(z, time);
        // The opposite side is a low academic service pavilion and forecourt.
        DrawCube({-8.6f, 1.33f, z + 11}, 4.4f, 2.66f, 8.12f, cream);
        DrawCube({-8.4f, 2.75f, z + 11}, 4.8f, 0.2f, 8.58f, roof);
        DrawCube({-6.33f, 1.23f, z + 11}, 0.14f, 1.72f, 5.2f, glass);
        DrawCube({-5.9f, 0.024f, z + 11}, 1.68f, 0.04f, 6.18f, paving);
    }
    if (landmarkAt(LandmarkId::AcademicPlaza,block)) {
        DrawCube({7.79f, 0.02f, z + 11.8f}, 5.35f, 0.055f, 12.6f, paving);
        DrawCube({8.65f, 0.22f, z + 11.8f}, 1.65f, 0.42f, 6.6f, cream);
        plantedTree(8.70f, z + 10, 57, 0);
        plantedTree(8.68f, z + 13.2f, 21, 1);
    }
    if (courts) {
        rlPushMatrix();
        if (lunch) {
            rlTranslatef(0,0,2*(z+12));
            rlRotatef(180,0,1,0);
        }
        basketballComplex(z+12,time);
        rlPopMatrix();
    }
    if (field) {
        eastSportsField(z+11,time);
        if (lunch) studentCenter(z+7);
    }
    if (lunch && block == 1) {
        for (float side : {-1.f,1.f}) {
            DrawModel(dormModels[side > 0 ? 1 : 0][3],{0,0,z+.8f},1,WHITE);
            DrawCube({side*6.2f,.028f,z+3},3.f,.055f,8.f,paving);
            plantedTree(side*5.9f,z+5.25f,41+int(side),1);
        }
    }
    if (lunch && block == 14) {
        DrawCube({0,.024f,z+10.4f},10.5f,.052f,7.0f,paving);
        for (float side : {-1.f,1.f})
            DrawCube({side*5.06f,.023f,z+3.5f},3.50f,.05f,7.0f,paving);
        for (int stripe = 0; stripe < 8; ++stripe)
            DrawCube({-2.75f+stripe*.78f,.009f,z+6.2f},.38f,.01f,1.45f,cream);
        canteenDistrict(z+12,time,projection);
    }
    if (teaching) teachingSix(z+teachingEntranceOffset,time);
    if (landmarkAt(LandmarkId::Auditorium,block)) auditorium(z+12);
    if (landmarkAt(LandmarkId::SecondGate,block)) secondGate(z+14);
    if (zone != Zone::Intersection && !(lunch && block == 14)) {
        for (int dash = 0; dash < 8; ++dash) {
            const float along = 1.5f + dash * 3.0f;
            if (junction && std::abs(std::abs(along-junction->centre)-4.25f)<1.65f) continue;
            DrawCube({0,.004f,z+along},.12f,.009f,1.35f,cream);
        }
    }
    const bool markedLunchBlock = lunch && (block == 1 || block == 2 || block == 6 || block == 14);
    for (int stripe = -4; stripe <= 4 && zone != Zone::Intersection && !markedLunchBlock; ++stripe) {
        DrawCube({stripe * 0.68f, 0.006f, z + 18}, 0.33f, 0.013f, 1.63f, cream);
    }
}

Camera3D streetCamera(float cameraX, float strength, float viewElevation = 65.0f) {
    constexpr float radians = 0.01745329252f;
    constexpr float preferredFov = 29.2f;
    // Preserve the subject's target-plane size when comparing lens strengths.
    const float fov = 12.0f + (55.0f - 12.0f) * strength;
    const float distance = 32.0f * std::tan(preferredFov * radians / 2) /
                           std::tan(fov * radians / 2);
    const Vector3 target{cameraX * 0.67f, 0, 3.9f};
    constexpr float elevation = 75.0f * radians;
    constexpr float azimuth = 9.0f * radians;
    const float horizontal = distance * std::cos(elevation);
    Camera3D camera{{target.x + horizontal * std::sin(azimuth), distance * std::sin(elevation),
                     target.z - horizontal * std::cos(azimuth)},
                    target, {0, 1, 0}, fov, CAMERA_PERSPECTIVE};
    // Orbit around rider height to keep its screen scale stable.
    const float angle = (viewElevation - 75.0f) * radians;
    const auto orbit = [angle](Vector3 point) {
        const float height = point.y - 1.04f;
        return Vector3{point.x, 1.04f + height * std::cos(angle) - point.z * std::sin(angle),
                       height * std::sin(angle) + point.z * std::cos(angle)};
    };
    camera.position = orbit(camera.position);
    camera.target = orbit(camera.target);
    return camera;
}
}

namespace {

bool visibleWithCamera(const Simulation& s,const Rider& rider,const ScreenProjection& projection) {
    if (!rider.active) return false;
    const float gap = rider.z - s.player.z;
    if (gap < -28 || gap > 36) return false;
    if (rider.vehicle != Vehicle::None) {
        const float heading = rider.heading * tau / 360;
        const float sine=std::sin(heading), cosine=std::cos(heading);
        const float halfLength = vehicleLength(rider.vehicle) / 2;
        const float halfWidth = vehicleWidth / 2;
        float left = float(arcadeWidth), right = 0;
        float top = float(arcadeHeight), bottom = 0;
        for (float along : {-halfLength,halfLength})
            for (float across : {-halfWidth,halfWidth})
                for (float height : {0.f,1.9f}) {
                    const Vector2 p = projection.project({rider.x+along*sine+across*cosine,height,
                                                          gap+along*cosine-across*sine});
                    left = std::min(left,p.x); right = std::max(right,p.x);
                    top = std::min(top,p.y); bottom = std::max(bottom,p.y);
                }
        return left < arcadeWidth && right > 0 && top < arcadeHeight && bottom > 0;
    }
    const Vector2 screen=projection.project({rider.x,.85f,gap});
    const Vector2 edge=projection.project({rider.x,.85f,gap+1.05f});
    const float margin = std::max(32.0f, std::hypot(screen.x - edge.x, screen.y - edge.y) * 1.65f);
    return screen.x >= -margin && screen.x <= arcadeWidth + margin &&
           screen.y >= -margin && screen.y <= arcadeHeight + margin;
}
}

namespace {
Camera3D trackRide(const Simulation& s,float cameraX,float perspective,float elevation,JunctionZoom zoom,
                   bool rushZoom,float* heightChange=nullptr) {
    Camera3D camera=streetCamera(cameraX,perspective,elevation);
    float proximity=0;
    if (zoom!=JunctionZoom::None) {
        const auto approach=[&](float z) {
            const float ahead=z-s.player.z;
            const float ramp=ahead>=0 ? (25.f-ahead)/10.f : (ahead+10.f)/8.f;
            proximity=std::max(proximity,ease(ramp));
        };
        if (s.mode()==RideMode::Lunch)
            for (float junction : {lunchEarlyCrossing,lunchSecondCrossing,lunchJunction}) approach(junction);
        else
            for (const Junction& junction : campusJunctions) approach(firstJunctionPosition(s.mode(),junction));
    }
    const float lift=2*proximity;
    if (heightChange) *heightChange=lift;
    const float pullback=lift/(camera.position.y-camera.target.y);
    camera.position.x+=(camera.position.x-camera.target.x)*pullback;
    camera.position.y+=lift;
    camera.position.z+=(camera.position.z-camera.target.z)*pullback;
    const float charge=rushZoom ? s.chargeIntensity() : 0.f;
    const float share=zoom==JunctionZoom::PullbackPriority ? 1-proximity : 1.f;
    camera.fovy*=1-.065f*charge*share;
    return camera;
}

Camera3D activeRideCamera(const Simulation& s,float cameraX,float perspective) {
    if (s.mode()!=RideMode::Class && s.mode()!=RideMode::Lunch) return streetCamera(cameraX,perspective);
    Camera3D camera=trackRide(s,cameraX,perspective,rideElevation,JunctionZoom::Combine,true);
    if (s.mode()==RideMode::Class) {
        const float approach=ease((s.player.z-s.definition().metres+24.f)/22.f);
        camera.target.x-=1.26f*approach;
        camera.position.x-=.68f*approach;
    }
    return camera;
}
}

bool Renderer::trafficVisible(const Simulation& s,const Rider& rider,float perspective) const {
    return visibleWithCamera(s,rider,ScreenProjection(activeRideCamera(s,s.cameraX(),perspective)));
}

Camera3D Renderer::comparisonCamera(float cameraX,float elevation,float perspective) const {
    return streetCamera(cameraX,perspective,elevation);
}

Camera3D Renderer::reviewRideCamera(const Simulation& s,float elevation,JunctionZoom zoom,
                                    bool rushZoom,float* heightChange) const {
    return trackRide(s,s.cameraX(),.4f,elevation,zoom,rushZoom,heightChange);
}

void Renderer::drawMenuCampus(const Simulation& background, float time, bool title) const {
    ClearBackground({183,220,231,255});
    const float drift = .62f*std::sin(time*.45f);
    const Camera3D camera{{1.1f+drift,5.7f,-11.2f},{-.8f,1.2f,13.f},{0,1,0},45,CAMERA_PERSPECTIVE};
    BeginMode3D(camera);
    DrawPlane({0,-.018f,22},{110,110},grass);
    roadSection(-18,15,Zone::Intersection,time);
    roadSection(6,17,Zone::Avenue,time);
    roadSection(30,17,Zone::Avenue,time);
    for (float side : {-1.f,1.f}) {
        DrawModel(dormModels[side>0 ? 1 : 0][7],{side*7.3f,0,36.f},1,WHITE);
        DrawModel(dormModels[side>0 ? 1 : 0][4],{side*13.4f,0,24.f},1,WHITE);
        for(int i=0;i<3;++i)
            plantedTree(side*(11.2f+i*4.7f),17.2f+i*5.4f,29+i*13,0,false,1.60f,1.8f);
    }
    for (float side : {-1.f,1.f}) {
        DrawCube({side*6.4f,.023f,2.f},4.7f,.046f,11.f,paving);
        for (int tile=0;tile<9;++tile)
            DrawCube({side*6.4f,.048f,-3.1f+tile*1.15f},4.58f,.006f,.027f,tint(paving,-.16f));
        plantedTree(side*8.3f,4.f,int(side)+47,0,false,1.55f,1.1f);
        plantedTree(side*7.6f,13.f,int(side)+23,0,false,1.55f,1.25f);
        plantedTree(side*9.5f,19.f,int(side)+64,0,false,1.65f,1.4f);
        for (float offset : {-1.f,0.f,1.f})
            softShape({side*(7.35f+offset*.8f),.30f,3.35f},{.58f,.42f,.77f},
                      ColorLerp(jade,lime,.53f+.12f*offset),true);
    }
    for(int stripe=-4;stripe<=4;++stripe)
        DrawCube({stripe*.68f,.008f,-1.7f},.36f,.014f,1.70f,cream);
    for(int dash=0;dash<5;++dash)
        DrawCube({0,.008f,-9.f+3.f*dash},.12f,.014f,1.35f,cream);
    // The title looks onto a quiet campus. No foreground or wrapping actors.
    EndMode3D();
    if (!title) DrawRectangle(0,0,arcadeWidth,arcadeHeight,Fade(arcadeInk,.12f));
}

void Renderer::drawTitleLandmark(TitleLandmark landmark) const {
    ClearBackground({185,221,229,255});
    const bool gate = landmark==TitleLandmark::SecondGate;
    const Camera3D camera = gate ? Camera3D{{-.5f,7.5f,-16.5f},{0,2.15f,1.5f},{0,1,0},42,CAMERA_PERSPECTIVE}
                                 : Camera3D{{-8.3f,3.60f,-19.f},{-2.2f,2.24f,2.1f},{0,1,0},36,CAMERA_PERSPECTIVE};
    BeginMode3D(camera);
    DrawPlane({0,-.018f,12},{106,98},tint(grass,.07f));
    if (gate) {
        DrawCube({0,-.004f,-6},31,.024f,3.3f,tint(paving,.16f));
        DrawCube({-6.7f,-.005f,4},7.0f,.025f,27.f,tint(paving,.16f));
        contactShadow(-5.6f,2.6f,5.1f,2.35f,.005f);
        rlPushMatrix();
        rlTranslatef(-6.7f,0,1.8f);
        secondGate(0);
        rlPopMatrix();
    } else {
        constexpr float axis = -8.3f;
        DrawCube({axis,-.006f,1.70f},12.6f,.022f,23.6f,tint(grass,.14f));
        for (float side : {-1.f,1.f})
            DrawCube({axis+side*6.4f,-.003f,3.1f},.51f,.022f,16.5f,paving);
        contactShadow(axis+1.f,7.4f,5.6f,5.4f);
        rlPushMatrix();
        rlTranslatef(axis,0,-4.5f);
        rlRotatef(-90,0,1,0);
        auditorium(0,true);
        rlPopMatrix();
        const float x=axis,z=-8.1f;
        const Color stone=tint(cream,-.10f);
        contactShadow(x+.34f,z+.30f,1.28f,1.05f);
        DrawCube({x,.095f,z},1.29f,.19f,.99f,tint(stone,-.16f));
        DrawCube({x,.241f,z},1.15f,.12f,.88f,stone);
        DrawCylinder({x,.29f,z},.32f,.55f,.87f,14,stone);
        DrawCube({x,1.16f,z},.79f,.14f,.63f,tint(cream,.26f));
        softShape({x,.68f,z-.39f},{.24f,.28f,.055f},tint(stone,.24f));
        for (float side : {-1.f,1.f}) {
            tube({x+side*.46f,.36f,z-.29f},{x+side*.25f,1.10f,z-.27f},.061f,paving);
            softShape({x+side*.38f,.41f,z-.36f},{.117f,.10f,.064f},tint(cream,.24f));
            softShape({x+side*.25f,1.055f,z-.32f},{.113f,.092f,.078f},tint(cream,.19f));
        }
        const Vector3 dial{x,1.52f,z-.093f};
        DrawCylinderEx({x,1.52f,z+.045f},dial,.335f,.335f,32,stone);
        DrawCylinderEx(dial,{x,1.52f,z-.112f},.319f,.318f,32,tint(cream,.46f));
        const Vector3 gnomon{x,1.50f,z-.32f};
        DrawTriangle3D({x,1.57f,z-.113f},{x,1.35f,z-.113f},gnomon,dark);
        DrawTriangle3D({x,1.35f,z-.113f},{x,1.57f,z-.113f},gnomon,dark);
        tube({x,1.57f,z-.112f},gnomon,.022f,tint(stone,-.68f));
        for (int mark=0;mark<12;++mark) {
            const float angle=tau*mark/12;
            DrawLine3D({x+.243f*std::cos(angle),1.52f+.243f*std::sin(angle),z-.115f},
                       {x+.284f*std::cos(angle),1.52f+.284f*std::sin(angle),z-.115f},tint(stone,-.66f));
        }
        for (float side : {-1.f,1.f})
            plantedTree(axis+side*4.8f,.25f,side>0 ? 32 : 53,2,true,1,1.39f);
        for (int cloud=0;cloud<4;++cloud) {
            const float cloudX=-20+cloud*13.f, skyZ=36.f+cloud%2*7.f;
            const float y=10.3f+cloud%3*1.05f;
            for (int lobe=0;lobe<3;++lobe)
                softShape({cloudX+lobe*1.22f,y+(.48f*(lobe==1)),skyZ},
                          {1.8f,.58f+.22f*(lobe==1),.83f},Color{223,232,239,255},false,true);
        }
    }
    for (int i=0;i<7;++i) {
        const float z=8.f+i*3.1f;
        plantedTree(3.0f+i*1.87f,z,33+i*11,0,false,1.43f,1.08f);
        plantedTree(-15.5f-i*.68f,z-6.3f,45+i*13,i%3==0 ? 2 : 0,false,1.28f,.72f);
    }
    for (float side : {-1.f,1.f}) {
        for (int i=0;i<5;++i) {
            const float x=side*(4.9f+i*1.35f)+(side<0 ? -7.9f : 0);
            const float z=-4.1f+i%2*.72f;
            softShape({x,.34f,z},{.82f,.42f,.62f},tint(jade,.21f+i*.04f),true,true);
        }
    }
    DrawCube({8.9f,-.004f,1.5f},1.55f,.018f,13.5f,tint(paving,.11f));
    for (int i=0;i<5;++i) {
        plantedTree(8.3f+i*1.64f,6.8f+i*2.24f,71+i*17,0,false,1.32f,1.18f);
        softShape({6.3f+i*1.78f,.31f,1.8f+i%2*1.25f},{.76f,.40f,.64f},
                  tint(jade,.17f+.06f*(i%3)),true,true);
    }
    plantedTree(10.4f,-3.6f,63,0,false,1.43f,.91f);
    EndMode3D();
}

void Renderer::drawTeachingReview(Camera3D camera,bool courtyard) const {
    ClearBackground({183,220,231,255});
    BeginMode3D(camera);
    DrawPlane({-10,-.016f,0},{74,65},grass);
    worldPreview.teachingCourtyard=courtyard;
    teachingSix(0,0);
    worldPreview={};
    EndMode3D();
}

void Renderer::drawCyclistReview(Camera3D camera,const Rider& rider,bool player,WorldPreview preview) const {
    ClearBackground(bookBlue);
    BeginMode3D(camera);
    DrawPlane({0,-.02f,0},{34,34},bookBlue);
    worldPreview=preview;
    actor(rider,0,0,player);
    worldPreview={};
    EndMode3D();
}

void Renderer::drawMochi(Rectangle box,MochiPose pose,float time,WorldPreview preview) const {
    if (!mochiTarget.id) return;
    beginArcadePreview(mochiTarget);
    worldPreview=preview;
    ClearBackground({0,0,0,0});
    const bool cycling = pose==MochiPose::Cycling;
    const bool fallen = pose==MochiPose::Fallen;
    const float jump = pose==MochiPose::Celebrating ? .23f+.16f*std::sin(time*7.f) : 0;
    BeginMode3D({{-2.5f,2.25f,4.3f},{0,cycling ? .78f : .62f,0},{0,1,0},
                 cycling ? 2.25f : fallen ? 2.46f : 1.88f,CAMERA_ORTHOGRAPHIC});
    Rider mochi{};
    mochi.junctionMotion = JunctionMotion::Turning;
    mochi.heading = -76;
    mochi.setTravel(time*6*wheelRadius);
    if (cycling) actor(mochi,0,time,true);
    else {
        const bool exhausted = pose==MochiPose::Exhausted;
        contactShadow(0,0, fallen ? 1.5f : 1.f,.79f);
        if (fallen) {
            rlPushMatrix();
            rlTranslatef(-.54f,.22f,-.12f);
            rlRotatef(-58,0,1,0);
            rlRotatef(69,0,0,1);
            commuter(mochi.wheel,violet,false,Personality::Leisure,true,mochi.crank);
            rlPopMatrix();
        }
        rlPushMatrix();
        rlTranslatef(fallen ? .40f : 0,jump,fallen ? .22f : 0);
        rlRotatef(-19,0,1,0);
        rlRotatef(fallen ? 31.f : exhausted ? -13.f : -8.f,0,0,1);
        rlScalef(1,fallen ? .73f : exhausted ? .81f : 1.f,1);
        mochiPebble(mochi,true,fallen ? .73f : exhausted ? .34f : 0.f,jump>0 ? 1.f : 0.f);
        rlPopMatrix();
        if (exhausted) {
            softShape({-.40f,.79f,.28f},{.07f,.16f,.061f},Color{183,220,231,255},true);
            softShape({-.55f,.66f,.31f},{.05f,.076f,.05f},Color{183,220,231,255},true);
        }
        if (fallen) impactStars({.35f,.87f,.19f},time,.95f);
    }
    EndMode3D();
    worldPreview={};
    endArcadePreview();
    DrawTexturePro(mochiTarget.texture,{0,0,float(mochiTarget.texture.width),-float(mochiTarget.texture.height)},
                   box,{},0,WHITE);
}

void Renderer::drawDestination(RideMode mode, Rectangle box, bool locked) const {
    const auto& target = destinations[mode == RideMode::Lunch ? 1 : 0];
    if (target.id) DrawTexturePro(target.texture,{0,0,768,-480},box,{0,0},0,
                                  locked ? Color{208,203,223,255} : WHITE);
}

namespace {
void drawPreviewTexture(RenderTexture2D target,Rectangle box) {
    DrawTexturePro(target.texture,{0,0,float(target.texture.width),-float(target.texture.height)},
                   box,{},0,WHITE);
}

void bellRings(Vector2 at,float age,float scale=1.f) {
    if (age<0 || age>.46f) return;
    for (int i=0;i<2;++i) {
        const float t=std::clamp((age-i*.06f)/.40f,0.f,1.f);
        if (t==0 || t==1) continue;
        const float r=scale*(27+47*t+11*i);
        const Color fill=Fade(arcadePaper,1-t);
        DrawRing(at,r,r+3*scale,137,222,20,fill);
        DrawRing(at,r,r+3*scale,318,403,20,fill);
    }
}
}

void Renderer::drawStory(RideMode mode,Rectangle box,float time) const {
    if (!lessonTarget.id) return;
    const bool lunch=mode==RideMode::Lunch;
    beginArcadePreview(lessonTarget);
    ClearBackground(lunch ? Color{215,232,202,255} : Color{222,210,237,255});
    BeginMode3D({{-4.2f,4.6f,6.3f},{0,.58f,0},{0,1,0},3.95f,CAMERA_ORTHOGRAPHIC});
    DrawPlane({0,-.02f,0},{14,13},lunch ? Color{202,220,163,255} : Color{212,190,219,255});
    if (lunch) {
        for (int i=0;i<3;++i) {
            Rider friendRider{float(i-1)*1.12f,.30f+(i%2)*.84f};
            friendRider.personality=i==1 ? Personality::Pedestrian : Personality::WalkGroup;
            friendRider.junctionMotion=JunctionMotion::Turning;
            friendRider.heading=i==0 ? 31.f : -14.f;
            friendRider.variant=i;
            actor(friendRider,0,time,false);
        }
        DrawCube({0,.63f,-.28f},2.83f,.13f,1.35f,Color{201,159,114,255});
        for (float x : {-1.15f,1.15f})
            for (float z : {-.73f,.16f}) DrawCube({x,.30f,z},.16f,.59f,.16f,roof);
        for (int i=0;i<3;++i) {
            const float x=(i-1)*.83f;
            DrawCylinder({x,.76f,-.31f},.27f,.21f,.11f,14,arcadePaper);
            DrawCylinder({x,.831f,-.31f},.20f,.20f,.04f,12,arcadeGold);
            for (int garnish=0;garnish<3;++garnish)
                DrawSphereEx({x+(garnish-1)*.10f,.88f,-.32f},.061f,5,7,garnish%2 ? jade : brick);
        }
        DrawCylinder({-.98f,.82f,.12f},.085f,.074f,.23f,10,violet);
    } else {
        DrawCube({-.52f,.31f,-.42f},2.48f,.59f,1.61f,Color{193,151,124,255});
        DrawCube({-.52f,.64f,-.42f},2.46f,.19f,1.58f,arcadePaper);
        DrawCube({-.95f,.74f,-.42f},1.62f,.19f,1.55f,arcadeMint);
        softShape({.40f,.82f,-.42f},{.41f,.19f,.53f},arcadePaper,true);
        rlPushMatrix();
        rlTranslatef(.23f,.79f,-.40f);
        rlRotatef(91.f,0,0,1);
        mochiPebble(Rider{},true,.19f);
        rlPopMatrix();
        DrawCube({1.30f,.44f,.72f},.79f,.87f,.72f,Color{194,145,123,255});
        DrawCube({1.32f,.91f,.72f},.67f,.07f,.51f,violet);
        DrawCube({1.28f,1.00f,.72f},.59f,.09f,.43f,arcadeGold);
        rlPushMatrix();
        rlTranslatef(1.32f,1.28f,.72f);
        rlRotatef(4.f*std::sin(time*22.f),0,0,1);
        rlRotatef(90,1,0,0);
        DrawCylinder({0,0,0},.24f,.24f,.19f,24,brick);
        DrawCylinder({0,.19f,0},.19f,.19f,.035f,24,arcadePaper);
        DrawLine3D({0,.230f,0},{.10f,.230f,-.07f},arcadeInk);
        DrawLine3D({0,.230f,0},{-.035f,.230f,-.14f},arcadeInk);
        rlPopMatrix();
    }
    EndMode3D();
    endArcadePreview();
    drawPreviewTexture(lessonTarget,box);
}

void Renderer::drawGuideActor(Rectangle box,Personality type,Vehicle vehicle,float time,bool portrait) const {
    if (!lessonTarget.id) return;
    const bool motor=vehicle!=Vehicle::None;
    const float frame=portrait ? 1.31f : vehicle==Vehicle::Shuttle ? 3.36f : motor ? 2.33f : 2.02f;
    beginArcadePreview(lessonTarget);
    ClearBackground(BLANK);
    BeginMode3D({{-3.4f,2.85f,5.6f},{0,portrait ? 1.25f : .77f,0},{0,1,0},frame,CAMERA_ORTHOGRAPHIC});
    const float motion=std::sin(time*2.f);
    Rider rider{portrait ? 0.f : motion*(motor ? .37f : .19f),0,5};
    rider.personality=type;
    rider.junctionMotion=JunctionMotion::Turning;
    rider.heading=motor ? -30 : -47;
    rider.setTravel(time*(type==Personality::Late ? 8.f : 5.5f)*wheelRadius);
    if (motor) {
        rider.vehicle=vehicle;
        crossingVehicle(rider,.47f*motion);
    } else {
        if (type==Personality::Controller) {
            rider.state=std::fmod(time,2.f)<1.25f ? TrafficState::Waiting : TrafficState::Cruise;
            rider.protesting=true;
        }
        if (type==Personality::Distracted) {
            rider.lean=.20f*std::sin(time*4.f);
            rider.state=TrafficState::Drifting;
        }
        if (type==Personality::Racer && motion>.05f) rider.state=TrafficState::Passing;
        if (type==Personality::Late) rider.speed=6.9f;
        if (type==Personality::Delivery && !portrait && motion>.16f) {
            rider.deliveryHeading=rider.heading;
            rider.deliveryBurst=.42f;
            for (int i=0;i<3;++i) rider.dust[i]={rider.x+.48f+i*.21f,-.67f-i*.17f,deliveryDustSeconds*(1-.2f*i)};
            deliveryEffects(rider,0,time);
        }
        actor(rider,0,time,false);
        if (!portrait) personalityMotion(rider,rider.z,time,true);
        if (!portrait && (type==Personality::Social || type==Personality::WalkGroup)) {
            rider.x+=.92f;
            rider.z-=.43f;
            rider.variant=2;
            actor(rider,0,time,false);
        }
    }
    EndMode3D();
    endArcadePreview();
    if (portrait) {
        const float crop=float(lessonTarget.texture.height);
        const float x=(lessonTarget.texture.width-crop)*.5f;
        DrawTexturePro(lessonTarget.texture,{x,0,crop,-crop},box,{},0,WHITE);
    } else drawPreviewTexture(lessonTarget,box);
}

void Renderer::drawPostcardPhoto(RideMode mode,Rectangle box) const {
    const RenderTexture2D photo=postcardPhotos[mode==RideMode::Lunch ? 1 : 0];
    if (photo.id) drawPreviewTexture(photo,box);
}

void Renderer::drawUnlockCrowd(float time) const {
    if (!swarmAtlas.id) return;
    struct Sprite { float x,y,size,rotation; int role,phase; };
    std::array<Sprite,72> visible{};
    auto end=visible.begin();
    const auto sample=[](std::uint32_t rider,std::uint32_t trait) {
        // Each trait gets an independent stable sample, so colors, spacing and
        // entry order stay mixed and can be reproduced without mutable state.
        std::uint32_t seed=(rider+1)*0x9e3779b9u+trait*0x85ebca6bu;
        seed=(seed^(seed>>16))*0x7feb352du;
        seed=(seed^(seed>>15))*0x846ca68bu;
        return ((seed^(seed>>16))&65535u)/65536.f;
    };
    for (int i=0;i<72;++i) {
        const int stream=i%3;
        const int beat=i/3;
        const float start=.087f*beat+.16f*sample(i,1)+stream*.043f;
        const float age=time-start;
        if (age<=0) continue;
        const float speed=.83f+.32f*sample(i,2);
        const float progress=std::min(1.f,age*speed/1.63f);
        const float streamX=arcadeWidth*(.15f+.35f*stream)+(sample(i,3)-.5f)*105.f;
        const float targetX=arcadeWidth*(.07f+.86f*sample(i,4));
        const float merge=progress*progress*(3-2*progress);
        const float drift=std::sin(progress*4.2f+i*.83f)*22;
        const float x=streamX+(targetX-streamX)*merge+drift;
        const float distance=164.f+505.f*sample(i,5);
        const float carry=29.f*(1-std::exp(-std::max(0.f,age-1.63f)));
        const float y=arcadeHeight+70-distance*progress-carry;
        const float size=94+37*std::clamp((y-120)/arcadeHeight,0.f,1.f);
        const int phase=(int(age*16)+i)%swarmPhases;
        *end++={x,y,size,(targetX-streamX)*.048f*(1-progress)+sample(i,6)*16-8,
                int(sample(i,7)*6),phase};
    }
    std::sort(visible.begin(),end,[](const Sprite& a,const Sprite& b) { return a.y<b.y; });
    for (auto it=visible.begin();it!=end;++it) {
        const Sprite& sprite=*it;
        const Rectangle tile{float(sprite.phase*swarmTile),
                             float((5-sprite.role)*swarmTile),float(swarmTile),-float(swarmTile)};
        DrawTexturePro(swarmAtlas.texture,tile,{sprite.x,sprite.y,sprite.size,sprite.size},
                       {sprite.size/2,sprite.size/2},sprite.rotation,WHITE);
    }
}

void Renderer::drawCanteenReview(Camera3D camera,bool rounder,bool baseline) const {
    ClearBackground({183,220,231,255});
    BeginMode3D(camera);
    DrawPlane({0,-.014f,4},{72,60},grass);
    worldPreview.rounderCanteen=rounder;
    worldPreview.baselineScenery=baseline;
    canteenDistrict(0,0);
    worldPreview={};
    EndMode3D();
}

void Renderer::drawPlayerPreview(const Rider& source, bool mounted) const {
    Rider rider = source;
    rider.personality = mounted ? Personality::Leisure : Personality::WalkGroup;
    if (!mounted) {
        contactShadow(rider.x + 0.25f, rider.z + 0.27f, 0.90f, 0.68f);
        rlPushMatrix();
        rlTranslatef(rider.x, 0, rider.z);
        mochiPebble(rider, true);
        rlPopMatrix();
        return;
    }
    actor(rider, 0, 0, true);
}

// Build shared GPU geometry and preview textures once after InitWindow creates a context.
void Renderer::prepareCampus() const {
    if (dormsPrepared) return;
    for (int side = 0; side < 2; ++side) {
        for (int variant = 0; variant < 12; ++variant)
            dormModels[side][variant] = compileDorm(side == 0 ? -1 : 1, variant);
        for (int variant=0;variant<5;++variant)
            canopyModels[side][variant]=compileCanopy(side==0 ? -1.f : 1.f,variant);
        for (int district=0;district<2;++district)
            for (int variant=0;variant<6;++variant)
                rearCampusModels[side][district][variant]=compileCampusBoxes([&](auto box) {
                    rearCampusBuilding(side==0 ? -1.f : 1.f,0,variant,district!=0,box);
                });
    }
    for (int i=0;i<2;++i) canteenShells[i]=compileCanteenShell(i!=0);
    sliceTarget = LoadRenderTexture(1280, 720);
    SetTextureFilter(sliceTarget.texture, TEXTURE_FILTER_BILINEAR);
    mochiTarget = LoadRenderTexture(460,400);
    SetTextureFilter(mochiTarget.texture,TEXTURE_FILTER_BILINEAR);
    lessonTarget = LoadRenderTexture(540,320);
    SetTextureFilter(lessonTarget.texture,TEXTURE_FILTER_BILINEAR);
    // Each tile contains one native rider at one crank phase. Playback can then
    // move and sort individual riders without rendering a second 3D scene.
    swarmAtlas=LoadRenderTexture(swarmTile*swarmPhases,swarmTile*6);
    SetTextureFilter(swarmAtlas.texture,TEXTURE_FILTER_BILINEAR);
    BeginTextureMode(swarmAtlas);
    ClearBackground(BLANK);
    for (int role=0;role<6;++role) {
        for (int phase=0;phase<swarmPhases;++phase) {
            rlViewport(phase*swarmTile,(5-role)*swarmTile,swarmTile,swarmTile);
            BeginMode3D({{-2.55f,3.35f,-3.5f},{0,.70f,0},{0,1,0},2.32f,CAMERA_ORTHOGRAPHIC});
            Rider rider{0,0,4};
            rider.personality=swarmRoles[role];
            rider.setTravel(tau*phase*wheelRadius/(swarmPhases*pedalGear));
            actor(rider,0,0,false);
            EndMode3D();
        }
    }
    rlViewport(0,0,swarmAtlas.texture.width,swarmAtlas.texture.height);
    EndTextureMode();
    for (int i = 0; i < 2; ++i) {
        destinations[i] = LoadRenderTexture(768,480);
        SetTextureFilter(destinations[i].texture,TEXTURE_FILTER_BILINEAR);
        BeginTextureMode(destinations[i]);
        ClearBackground({0,0,0,0});
        const Camera3D camera = i == 0
            ? Camera3D{{12,23,-25},{-13,1.5f,0},{0,1,0},25.f,CAMERA_ORTHOGRAPHIC}
            : Camera3D{{14,18,-24},{0,1.2f,5},{0,1,0},18.4f,CAMERA_ORTHOGRAPHIC};
        BeginMode3D(camera);
        const Vector3 island{i==0 ? -13.f : 0.f,-.94f,i==0 ? .4f : 4.f};
        const float radius = i==0 ? 15.f : 13.2f;
        DrawCylinder(island,radius,radius-.38f,1.0f,64,arcadeViolet);
        DrawCylinder({island.x,-.41f,island.z},radius,radius,.28f,64,Color{201,182,232,255});
        DrawCylinder({island.x,-.13f,island.z},radius,radius,.22f,64,i==0 ? arcadeMint : paving);
        if (i==0) {
            teachingSix(0,0,false);
            plantedTree(-7.2f,-9.2f,29,0,false,1.25f);
            plantedTree(-20.8f,7.9f,38,0,false,1.25f);
            plantedTree(-7.2f,6.1f,19,1);
        } else {
            lunchCanteen(0,true);
            for(float side : {-1.f,1.f}) {
                plantedTree(side*9.2f,-.35f,side>0 ? 33 : 28,0,false,1.21f);
                plantedTree(side*9.1f,9.1f,side>0 ? 21 : 27,0,false,1.08f);
            }
        }
        EndMode3D();
        EndTextureMode();

        postcardPhotos[i]=LoadRenderTexture(768,480);
        SetTextureFilter(postcardPhotos[i].texture,TEXTURE_FILTER_BILINEAR);
        BeginTextureMode(postcardPhotos[i]);
        ClearBackground({183,220,231,255});
        const Camera3D photo=i==0
            ? Camera3D{{1.0f,6.7f,-14.7f},{-12.4f,2.0f,0},{0,1,0},14,CAMERA_ORTHOGRAPHIC}
            : Camera3D{{8.4f,6.5f,-18.4f},{.0f,3.1f,5.1f},{0,1,0},13.2f,CAMERA_ORTHOGRAPHIC};
        BeginMode3D(photo);
        DrawPlane({-4,-.018f,4},{61,48},grass);
        if (i==0) teachingSix(0,0,false);
        else lunchCanteen(0);
        Rider student{i==0 ? -7.8f : 0.f,i==0 ? -.52f : 1.68f};
        student.personality=Personality::WalkGroup;
        student.junctionMotion=JunctionMotion::Turning;
        student.heading=149;
        actor(student,0,0,true);
        EndMode3D();
        EndTextureMode();
    }
    dormsPrepared = true;
}

// Free the shared cache while the Raylib context is still alive.
void Renderer::releaseCampus() const {
    if (!dormsPrepared) return;
    for (auto& side : dormModels)
        for (Model& model : side) UnloadModel(model);
    for (auto& side : canopyModels)
        for (Model& model : side) { UnloadModel(model); model={}; }
    for (auto& side : rearCampusModels)
        for (auto& district : side)
            for (Model& model : district) { UnloadModel(model); model={}; }
    for (auto& shell : canteenShells) {
        UnloadModel(shell);
        shell={};
    }
    if (sliceTarget.id != 0) {
        UnloadRenderTexture(sliceTarget);
        sliceTarget = {};
    }
    if (mochiTarget.id) {
        UnloadRenderTexture(mochiTarget);
        mochiTarget = {};
    }
    for (auto* target : {&lessonTarget,&swarmAtlas,
                         &postcardPhotos[0],&postcardPhotos[1]}) {
        if (target->id) UnloadRenderTexture(*target);
        *target={};
    }
    for (auto& destination : destinations) {
        if (destination.id) UnloadRenderTexture(destination);
        destination = {};
    }
    if (campusFog.id && campusFog.id!=rlGetShaderIdDefault()) UnloadShader(campusFog);
    campusFog={};
    dormsPrepared = false;
}

namespace {
Shader fogShader() {
    if (!campusFog.id) {
        // Depth is clip W for the perspective gameplay camera. This shades the
        // existing geometry in the same pass and preserves alpha for shadows.
        static constexpr char vertex[]=R"GLSL(#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
out vec2 uv;
out vec4 color;
out float distanceToEye;
void main() {
    gl_Position = mvp * vec4(vertexPosition, 1.0);
    uv = vertexTexCoord;
    color = vertexColor;
    distanceToEye = gl_Position.w;
}
)GLSL";
        static constexpr char fragment[]=R"GLSL(#version 330
in vec2 uv;
in vec4 color;
in float distanceToEye;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
out vec4 finalColor;
void main() {
    vec4 surface = texture(texture0, uv) * color * colDiffuse;
    float fog = min(0.30, 1.0 - exp(-0.008 * max(0.0, distanceToEye - 17.0)));
    vec3 warmth = surface.rgb * vec3(1.03, 1.01, 0.97);
    finalColor = vec4(mix(warmth, vec3(0.72, 0.86, 0.91), fog), surface.a);
}
)GLSL";
        campusFog=LoadShaderFromMemory(vertex,fragment);
    }
    return campusFog;
}

void shadeCampusModels(Shader shader) {
    for (auto& side : dormModels)
        for (Model& model : side)
            if (model.materialCount) model.materials[0].shader=shader;
    for (auto& side : canopyModels)
        for (Model& model : side)
            if (model.materialCount) model.materials[0].shader=shader;
    for (auto& side : rearCampusModels)
        for (auto& district : side)
            for (Model& model : district) model.materials[0].shader=shader;
    for (auto& shell : canteenShells)
        if (shell.materialCount) shell.materials[0].shader=shader;
}

void localSignal(const Simulation& simulation,const Camera3D& camera,const Projection& projection,bool projected);
}

namespace {
Camera3D rideSceneCamera(const Simulation& s, float cameraX, float perspective,
                         const CollisionAnimation& collision, float arrival, const Camera3D* comparison) {
    // Arrival pans use presentation time after the mission timer has frozen.
    const bool classArrival = s.mode() == RideMode::Class && arrival >= 0;
    const float panTime = std::clamp(arrival / 1.3f,0.f,1.f);
    const float pan = panTime * panTime * (3 - 2 * panTime);
    Camera3D camera=comparison ? *comparison : activeRideCamera(s,cameraX,perspective);
    if (!comparison && classArrival) {
        camera=streetCamera(cameraX,perspective,rideElevation-(rideElevation-55.f)*pan);
        camera.target.x-=1.26f+4.64f*pan;
        camera.position.x-=.68f+2.42f*pan;
    } else if (!comparison && s.mode()==RideMode::Lunch && arrival>=0) {
        camera=streetCamera(cameraX,perspective,rideElevation-(rideElevation-52.f)*pan);
        camera.target.z+=2.15f*pan;
        camera.position.z+=.85f*pan;
    }
    if (!comparison && s.impact().kind==ImpactKind::MotorVehicle) {
        const float composition = ease((s.rescueTime()-3.7f)/1.3f);
        camera.position.x -= 1.35f*composition;
        camera.target.x -= 1.35f*composition;
    }
    if (!comparison && collision.event.serial && collision.elapsed < .32f) {
        const float magnitude = collision.event.kind == ImpactKind::RecoverableMotor ? .48f : .28f;
        const float strength = (1 - collision.elapsed/.32f) * magnitude;
        camera.position.x += std::sin(collision.elapsed*75.f)*strength;
        camera.target.z += std::cos(collision.elapsed*58.f)*strength;
    }
    return camera;
}

constexpr Junction lunchStreetJunctions[]{
    {JunctionLayout::Residential,6,12.f,"Campus Crossing"},
    {JunctionLayout::Residential,2,4.f,"Residence Crossing"},
    {JunctionLayout::Residential,1,13.f,"Zijing Canteen Junction"}
};

const Junction* sceneryJunction(int id, bool lunch) {
    if (lunch)
        for (const Junction& junction : lunchStreetJunctions)
            if (junction.block == id) return &junction;
    for (const Junction& junction : campusJunctions)
        if (junction.block == id) return &junction;
    return nullptr;
}

void drawRideScenery(const Simulation& s, float time, bool comparison, int current,
                     float finish, const ScreenProjection& projection) {
    const float terrainSize = comparison ? 240.f : 104.f;
    const float terrainLength = comparison ? 240.f : 96.f;
    DrawPlane({0,-.015f,comparison ? 18.f : 5.f},{terrainSize,terrainLength},grass);
    const bool lunch = s.mode() == RideMode::Lunch;
    const bool algebra = s.mode() == RideMode::Class;
    const int firstBlock = current - (comparison ? 2 : 1);
    for (int block = firstBlock; block <= current + (comparison ? 4 : 1); ++block) {
        if (lunch && block >= static_cast<int>(lunchBlocks.size())) break;
        const float start = block * float(campusBlockMetres) - s.player.z;
        if (start > (comparison ? 96 : 21) || start + campusBlockMetres < (comparison ? -36 : -11)) continue;
        const int id = worldBlock(s.mode(), block);
        const Junction* junction = sceneryJunction(id,lunch);
        int singleArm=0;
        if (lunch && id==6) singleArm=lunchFirstArm;
        if (lunch && id==2) singleArm=lunchSecondArm;
        roadSection(start,id,zoneAt(s.mode(),block),time,algebra,lunch,&projection,junction,singleArm);
        if (junction) {
            const float location = block * float(campusBlockMetres) + junction->centre;
            const bool lunchCrossing = lunch && (id==1 || id==2 || id==6);
            drawJunction(*junction,location-s.player.z,s.junctionSignal(location),singleArm,
                         lunchCrossing,time,lunchCrossing || algebra);
        }
    }
    if (s.mode() == RideMode::Lunch) {
        if (std::abs(lunchBikeBay[1]-s.player.z) < 25.f) roadsideBicycleBay(s.player.z);
        for (float bump : lunchBumps)
            if (std::abs(bump-s.player.z)<22) lunchSpeedBump(bump-s.player.z);
    }
    if (s.mode() != RideMode::Endless && finish >= -2 && finish < 19 &&
        s.definition().destination != Zone::Gate && s.mode() != RideMode::Class && s.mode() != RideMode::Lunch) {
        DrawCube({4.45f, 0.07f, finish}, 2.18f, 0.043f, 4.25f, tint(paving, 0.36f));
        DrawCube({5.35f, 0.91f, finish - 1.2f}, 0.29f, 1.8f, 0.28f, jade);
        DrawCube({5.35f, 1.74f, finish - 1.2f}, 0.34f, 0.43f, 1.10f, jade);
    }
}

void drawRideTraffic(const Simulation& s, float time, const CollisionAnimation& collision,
                     const ScreenProjection& projection, bool showRiders) {
    for (int i = 0; showRiders && i < s.trafficCount(); ++i) {
        const Rider& rider = s.traffic[i];
        const float gap = rider.z - s.player.z;
        if (!visibleWithCamera(s,rider,projection) &&
            !(rider.flashingHeadlights && std::abs(gap)<24.f)) continue;
        const bool involved = collision.event.rider == i && rider.reaction > 0 && !collision.finished();
        if (rider.vehicle != Vehicle::None) {
            crossingVehicle(rider,gap,time);
            continue;
        }
        if (rider.obstacle) {
            rlPushMatrix();
            rlTranslatef(rider.x, 0.06f, gap);
            rlRotatef(s.mode() == RideMode::Lunch ? 12.f : 57.f, 0, 0, 1);
            commuter(0, violet, false, Personality::Leisure, true);
            rlPopMatrix();
            continue;
        }
        actor(rider, s.player.z, time, false, involved ? collision.reaction() * 0.76f : 0,
              -collision.event.direction);
        deliveryEffects(rider,s.player.z,time);
        personalityMotion(rider,gap,time);
    }
}

void drawRidePlayer(const Simulation& s, float time, const CollisionAnimation& collision,
                    float arrival, bool classArrival, float finish, bool showRiders) {
    if (arrival >= 0.0f && s.mode() == RideMode::Lunch) {
        const float roll = std::clamp(arrival/.65f,0.f,1.f);
        const float walk = std::clamp((arrival-.70f)/1.9f,0.f,1.f);
        Rider mochi=s.player;
        mochi.x += (lunchParkingX-mochi.x)*roll;
        mochi.z += finish*roll + .28f*roll;
        mochi.junctionMotion = JunctionMotion::Turning;
        mochi.heading = -80*roll;
        mochi.roll(std::hypot(mochi.x-s.player.x,mochi.z-s.player.z));
        if (roll < 1) actor(mochi,s.player.z,time,true);
        else {
            rlPushMatrix();
            rlTranslatef(lunchParkingX,.065f,finish+.28f);
            rlRotatef(-80,0,1,0);
            commuter(mochi.wheel,violet,false,Personality::Leisure,true,mochi.crank);
            rlPopMatrix();
            mochi.personality=Personality::WalkGroup;
            mochi.x=lunchParkingX*(1-walk);
            mochi.z+=1.73f*walk;
            mochi.heading=65;
            mochi.wheel=30*walk;
            actor(mochi,s.player.z,time,true,0,1,false,.065f);
        }
    } else if (arrival >= 0.0f) {
        const float roll = std::min(1.0f, arrival / 0.65f);
        const float walk = std::clamp((arrival - 0.78f) / 1.82f, 0.0f, 1.0f);
        const bool photo = s.mode() == RideMode::Crossing;
        const float entranceZ = s.definition().metres - s.player.z;
        const float easedRoll = roll * roll * (3 - 2 * roll);
        const float parkX = classArrival
            ? s.player.x + (teachingDropOffX - s.player.x) * easedRoll
            : s.player.x + (photo ? 0.25f : 1.38f) * roll;
        const float parkZ = classArrival ? (entranceZ + .96f) * easedRoll
                                        : (1 - (1 - roll) * (1 - roll)) * 0.9f;
        Rider rider = s.player;
        rider.x = parkX;
        rider.z += parkZ;
        rider.roll(std::hypot(parkX-s.player.x,parkZ));
        if (arrival < 0.65f) {
            if (classArrival) {
                rider.junctionMotion = JunctionMotion::Turning;
                rider.heading = -90 * ease((roll-.12f)/.78f);
                rider.lean *= 1 - roll;
            }
            actor(rider, s.player.z, time, true,0,1,false,
                  classArrival ? .046f * easedRoll : 0);
        } else {
            rlPushMatrix();
            rlTranslatef(parkX,classArrival ? .046f : 0,parkZ);
            if (classArrival) rlRotatef(-90,0,1,0);
            rlRotatef(13, 0, 0, 1);
            commuter(rider.wheel,violet,false,Personality::Leisure,true,rider.crank);
            rlPopMatrix();
            Rider student{parkX + walk * (classArrival ? teachingEntranceX - teachingDropOffX : photo ? 0.8f : 3.15f),
                          s.player.z + parkZ + walk * (classArrival ? -.96f : .50f)};
            student.personality = Personality::WalkGroup;
            student.wheel = walk * (classArrival ? 34 : 18);
            if (classArrival) {
                student.junctionMotion = JunctionMotion::Turning;
                student.heading = walk < .97f ? -78 : -145;
            }
            actor(student, s.player.z, time, true, s.mode() == RideMode::Dinner ? std::sin(walk * 3.14159f) * 0.30f : 0,
                  1,false,classArrival ? .056f + .056f * walk : 0);
            if (photo) {
                for (int i : {-1, 1}) {
                    Rider friendRider{student.x + 0.77f * i, student.z + 0.52f};
                    friendRider.variant = i;
                    friendRider.personality = Personality::WalkGroup;
                    actor(friendRider, s.player.z, time, false);
                }
            }
        }
    } else if (s.impact().kind == ImpactKind::MotorVehicle) {
        crashScene(s,time);
    } else if (showRiders) {
        if (collision.event.serial && (!collision.finished() || collision.event.final)) {
            drawImpactPose(s.player,collision,time+collision.elapsed);
        } else {
            Rider playerPose=s.player;
            playerPose.lean+=s.bumpLean();
            const float rush=s.chargeIntensity();
            actor(playerPose,s.player.z,time,true,0,1,false,s.bumpLift(),s.bumpPitch()+(s.braking() ? 5.f : 0.f),rush);
            for (const DeliveryDust& puff : s.brakeDust()) {
                if (puff.remaining <= 0) continue;
                const float age = 1-puff.remaining/brakeDustSeconds;
                const float z = puff.z-s.player.z;
                DrawSphereEx({puff.x+.18f*age,.09f+.24f*age,z},
                             .07f+.12f*std::sin(age*tau*.5f),5,8,Fade(arcadePaper,1-age));
                const Color skid = Fade(arcadeInk,.64f*(1-age));
                DrawPlane({puff.x,.019f,z},{.113f,.27f},skid);
            }
            const float landing=s.bumpLanding();
            if (landing>0 && landing<1) {
                for (int i=0;i<4;++i)
                    dustCloud(s.player.x+(i-1.5f)*.22f,s.bumpPosition()+1.6f-s.player.z-i*.23f,
                              landing,.65f+.16f*i);
            }
        }
    }
}

void drawRideSceneOverlays(const Simulation& s, float time, float cameraX,
                           const Camera3D& camera, const ScreenProjection& projection,
                           const CollisionAnimation& collision, float arrival, bool classArrival,
                           float finish, int current, bool comparison) {
    if (s.result()==RouteResult::Riding || s.rescuing()) localSignal(s,camera,{cameraX,s.player.z},false);

    const auto cue = [&](Vector3 at, const char* label, Color tone, int size) {
        const Vector2 screen = arcadeProject(at, camera);
        const int wide = MeasureText(label, size);
        DrawRectangleRounded({screen.x - wide / 2.0f - 5, screen.y - 3, static_cast<float>(wide + 10),
                              static_cast<float>(size + 6)}, 0.55f, 6, Fade(cream, 0.88f));
        DrawText(label, static_cast<int>(screen.x) - wide / 2, static_cast<int>(screen.y), size, tone);
    };
    if (s.mode()!=RideMode::Class && s.mode()!=RideMode::Lunch)
    for (int block = current - 1; block <= current + (comparison ? 4 : 1); ++block) {
        const int id = worldBlock(s.mode(), block);
        const float start = block * campusBlockMetres - s.player.z;
        for (const Junction& junction : campusJunctions) {
            if (id != junction.block) continue;
            const float gap = start + junction.centre;
            if (gap < -5 || gap > 15) continue;
            const Signal signal = s.junctionSignal(block * campusBlockMetres + junction.centre);
            if (signal != Signal::Go)
                cue({3.6f, 2.15f, gap - 3.25f}, signal == Signal::Stop ? "STOP" : "WAIT",
                    signal == Signal::Stop ? brick : dark, 18);
        }
    }
    if (collision.event.serial && collision.elapsed < .49f) {
        const Vector2 at = arcadeProject({collision.event.x,2.15f,collision.event.z-s.player.z},camera);
        const bool motor = collision.event.kind == ImpactKind::MotorVehicle || collision.event.kind == ImpactKind::RecoverableMotor;
        comicBurst({at.x+111.f*collision.event.direction,at.y-64.f},motor ? "CRASH!" : "OUCH!",
                   47,Color{252,161,188,255},std::min(1.f,(.49f-collision.elapsed)/.14f));
    } else if (s.bumpSurprised()) {
        const Vector2 at = arcadeProject({s.player.x+.5f,2.27f+s.bumpLift(),.1f},camera);
        comicBurst({at.x+55,at.y-40},"!!!",35,arcadeGold);
    }
    if (collision.event.serial && collision.elapsed > .29f && collision.elapsed < 1.06f &&
        !collision.event.final) {
        const Vector2 at = arcadeProject({s.player.x,1.63f,0},camera);
        speechBubble({at.x-53,at.y},collision.event.kind==ImpactKind::Walker ? "Are you OK?" : "Sorry!",
                     std::min(1.f,(1.06f-collision.elapsed)/.20f));
        if (collision.event.rider >= 0) {
            const Rider& other = s.traffic[collision.event.rider];
            if (other.active && visibleWithCamera(s,other,projection) && collision.event.kind!=ImpactKind::Walker) {
                const Vector2 them=arcadeProject({other.x,1.68f,other.z-s.player.z},camera);
                speechBubble({them.x+40,them.y-16},"Hey!",std::min(1.f,(1.06f-collision.elapsed)/.28f));
            }
        }
    } else if (s.result() == RouteResult::Riding && arrival < 0) {
        for (const Rider& rider : s.traffic) {
            const float gap = rider.z-s.player.z;
            if (!rider.active || rider.personality!=Personality::Social || gap < 4.f || gap > 10.f ||
                std::fmod(time+rider.id*.19f,9.5f) > .82f || !visibleWithCamera(s,rider,projection)) continue;
            const auto friendNearby = std::any_of(s.traffic.begin(),s.traffic.end(),[&](const Rider& other) {
                return &other != &rider && other.active && other.personality == Personality::Social &&
                       std::abs(other.z-rider.z)<1.7f && std::abs(other.x-rider.x)<2.8f;
            });
            if (friendNearby) {
                speechBubble(arcadeProject({rider.x,1.78f,gap},camera),"Wait up!");
                break;
            }
        }
    }
    if (arrival > 1.14f && arrival < 2.9f && s.mode()!=RideMode::Class && s.mode()!=RideMode::Lunch)
        cue({classArrival ? teachingEntranceX + 1.2f : s.player.x + (s.mode() == RideMode::Crossing ? 1.12f : 3.75f),
             2.45f, classArrival ? finish + 2.1f : 1.35f},
            s.mode() == RideMode::Crossing ? "CLICK!" :
            s.mode() == RideMode::Lunch ? "LUNCH SECURED!" :
            s.mode() == RideMode::Dinner ? "PHEW!" : "I MEANT TO DO THAT!", jade, 21);
}

}

void Renderer::draw3D(const Simulation& s, float cameraX, float time, float perspective,
                      const CollisionAnimation& collision, float arrival, const Camera3D* comparison,
                      bool showRiders,WorldPreview preview) const {
    // Keep scenery at gameplay resolution on Retina. The HUD is drawn afterwards.
    const bool useSliceTarget = !arcadeCanvasActive &&
        (s.mode()==RideMode::Class || s.mode()==RideMode::Lunch) && sliceTarget.id!=0 &&
        GetScreenWidth()==arcadeWidth && GetScreenHeight()==arcadeHeight &&
        (GetRenderWidth()>arcadeWidth || GetRenderHeight()>arcadeHeight);
    if (useSliceTarget) beginArcadePreview(sliceTarget);
    ClearBackground({183, 220, 231, 255});
    const bool classArrival = s.mode() == RideMode::Class && arrival >= 0;
    const Camera3D camera = rideSceneCamera(s, cameraX, perspective, collision, arrival, comparison);
    // The elevated camera never needs a near plane at ground-detail scale.
    rlSetClipPlanes(0.75, 160);
    BeginMode3D(camera);
    const ScreenProjection projection(camera);
    worldPreview=preview;
    if (preview.warmLighting) {
        const Shader shade=fogShader();
        shadeCampusModels(shade);
        BeginShaderMode(shade);
    }
    const int current = static_cast<int>(std::floor(s.player.z / 24));
    const float finish = s.definition().metres - s.player.z;
    drawRideScenery(s, time, comparison != nullptr, current, finish, projection);
    drawRideTraffic(s, time, collision, projection, showRiders);
    drawRidePlayer(s, time, collision, arrival, classArrival, finish, showRiders);
    if (preview.warmLighting) {
        EndShaderMode();
        const Shader original{rlGetShaderIdDefault(),rlGetShaderLocsDefault()};
        shadeCampusModels(original);
    }
    worldPreview={};
    EndMode3D();
    drawRideSceneOverlays(s, time, cameraX, camera, projection, collision, arrival,
                          classArrival, finish, current, comparison != nullptr);

    if (useSliceTarget) {
        endArcadePreview();
        DrawTextureRec(sliceTarget.texture, {0, 0, 1280, -720}, {0, 0}, WHITE);
    }

}

void CollisionAnimation::update(const CollisionEvent& next, float dt) {
    if (next.serial != event.serial) {
        event = next;
        elapsed = 0;
    } else {
        elapsed = std::min(2.0f, elapsed + std::clamp(dt, 0.0f, 0.1f));
    }
}

float CollisionAnimation::reaction() const {
    if (event.serial == 0) return 0;
    if (event.final) return std::sin(std::min(1.0f, elapsed / 0.48f) * 1.5708f);
    if (elapsed >= 0.90f) return 0;
    return std::sin(elapsed * 16) * (1 - elapsed / 0.90f);
}

namespace {
void resultDiamond(float age) {
    constexpr Color tiles[]{arcadeLilac,arcadeMint,arcadePaper,Color{238,186,203,255},
                            Color{253,226,148,255},Color{190,217,234,255}};
    const float scale = .86f + .14f*ease(age/.42f) + .065f*std::sin(ease(age/.58f)*tau*.5f);
    const auto point = [&](int u,int v) {
        return Vector2{640+(u-v)*(66.5f*scale),358+(u+v-8)*(40.f*scale)};
    };
    for (int row=0;row<8;++row) for (int col=0;col<8;++col) {
        const Vector2 a=point(row,col), b=point(row+1,col), c=point(row+1,col+1), d=point(row,col+1);
        const int tone=(row*7+col*5)%6;
        DrawTriangle(a,c,b,tiles[tone]);
        DrawTriangle(a,d,c,tiles[(tone+2+row%2)%6]);
    }
    if (age>=1.65f) return;
    for (int i=0;i<28;++i) {
        const float time=std::max(0.f,age-i%6*.046f);
        if (time==0) continue;
        const float angle=i*2.39996f;
        const float spread=ease(time/.87f);
        const Vector2 at{640+std::cos(angle)*(324+spread*(137+i%6*20)),
                         342+std::sin(angle)*(117+160*spread)+40*time*time};
        DrawPoly(at,4,5.f+i%4,i*17+time*63,Fade(tiles[i%6],std::clamp((1.65f-age)/.48f,0.f,1.f)));
    }
}

void gradientRank(char rank,Vector2 center,int size) {
    const Font font = GetFontDefault();
    const int glyph = GetGlyphIndex(font,rank);
    const Rectangle source = font.recs[glyph];
    const float scale = float(size)/font.baseSize;
    const float wide = source.width*scale, high = source.height*scale;
    const float x = center.x-wide*.5f, y = center.y-high*.5f;
    const char letter[]{rank,0};
    DrawText(letter,int(x+4),int(y+6),size,Fade(arcadeInk,.45f));
    for (int dx : {-2,0,2}) for (int dy : {-2,0,2})
        DrawText(letter,int(x+dx),int(y+dy),size,arcadePaper);
    const Color top = rank=='S' ? Color{111,192,155,255} : rank=='A' ? Color{132,174,223,255} :
                      rank=='B' ? Color{221,153,87,255} : Color{214,138,163,255};
    const Color bottom=ColorLerp(arcadeViolet,top,.23f);
    const float u0=source.x/font.texture.width, u1=(source.x+source.width)/font.texture.width;
    const float v0=source.y/font.texture.height, v1=(source.y+source.height)/font.texture.height;
    rlSetTexture(font.texture.id);
    rlBegin(RL_QUADS);
    rlColor4ub(top.r,top.g,top.b,255);
    rlTexCoord2f(u0,v0); rlVertex2f(x,y);
    rlColor4ub(bottom.r,bottom.g,bottom.b,255);
    rlTexCoord2f(u0,v1); rlVertex2f(x,y+high);
    rlTexCoord2f(u1,v1); rlVertex2f(x+wide,y+high);
    rlColor4ub(top.r,top.g,top.b,255);
    rlTexCoord2f(u1,v0); rlVertex2f(x+wide,y);
    rlEnd();
    rlSetTexture(0);
}

void drawResult(const Renderer& renderer,const Simulation& s,RecordUpdate records,bool saveFailed,
                float time,int selected,bool offerUnlock) {
    const bool success=s.result()==RouteResult::Arrived;
    const bool timeout=s.result()==RouteResult::Timeout;
    const bool crash=s.impact().kind==ImpactKind::MotorVehicle;
    const float c=arcadeWidth*.5f;
    const float center=crash ? c+280 : c;
    const float left=crash ? c+51 : success ? c-398 : c-512;
    const float width=crash ? 463.f : success ? 796.f : 1024.f;
    const Color resultPaper=crash ? Color{253,223,235,255} :
                            timeout ? Color{255,229,206,255} : arcadePaper;
    DrawRectangle(0,0,arcadeWidth,arcadeHeight,Fade(arcadeInk,crash ? .20f : .43f));
    const char* title=success ? "MISSION COMPLETE!" : timeout ? "TIME OUT!" :
                      crash ? "VEHICLE CRASH!" : "THREE COLLISIONS!";
    if (success) resultDiamond(time);
    arcadePanel({left,crash ? 184.f : success ? 185.f : 155.f,width,crash ? 371.f : success ? 353.f : 455.f},resultPaper);
    if (success) {
        arcadeAngled({center-263,147,526,60},14,arcadeLilac);
        DrawText(title,int(center-MeasureText(title,39)/2),157,39,arcadeInk);
    } else dimensionalWord(title,{center,124},crash ? 36 : 48,resultPaper);
    const auto score=s.missionResult();
    const int hearts=std::max(0,3-s.collisions());
    const char rank[]{score.grade(hearts,s.mode()),'\0'};
    const float entrance=std::clamp(time/.38f,0.f,1.f);
    const int rankSize=success ? 127+int(27*std::sin(entrance*tau*.5f)) : 79;
    const Vector2 rankCenter=crash ? Vector2{left+378,299} : Vector2{left+(success ? 258.f : 402.f),332};
    if (success) gradientRank(rank[0],rankCenter,rankSize);
    else dimensionalWord(rank,rankCenter,rankSize,arcadeLilac);
    if (!crash) {
        const MochiPose pose=success ? MochiPose::Celebrating : timeout ? MochiPose::Exhausted : MochiPose::Fallen;
        renderer.drawMochi({left+16,success ? 237.f : 198.f,success ? 180.f : 338.f,success ? 187.f : 297.f},pose,time);
        if (success && hearts==3) {
            DrawText("PERFECT RIDE",int(rankCenter.x-MeasureText("PERFECT RIDE",20)*.5f),432,20,arcadeViolet);
        }
    }
    if (timeout) {
        DrawRectangleRounded({rankCenter.x-54,396,111,45},.67f,10,arcadePaper);
        DrawText("0:00",int(rankCenter.x-38),402,32,arcadeViolet);
    }
    const int x=int(left+(crash ? 30 : success ? 412 : 537));
    const char* story=success ? s.mode()==RideMode::Class ? "Just in time!\nNow explain eigenvalues." : s.definition().success :
                      timeout ? "You ran out of time." :
                      crash ? "The ambulance reached the crash." : "Mochi took a tumble.";
    arcadeBody(story,x,success ? 218 : 213);
    DrawText("FINAL SCORE",x,success ? 273 : 257,17,arcadeViolet);
    DrawText(TextFormat("%06d",score.total()),x,success ? 292 : 276,53,arcadeInk);
    arcadeBody(TextFormat("Time  %.2f s",s.elapsed()),x,success ? 353 : 345);
    for (int i=0;i<3;++i)
        pixelHeart(x+198+i*36,success ? 353 : 345,3,i<hearts ? Color{218,67,118,255} : Color{158,147,173,255});
    DrawLineEx({float(x),378},{float(x+337),378},2,Fade(arcadeViolet,.30f));
    arcadeBody(TextFormat("Skill  %d",score.skill),x,396);
    arcadeBody(TextFormat("Finish  %d",score.completion),x+191,396);
    arcadeBody(TextFormat("Time bonus  %d",score.time),x,435);
    arcadeBody(TextFormat("Heart bonus  %d",score.hearts),x+191,435);
    if (success && (saveFailed || (time<4.f && records))) {
        const char* mark=saveFailed ? "RECORD SAVE FAILED" : records.highScore ? "NEW RECORD" : "NEW BEST TIME";
        const float badgeWidth=MeasureText(mark,18)+43.f;
        DrawRectangleRounded({float(x),482,badgeWidth,35},1.f,8,records.highScore ? arcadeGold : arcadeMint);
        DrawText(mark,x+19,490,18,arcadeInk);
        if (records.highScore && !saveFailed) DrawPoly({x+badgeWidth-14,493},4,5,0,arcadePaper);
    }
    const auto bounds = [&](int index) { return resultButton(index,crash,offerUnlock); };
    constexpr const char* actions[]{"Retry","Main Menu","Continue"};
    constexpr const char* prompts[]{"R","M","Enter"};
    for (int i=0;i<(offerUnlock ? 3 : 2);++i)
        arcadeButton(bounds(i),actions[i],selected==i,UiIcon::None,true,offerUnlock ? i==2 : i==0,
                     prompts[i],success ? arcadeMint : arcadeLilac,false,{arcadeReflow(i,selected,bounds,9.f),0});
}
}

void Renderer::drawHud(const Simulation& s, const CollisionAnimation& collision, RecordUpdate records,
                       bool saveFailed,float arrival,float resultTime,bool showResults,int selected,
                       bool offerUnlock) const {
    constexpr Color paper{252, 240, 218, 246};
    const int width = arcadeWidth;
    const bool ended = s.result()!=RouteResult::Riding;
    if (showResults && ended && !(collision.event.final && !collision.finished()) &&
        (s.result()!=RouteResult::Arrived || arrival>=2.9f)) {
        drawResult(*this,s,records,saveFailed,resultTime,selected,offerUnlock);
        return;
    }
    const bool endless = s.mode() == RideMode::Endless;
    const Zone zone = zoneAt(s.mode(), static_cast<int>(s.player.z / 24));
    if (collision.event.serial && collision.elapsed < 0.24f) {
        DrawRectangleLinesEx({3, 3, static_cast<float>(width - 6),
                              static_cast<float>(arcadeHeight - 6)}, 5, Fade(brick, 0.83f));
    }
    arcadePanel({22, 21, 302, 95}, paper);
    DrawText(s.definition().title, 37, 33, 22, dark);
    arcadeBody(zoneName(endless ? zone : s.definition().destination),37,60,arcadeInk);
    if (endless) {
        DrawText(TextFormat("%.0f m", s.player.z), 37, 87, 16, jade);
    } else {
        DrawRectangleRounded({37, 90, 270, 7}, 0.65f, 6, tint(road, 0.48f));
        const float progress = std::clamp(s.player.z / s.definition().metres, 0.0f, 1.0f);
        DrawRectangle(37, 90, static_cast<int>(270 * progress), 7, jade);
    }
    const int seconds = static_cast<int>(endless ? s.elapsed() : std::ceil(s.remaining()));
    const bool urgent = !endless && seconds <= 10;
    const int timerSize = urgent ? 49 + int(5 * std::pow(s.remaining() - std::floor(s.remaining()),3)) : 49;
    const char* timer = TextFormat("%d:%02d", seconds / 60, seconds % 60);
    const int timerX = (width - MeasureText(timer,timerSize)) / 2;
    for (int dx : {-2,0,2})
        for (int dy : {-2,0,2}) DrawText(timer,timerX+dx,26+dy,timerSize,arcadeInk);
    DrawText(timer,timerX,26,timerSize,urgent ? arcadeGold : arcadePaper);

    const float speed = arrival >= 0 && s.result() == RouteResult::Arrived
        ? s.player.speed * std::max(0.f,1-arrival/.65f) : s.player.speed;
    const float speedFraction = std::clamp(speed/10.f,0.f,1.f);
    const float needleFraction = arrival>=0 ? speedFraction : std::clamp(s.gaugeSpeed()/10.f,0.f,1.f);
    const Color speedTone = s.braking() ? Color{201,94,142,255} :
                            s.charging() ? Color{226,129,57,255} : arcadeViolet;
    const Vector2 gauge{width-205.f,67};
    DrawRing(gauge,26,34,180,360,28,Fade(arcadeInk,.54f));
    DrawRing(gauge,28,32,180,360,28,arcadePaper);
    const float speedArc = 180*speedFraction;
    if (speedArc > 0) DrawRing(gauge,28,32,180,180+speedArc,24,speedTone);
    for (int i=0;i<=6;++i) {
        const float a=(180+180.f*i/6)*tau/360;
        DrawLineEx({gauge.x+22*std::cos(a),gauge.y+22*std::sin(a)},
                   {gauge.x+25*std::cos(a),gauge.y+25*std::sin(a)},1.5f,arcadeInk);
    }
    const float angle=(180+180*needleFraction)*tau/360;
    DrawLineEx(gauge,{gauge.x+24*std::cos(angle),gauge.y+24*std::sin(angle)},4.9f,arcadePaper);
    DrawLineEx(gauge,{gauge.x+23*std::cos(angle),gauge.y+23*std::sin(angle)},2.7f,arcadeInk);
    DrawCircleV(gauge,4.5f,arcadeInk);
    const auto instrumentText=[](const char* label,int x,int y,int size) {
        for (int dx : {-1,1}) for (int dy : {-1,1})
            DrawText(label,x+dx,y+dy,size,arcadeInk);
        DrawText(label,x,y,size,arcadePaper);
    };
    instrumentText(TextFormat("%02d",int(std::round(speed*3.6f))),width-155,36,37);
    instrumentText("km/h",width-95,51,18);
    constexpr Color fire[]{{255,225,138,255},{255,211,109,255},{255,192,90,255},
                           {255,168,72,255},{247,140,61,255},{240,106,65,255},{226,73,77,255}};
    const float charge = arrival>=0 || ended ? 0.f : s.chargeIntensity();
    const float sweep = std::fmod(s.elapsed()*8.f,9.f);
    for (int i=0;i<7;++i) {
        const float height=8.f+i*1.8f;
        const float bottom=113.f-i*i*.49f;
        const Rectangle segment{width-241.f+i*29.f,bottom-height,22,height};
        arcadeAngled({segment.x-1,segment.y-1,segment.width+2,segment.height+2},2.8f,Fade(arcadeInk,.55f));
        arcadeAngled(segment,2.8f,ColorLerp(fire[i],Color{204,194,199,255},.80f));
        const float fill=std::clamp(charge*7-i,0.f,1.f);
        if (fill>0) {
            const float glow=.38f*charge*std::max(0.f,1-std::abs(sweep-i));
            arcadeAngled({segment.x,segment.y+height*(1-fill),segment.width,height*fill},2.8f*fill,
                         ColorLerp(fire[i],arcadePaper,glow));
        }
    }
    const int hearts = std::max(0,3-s.collisions());
    for (int i=0;i<3;++i) {
        const int x=width-202+i*60;
        const int y=129-int(4*std::sin(s.elapsed()*3.1f+i*.69f));
        arcadeHeart(x,y,4,i<hearts,collision.event.serial && i==hearts ? collision.elapsed : -1.f);
    }
    const float recharge=1-s.bellRemaining()/playerBellSeconds;
    arcadeFloatingBox({22,arcadeHeight-67.f,139,43},paper,1.f);
    arcadeKeyPrompt({45,arcadeHeight-45.f},"E");
    arcadeBody("Bell",65,arcadeHeight-59,ColorLerp(arcadeViolet,arcadeInk,recharge));
    DrawRectangleRounded({65,arcadeHeight-37.f,77,5},1.f,6,Fade(arcadeInk,.15f));
    if (recharge>0) DrawRectangleRounded({65,arcadeHeight-37.f,77*recharge,5},1.f,6,arcadeMint);
    if (s.mode() == RideMode::Class || s.mode() == RideMode::Lunch) {
        arcadePanel({22,125,236,73},paper);
        DrawText("SCORE",36,135,14,arcadeViolet);
        DrawText(TextFormat("%06d",s.score().points),36,152,34,arcadeInk);
        const int combo = std::clamp(s.score().combo, 1, 5);
        const std::string_view event = s.score().feedback;
        const bool pass = event == "CLOSE CALL!" || event == "NICE PASS!";
        const bool milestone = pass && (s.score().combo == 3 || s.score().combo == 5);
        const float crossing = firstJunctionPosition(s.mode(),campusJunctions[0]);
        const bool crossingWarning = crossing - s.player.z >= -5 && crossing - s.player.z <= 15 &&
                                     s.junctionSignal(crossing) != Signal::Go;
        const bool shout = (pass || event == "CLEAN CROSSING!" || event == "FULL SPEED!") &&
                           s.score().pulse > 1.10f && collision.elapsed > .58f && !urgent &&
                           !crossingWarning && !s.bumpSurprised() && s.result() == RouteResult::Riding;
        DrawText(TextFormat("x%d",combo),192,155,shout ? 27 : 23,arcadeViolet);
        if (shout) {
            const char* label = event == "CLOSE CALL!" ? "CLOSE CALL!" :
                                milestone ? TextFormat("COMBO x%d!",combo) :
                                event == "NICE PASS!" ? "NICE OVERTAKE!" : s.score().feedback;
            const float t = (1.55f-s.score().pulse)/.45f;
            comicBurst({173,241-12*t},label,23,arcadeGold,1.f-.23f*t);

        }

    }
    if (s.protection() > 0 && s.collisions() < 3) {
        const char* warning = s.collisions() == 2 ? "One hit left" : "Recovering";
        DrawRectangleRounded({static_cast<float>(width / 2 - 69), 82, 138, 30}, 0.5f, 8, paper);
        DrawText(warning, (width - MeasureText(warning, 18)) / 2, 88, 18, brick);
    }
    if (s.result() == RouteResult::Riding) {
        const char* notice = nullptr;
        if (s.mode() == RideMode::Lunch && s.protection() <= 0 && !urgent && !s.bumpSurprised()) {
            for (float bump : lunchBumps) {
                if (bump - s.player.z > .3f && bump - s.player.z < 14.f) notice = "SPEED BUMP   /   BRAKE";
            }
            for (float crossing : {lunchEarlyCrossing,lunchSecondCrossing,lunchJunction}) {
                if (crossing - s.player.z < 15.f && crossing - s.player.z > -1.f &&
                    s.junctionSignal(crossing) != Signal::Go)
                    notice = crossing == lunchJunction ? "CANTEEN CHAOS   /   CROSSING TRAFFIC" :
                                                         "CROSSING TRAFFIC";
            }
        }
        if (!notice && !endless && s.definition().metres - s.player.z <= 25) notice = "DESTINATION AHEAD";
        if (notice) {
            const int labelWidth = MeasureText(notice,17);
            DrawRectangleRounded({(width-labelWidth)*.5f-15,arcadeHeight-60.f,labelWidth+30.f,32},
                                 .35f,8,paper);
            DrawText(notice,(width-labelWidth)/2,arcadeHeight-53,17,arcadeInk);
        }
    }

}

namespace {
void localSignal(const Simulation& simulation,const Camera3D& camera,const Projection& projection,bool projected) {
    float gap = 25.f;
    SignalReading reading;
    const auto consider = [&](float position) {
        const float ahead = position-simulation.player.z;
        if (ahead < -2.f || ahead >= gap) return;
        const SignalReading sample = simulation.signalReading(position);
        if (sample.seconds <= 0.f) return;
        gap = ahead;
        reading = sample;
    };
    if (simulation.mode()==RideMode::Class) consider(firstJunctionPosition(RideMode::Class,campusJunctions.front()));
    if (simulation.mode()==RideMode::Lunch)
        for (float junction : {lunchEarlyCrossing,lunchSecondCrossing,lunchJunction}) consider(junction);
    if (reading.seconds<=0.f) return;
    const Vector2 anchor = projected ? projection.p(-3.4f,simulation.player.z+gap-3.1f,2.55f) :
                                       arcadeProject({-3.4f,2.55f,gap-3.1f},camera);
    if (anchor.x < 315 || anchor.x > arcadeWidth-157 || anchor.y < 46 || anchor.y > arcadeHeight-82) return;
    // Keep the cream capsule beside the roadside post and clear of the heading timer.
    const Rectangle capsule{anchor.x+13,anchor.y-22,131,42};
    const bool green = reading.phase==Signal::Go;
    const bool red = reading.phase==Signal::Stop;
    const Color tone = green ? Color{78,143,122,255} : red ? Color{181,78,101,255} : Color{168,111,47,255};
    arcadeFloatingBox(capsule,arcadePaper,1.f);
    const Vector2 icon{capsule.x+21,capsule.y+21};
    DrawCircleV(icon,12,tone);
    if (green) arcadeIcon(UiIcon::Next,icon,arcadePaper);
    else if (red) DrawLineEx({icon.x-5,icon.y},{icon.x+5,icon.y},2.3f,arcadePaper);
    else arcadeIcon(UiIcon::Clock,icon,arcadePaper);
    DrawText(green ? "GREEN" : red ? "STOP" : "WAIT",int(capsule.x+39),int(capsule.y+14),14,tone);
    DrawText(TextFormat("%ds",int(std::ceil(reading.seconds))),int(capsule.x+91),int(capsule.y+11),20,arcadeInk);
}
}

void Renderer::drawTrafficCalls(const Simulation& simulation,float perspective,bool projected,
                                const Camera3D* comparison) const {
    const Camera3D camera=comparison ? *comparison : activeRideCamera(simulation,simulation.cameraX(),perspective);
    const Projection projection{simulation.cameraX(),simulation.player.z};
    if (projected && (simulation.result()==RouteResult::Riding || simulation.rescuing()))
        localSignal(simulation,camera,projection,projected);
    if (simulation.result()!=RouteResult::Riding) return;
    const Vector2 player=projected ? projection.p(simulation.player.x,simulation.player.z,1.05f) :
                                     arcadeProject({simulation.player.x,1.05f,0},camera);
    bellRings(player,playerBellSeconds-simulation.bellRemaining());
    if (simulation.chargeIntensity()>.01f) {
        const float charge=simulation.chargeIntensity();
        for (float side : {-1.f,1.f}) for (int i=0;i<8;++i) {
            const float t=std::fmod(simulation.elapsed()*(.9f+.07f*i)+i*.137f,1.f);
            const float x=arcadeWidth*.5f+side*(arcadeWidth*.5f-10-121*(1-t));
            const float y=185.f+i*68.f+(t-.5f)*46;
            const Vector2 tip{x-side*(28+65*t)*charge,y-(17+23*t)*charge};
            const Color fill=Fade(i%3==0 ? arcadeGold : arcadePaper,charge*(.13f+.69f*t));
            const Vector2 a{x,y-4-t*4}, b{x+side*14,y+3+t*8};
            if (side<0) DrawTriangle(a,b,tip,fill);
            else DrawTriangle(a,tip,b,fill);
        }
    }
    const bool dense = simulation.mode()==RideMode::Lunch;
    if (!dense && (simulation.remaining() <= 10 || simulation.protection() > .5f ||
                   simulation.score().pulse > 1.10f)) return;
    for (const TrafficCall& call : simulation.trafficCalls()) {
        if (call.remaining <= 0) continue;
        float x = call.x, z = call.z;
        for (const Rider& rider : simulation.traffic) {
            if (rider.active && rider.id == call.riderId) {
                x = rider.x;
                z = rider.z;
                break;
            }
        }
        // Keep the call on screen through its fade even if the source rides past the camera.
        const float relativeZ = std::clamp(z - simulation.player.z,-8.f,24.f);
        const Vector2 anchor = projected ? projection.p(x,simulation.player.z+relativeZ,1.35f) :
                                           arcadeProject({x,1.35f,relativeZ},camera);
        const float age = (dense ? trafficCallSeconds : algebraTrafficCallSeconds)-call.remaining;
        const float opacity = std::min(1.f,call.remaining/.35f);
        const int size = int((call.horn ? (dense ? 48 : 37) : (dense ? 41 : 31))*(.62f+.38f*ease(age/.14f)));
        const char* label = call.horn ? "HONK!" : "RING!";
        const float comicX = anchor.x+std::sin(age*46.f+call.riderId%11)*(dense ? 7.f : 2.5f);
        const float y = anchor.y-62-float(call.riderId%4)*(dense ? 37 : 12)+std::cos(age*37.f)*4;
        if (!dense) {
            speechBubble({comicX,std::max(170.f,y+44)},call.horn ? "HONK HONK" : "RING RING",opacity);
            break;
        }
        const Color tone = call.horn ? arcadeGold : arcadePaper;
        comicBurst({comicX+(dense ? 85 : 50),dense ? y-29 : std::max(112.f,y-19)},
                   label,size*4/5,tone,opacity*(dense ? .91f : .66f),5);
        comicBurst({comicX-24,dense ? y : std::max(136.f,y)},label,size,tone,opacity);
    }
}
