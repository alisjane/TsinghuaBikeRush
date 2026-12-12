#include "Renderer.h"
#include "ArcadeUi.h"
#include "rlgl.h"
#include <cmath>
#include <algorithm>
#include <vector>
#include <string_view>
namespace {
constexpr float tau = 6.2831853f;
const Color road={151,163,181,255}, grass={183,209,128,255}, cream={246,233,215,255}, jade={75,154,140,255}, lime={179,209,107,255}, sun={240,239,160,255}, violet={166,161,216,255}, dark={72,88,109,255};
Color trafficColor(Personality type);

Vector3 pedalPosition(float wheel, int side) {
    const float angle = wheel + (side == 1 ? 0 : tau / 2);
    return {side * 0.44f, 0.34f + 0.15f * std::sin(angle),
            -0.02f + 0.15f * std::cos(angle)};
}


void tube(Vector3 a, Vector3 b, float radius, Color color) {
    DrawCylinderEx(a, b, radius, radius, 6, color);
}
struct Projection{float x,z;Vector2 p(float a,float b,float h=0)const{float d=std::max(1.f,b-z+6);float k=570/d;return {GetScreenWidth()*.5f-(a-x)*k,GetScreenHeight()*.34f+(3.5f-h)*k};}float scale(float b)const{return 570/std::max(1.f,b-z+6);}};
void quad(Vector2 a,Vector2 b,Vector2 c,Vector2 d,Color col){DrawTriangle(a,c,b,col);DrawTriangle(a,d,c,col);}
void sprite(const Projection&p,const Rider&r,Color c,bool rider,bool player=false,float lift=0){float k=p.scale(r.z);Vector2 a=p.p(r.x,r.z);DrawEllipse((int)a.x,(int)a.y,k*.43f,k*.16f,{74,106,142,65});const auto project=[&](float x,float z,float h){return p.p(x,z,h+lift);};Vector2 b=project(r.x,r.z-.55f,.32f),f=project(r.x,r.z+.55f,.32f);for(auto q:{b,f}){DrawEllipse(q.x,q.y,k*.10f,k*.32f,dark);DrawEllipse(q.x,q.y,k*.065f,k*.24f,cream);DrawLineEx(q,{q.x+std::cos(r.wheel)*k*.06f,q.y+std::sin(r.wheel)*k*.22f},2,dark);}Vector2 seat=project(r.x,r.z-.24f,.77f),handle=project(r.x,r.z+.43f,1);DrawLineEx(b,seat,k*.07f,c);DrawLineEx(seat,f,k*.07f,c);DrawLineEx(b,f,k*.07f,c);DrawLineEx(f,handle,k*.04f,dark);DrawRectangleRounded({handle.x-k*.17f,handle.y,k*.34f,k*.22f},.3f,6,{205,181,141,255});if(rider) {
    const Color lavender{177,157,221,255};
    for (int side : {-1,1}) {
        const Vector3 pedal = pedalPosition(r.wheel, side);
        const Vector2 crank = project(r.x, r.z - .02f, .34f);
        const Vector2 platform = project(r.x + pedal.x, r.z + pedal.z, pedal.y);
        const Vector2 foot = project(r.x + pedal.x, r.z + pedal.z, pedal.y + .066f);
        const Vector2 hip = project(r.x + side * .22f, r.z, .98f);
        DrawLineEx(crank, platform, k * .025f, dark);
        DrawLineEx(hip, foot, k * .10f, player ? lavender : c);
        DrawCircleV(foot, k * .065f, player ? lavender : c);
    }
    const Vector2 body = project(r.x,r.z-.19f,1.19f);
    if (player) {
        DrawEllipse(body.x,body.y,k*.553f,k*.395f,lavender);
    } else {
        DrawEllipse(body.x, body.y, k * .53f, k * .395f, c);
    }
}}
}
void Renderer::draw2D(const Simulation&s,float cx,float time)const{ClearBackground({183,220,231,255});int w=GetScreenWidth(),h=GetScreenHeight();DrawRectangle(0,h*.34f,w,h,grass);Projection p{cx,s.player.z};float near=s.player.z-1,far=s.player.z+80;
 // Extend the ground beyond the bottom edge and use Raylib's counterclockwise winding.
 float groundNear = s.player.z - 3.0f;
 quad(p.p(-3.3f,groundNear),p.p(3.3f,groundNear),p.p(3.3f,far),p.p(-3.3f,far),road);
 for(float x:{-3.95f,3.95f}){
   quad(p.p(x-.65f,groundNear),p.p(x+.65f,groundNear),p.p(x+.65f,far),p.p(x-.65f,far),{224,210,192,255});
 }
 float start=std::floor(s.player.z/40)*40;for(int j=1;j>=0;j--){float z=start+j*40;for(int k=5;k>=0;k--){float zz=z+8+k*2.1f;if(zz<near)continue;quad(p.p(-4.5f,zz),p.p(-4.5f,zz+2.1f),p.p(-4.5f,zz+2.1f,9),p.p(-4.5f,zz,9),cream);for(int f=0;f<5;f++){float y=1.3f+f*1.45f;quad(p.p(-4.45f,zz+.3f,y),p.p(-4.45f,zz+1.8f,y),p.p(-4.45f,zz+1.8f,y+1),p.p(-4.45f,zz+.3f,y+1),{130,164,190,255});}}for(int i=2;i>=0;i--){float zz=z+5+i*12;if(zz<near)continue;float x=i==1?-3.8f:4.8f,k=p.scale(zz),height=i==1?3.5f:i==2?1.8f:2.7f;Vector2 b=p.p(x,zz),top=p.p(x,zz,height);DrawEllipse(b.x,b.y,k,k*.25f,{74,106,142,50});DrawLineEx(b,top,k*.15f,{159,130,103,255});for(int n=0;n<4;n++)DrawEllipse(top.x+std::cos(n*1.57f)*k*.45f+std::sin(time+zz)*k*.04f,top.y+std::sin(n*1.57f)*k*.3f,k*.7f,k*.65f,n==0?jade:n==2?sun:lime);}for(int i=0;i<3;i++){float zz=z+12+i*1.2f;if(zz>=near)sprite(p,Rider{4.5f,zz,0},violet,false);}if(z+19>=near){Vector2 b=p.p(5,z+19,.48f);float k=p.scale(z+19);DrawRectangle(b.x-k*.75f,b.y,k*1.5f,k*.15f,{177,145,112,255});DrawEllipse(b.x,b.y-k*.1f,k*.14f,k*.1f,cream);}if(z+8>=near)DrawLineEx(p.p(-3.8f,z+8),p.p(-3.8f,z+8,3.1f),3,dark);}
 if (s.mode()==RideMode::Lunch) {
     const auto arm = [&](float z, int side) {
         if (z < near || z > far) return;
         const float outer = side*24.f, inner = side*campusRoadHalfWidth;
         const float left = std::min(outer,inner), right = std::max(outer,inner);
         quad(p.p(left,z-2.5f),p.p(right,z-2.5f),p.p(right,z+2.5f),p.p(left,z+2.5f),road);
         for (float x : {-2.6f,-1.9f,-1.2f,-.5f,.2f,.9f,1.6f,2.3f})
             quad(p.p(x,z+2.8f,.02f),p.p(x+.30f,z+2.8f,.02f),
                  p.p(x+.30f,z+4.2f,.02f),p.p(x,z+4.2f,.02f),cream);
     };
     arm(lunchEarlyCrossing,lunchFirstArm);
     arm(lunchSecondCrossing,lunchSecondArm);
     arm(lunchJunction,1);
     arm(lunchJunction,-1);
     for (float parked : lunchBikeBay)
         if (parked >= near && parked < far) sprite(p,Rider{4.68f,parked},violet,false);
     for(float bump:lunchBumps) {
         if(bump<near || bump>far) continue;
         for(int i=0;i<12;++i) {
             const float x=-3.27f+i*.55f;
             quad(p.p(x,bump-.11f,.09f),p.p(x+.54f,bump-.11f,.09f),
                  p.p(x+.54f,bump+.11f,.09f),p.p(x,bump+.11f,.09f),i%2?sun:dark);
         }
     }
 }
 auto riders = s.traffic;
 std::sort(riders.begin(), riders.begin() + s.trafficCount(),
           [](const Rider& a, const Rider& b) { return a.z > b.z; });
 for (int i = 0; i < s.trafficCount(); ++i) {
     const auto& rider = riders[i];
     if (!rider.active || rider.z < near || rider.z > far) continue;
     if (rider.vehicle != Vehicle::None) {
         const Vector2 at=p.p(rider.x,rider.z,.7f);
         const float scale=p.scale(rider.z);
         const bool shuttle = rider.vehicle == Vehicle::Shuttle;
         const float length = vehicleLength(rider.vehicle) * scale;
         const float height = (shuttle ? 1.35f : .84f) * scale;
         DrawRectangleRounded({at.x-length/2,at.y-height/2,length,height},.28f,8,
                              shuttle ? violet : Color{208,134,117,255});
         const int windows = shuttle ? 5 : 2;
         for (int i = 0; i < windows; ++i) {
             const float bay = length / (windows + 1.f);
             DrawRectangle(int(at.x-length/2+bay*(i+.48f)),int(at.y-height*.36f),
                           int(bay*.71f),int(height*.39f),{117,157,177,255});
         }
     } else if (onFoot(rider.personality)) {
         const Vector2 pos = p.p(rider.x, rider.z, 0.47f);
         const float scale = p.scale(rider.z);
         DrawEllipse(pos.x, pos.y, scale * 0.28f, scale * 0.38f, trafficColor(rider.personality));
         DrawRectangle(pos.x, pos.y, scale * 0.15f, scale * 0.18f, violet);
     } else {
         sprite(p, rider, trafficColor(rider.personality), !rider.obstacle);
         if (rider.personality == Personality::Delivery) {
             const float scale = p.scale(rider.z);
             const Vector2 cargo = p.p(rider.x,rider.z-.52f,.76f);
             DrawRectangle(int(cargo.x-scale*.23f),int(cargo.y-scale*.21f),
                           int(scale*.46f),int(scale*.39f),{233,169,65,255});
             if (rider.deliveryBurst > 0) {
                 for (int i = -1; i <= 1; ++i) {
                     const float x = rider.x+i*.37f;
                     DrawLineEx(p.p(x,rider.z-.67f,.34f),p.p(x,rider.z-1.7f,.26f),2.f,cream);
                     const Vector2 dust = p.p(x,rider.z-1.04f-i*.18f,.10f);
                     DrawCircleV(dust,scale*.15f,Fade(cream,.56f));
                 }
             }
         }
     }
 }
 sprite(p,s.player,violet,true,true,s.bumpLift());
 if (s.bumpSurprised()) {
     const Vector2 cue = p.p(s.player.x+.5f,s.player.z,1.9f+s.bumpLift());
     arcadeWord("!!!",int(cue.x),int(cue.y),22,arcadePaper);
 }
}

namespace {
constexpr Color brick{192, 131, 118, 255};
constexpr Color glass{117, 157, 177, 255};
constexpr Color paving{227, 210, 189, 255};
constexpr Color roof{127, 145, 161, 255};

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
            colors[ring][side] = tint(color, 0.23f * (-0.37f * x + 0.81f * y - 0.44f * z));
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

void contactShadow(float x, float z, float width, float length, float ground = 0) {
    const float height = ground + 0.018f;
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < 18; ++i) {
        const float a = tau * i / 18;
        const float b = tau * (i + 1) / 18;
        rlColor4ub(78, 93, 142, 95);
        rlVertex3f(x, height, z);
        rlColor4ub(78, 93, 142, 0);
        rlVertex3f(x + width * std::cos(b), height, z + length * std::sin(b));
        rlVertex3f(x + width * std::cos(a), height, z + length * std::sin(a));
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

void cyclistFoot(float wheel, int side, Vector3 hip, Color color) {
    const Vector3 pedal = pedalPosition(wheel, side);
    const Vector3 foot{pedal.x, pedal.y + 0.066f, pedal.z};
    tube(hip, foot, 0.061f, color);
    softShape(foot, {0.106f, 0.050f, 0.105f}, tint(color, 0.20f));
}

void commuter(float wheel, Color frame, bool cargo, Personality style = Personality::Leisure,
              bool player = false) {
    constexpr Vector3 rear{0, 0.328f, -0.55f};
    constexpr Vector3 front{0, 0.328f, 0.55f};
    constexpr Vector3 crank{0, 0.34f, -0.02f};
    constexpr Vector3 seat{0, 0.76f, -0.24f};
    constexpr Vector3 stem{0, 0.73f, 0.38f};
    if (cargo) {
        tire(rear.z, wheel);
        tire(front.z, wheel);
        const Color shell = {233,169,65,255};
        softShape({0,.41f,-.30f},{.22f,.24f,.45f},shell,true,true);
        DrawCube({0,.34f,.07f},.42f,.12f,.53f,dark);
        softShape({0,.61f,.37f},{.21f,.29f,.14f},shell,true,true);
        tube(front,{0,.91f,.34f},.055f,dark);
        tube({-.33f,.92f,.33f},{.33f,.92f,.33f},.031f,dark);
        DrawCube({0,.76f,-.25f},.34f,.11f,.43f,dark);
        DrawCube({0,.71f,.52f},.24f,.17f,.08f,cream);
        DrawCube({0,.55f,-.75f},.17f,.11f,.08f,{193,100,75,255});
        DrawCube({0,.83f,-.68f},.54f,.44f,.48f,{240,178,56,255});
        DrawCube({0,1.05f,-.68f},.57f,.07f,.51f,tint(sun,-.12f));
        DrawCube({0,.88f,-.929f},.30f,.075f,.01f,cream);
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
        const Vector3 pedal = pedalPosition(wheel, sign);
        tube(crank, pedal, 0.016f, dark);
        DrawCube(pedal, 0.14f, 0.032f, 0.08f, cream);
    }
    if (style == Personality::Late || style == Personality::Distracted || style == Personality::Racer) {
        if (style == Personality::Racer) {
            for (float side : {-1.0f, 1.0f})
                tube({side * 0.27f, 0.95f, 0.29f}, {side * 0.29f, 0.78f, 0.43f}, 0.024f, dark);
        } else DrawCube({0, 0.64f, -0.56f}, 0.30f, 0.055f, 0.47f, frame);
        return;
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

Color trafficColor(Personality type) {
    switch (type) {
    case Personality::Late: return {242, 179, 154, 255};
    case Personality::Distracted: return {177, 191, 229, 255};
    case Personality::Social: return {247, 221, 152, 255};
    case Personality::Pedestrian: return {232, 178, 194, 255};
    case Personality::Delivery: return {245, 205, 79, 255};
    case Personality::Racer: return {133, 183, 201, 255};
    case Personality::Controller: return {200, 221, 135, 255};
    case Personality::WalkGroup: return {209, 180, 221, 255};
    default: return {186, 213, 130, 255};
    }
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
    const float y = walking ? 0.58f : 1.18f;
    const float z = walking ? 0 : -0.19f;
    const Vector3 body = walking ? Vector3{0.32f, 0.40f, 0.27f}
                                 : Vector3{0.530f - 0.15f * taper * taper, 0.395f, depth};
    const float bob = 0.015f * std::sin(rider.wheel * 2.0f);
    const float turn = rider.personality == Personality::Distracted
        ? 19 * std::sin(time * 2.2f) : rider.personality == Personality::Social
        ? (rider.variant % 2 == 0 ? -21 : 21) * std::max(0.0f, std::sin(time * 1.8f)) : 0;
    rlPushMatrix();
    rlTranslatef(0, y + bob, z);
    rlRotatef(turn, 0, 1, 0);
    softShape({0, 0, 0}, body, color, true, coarse, taper, posture);
    const bool blink = std::fmod(time + rider.homeX + 10, 3.8f) > 3.68f;
    for (float side : {-1.0f, 1.0f}) {
        softShape({side * body.x * 0.39f, body.y * 0.67f, body.z * 0.75f + posture * 0.55f},
                  {0.031f, blink ? 0.008f : 0.046f, 0.031f}, dark);
    }
    rlPopMatrix();
    for (int side : {-1, 1}) {
        const float phase = rider.wheel + (side > 0 ? tau / 2 : 0);
        if (walking) {
            const Vector3 foot{side * 0.13f, 0.11f + 0.06f * std::sin(phase), 0.18f * std::cos(phase)};
            tube({side * 0.15f, y - body.y * 0.82f, z}, foot, 0.052f, color);
            softShape(foot, {0.074f, 0.062f, 0.083f}, color);
        } else {
            const Vector3 hip{side * .22f, y + bob - .31f, z};
            if (rider.personality == Personality::Delivery) {
                const Vector3 foot{side * .18f, .44f, .15f};
                tube(hip,foot,.061f,color);
                softShape(foot,{.091f,.05f,.10f},color);
            } else cyclistFoot(rider.wheel, side, hip, color);
            const bool phone = side > 0 && rider.personality == Personality::Distracted;
            const Vector3 hand{side * 0.29f, phone ? 1.31f : 0.92f, phone ? 0.21f : 0.33f};
            tube({side * body.x * 0.68f, y - 0.06f, z}, hand, 0.043f, color);
            if (phone) {
                DrawCube(hand, 0.17f, 0.09f, 0.25f, dark);
                DrawCube({hand.x, hand.y + 0.048f, hand.z}, 0.13f, 0.009f, 0.19f, {170, 220, 231, 255});
            }
        }
    }
    if (hurried) {
        softShape({0, y + 0.01f, z - body.z * 0.89f}, {0.24f, 0.25f, 0.17f}, jade, true);
        DrawCube({0, y - 0.09f, z - 0.357f}, 0.12f, 0.028f, 0.015f, cream);
    }
    if (rider.personality == Personality::Racer) {
        softShape({0, y + 0.27f, z + 0.13f}, {0.29f, 0.11f, 0.36f}, cream);
        DrawCube({0, y + 0.37f, z + 0.13f}, 0.087f, 0.028f, 0.37f, violet);
    }
    if (rider.personality == Personality::Delivery) {
        softShape({0,y+.30f,z-.025f},{.33f,.14f,.30f},tint(sun,-.03f),true,true);
        DrawCube({0,y-.06f,z-.37f},.32f,.09f,.06f,cream);
    }
    if (rider.personality == Personality::Controller) {
        const bool stop = rider.state == TrafficState::Waiting;
        const float paddle = stop ? 1.32f + (rider.protesting ? 0.16f * std::sin(time * 18) : 0) : 0.80f;
        DrawCube({0, y, -0.05f}, 0.59f, 0.25f, 0.51f, sun);
        DrawCube({0, y + 0.10f, 0.21f}, 0.55f, 0.049f, 0.035f, cream);
        tube({0.31f, 0.59f, 0.12f}, {0.45f, paddle, 0.12f}, 0.035f, dark);
        softShape({0.45f, paddle, 0.12f}, {0.19f, 0.19f, 0.10f}, stop ? brick : jade);
    } else if (walking && rider.personality != Personality::WalkGroup) {
        const float swing = 0.08f * std::sin(rider.wheel);
        DrawCube({0.28f, y + 0.09f + swing, 0.18f}, 0.22f, 0.095f, 0.27f, violet);
        DrawCube({0.28f, y + 0.113f + swing, 0.20f}, 0.19f, 0.06f, 0.22f, cream);
    }
    if (rider.personality == Personality::Social) {
        softShape({0, y + body.y * 0.91f, z}, {body.x * 0.74f, 0.092f, 0.24f}, jade);
    }
}

void mochiPebble(const Rider& rider, bool walking, float impact = 0) {
    constexpr Color lavender{177, 157, 221, 255};
    constexpr Color eyes{19, 16, 25, 255};
    const float y = walking ? 0.53f : 1.19f + 0.013f * std::sin(rider.wheel * 2);
    const float z = walking ? 0.0f : -0.19f;
    const float squash = std::abs(impact);
    softShape<24, 40>({0, y, z}, {0.553f * (1 + .18f * squash), 0.395f * (1 - .24f * squash), 0.373f}, lavender, true);
    for (int side : {-1, 1}) {
        // Both eyes have circular faces and sit flush with the curved front.
        rlPushMatrix();
        rlTranslatef(side * 0.174f, y + 0.120f * (1 - .24f * squash), z + 0.329f);
        rlRotatef(side * 13.0f, 0, 1, 0);
        rlRotatef(-15, 1, 0, 0);
        softShape<20, 24>({0, 0, 0}, {0.041f, 0.041f, 0.022f}, eyes);
        rlPopMatrix();
        if (walking) {
            const Vector3 foot{side * 0.19f,
                0.083f + 0.05f * std::max(0.0f, side * std::sin(rider.wheel)),
                side * 0.08f * std::sin(rider.wheel)};
            softShape({side * 0.40f, y - 0.14f, z + 0.13f},
                      {0.087f, 0.105f, 0.079f}, lavender);
            softShape({foot.x, foot.y + 0.08f, foot.z},
                      {0.088f, 0.100f, 0.094f}, lavender);
            softShape(foot, {0.105f, 0.083f, 0.12f}, lavender);
        } else {
            cyclistFoot(rider.wheel, side, {side * 0.22f, y - 0.31f, z}, lavender);
            const Vector3 hand{side * 0.29f, 0.965f, 0.275f};
            tube({side * 0.31f, y - 0.13f, z + 0.19f}, hand, 0.049f, lavender);
            softShape(hand, {0.064f, 0.063f, 0.067f}, lavender);
        }
    }
}

void actor(const Rider& rider, float base, float time, bool player, float response = 0,
           float impactDirection = 1, bool final = false, float ground = 0) {
    const bool walking = onFoot(rider.personality);
    const float z = rider.z - base;
    if (player) {
        rlDrawRenderBatchActive();
        rlDisableDepthMask();
        contactShadow(rider.x + 0.25f, z + 0.27f, 0.90f, walking ? 0.68f : 1.17f);
        if (!walking) {
            contactShadow(rider.x, z - 0.55f, 0.21f, 0.30f);
            contactShadow(rider.x, z + 0.55f, 0.21f, 0.30f);
        }
        rlDrawRenderBatchActive();
        rlEnableDepthMask();
    } else {
        contactShadow(rider.x + 0.12f, z + 0.10f, 0.57f, walking ? 0.42f : 0.91f, ground);
    }
    rlPushMatrix();
    rlTranslatef(rider.x, ground, z);
    const float heading = rider.junctionMotion != JunctionMotion::Road ? rider.heading :
                          walking ? rider.direction * 90.0f :
                          rider.direction < 0 ? 180.0f : 0.0f;
    rlRotatef(heading, 0, 1, 0);
    const float tip = final ? 70.0f * response : 24.0f * response;
    rlTranslatef(impactDirection * std::abs(response) * 0.15f, std::abs(response) * 0.07f, 0);
    rlRotatef(-rider.lean * (player ? 88.0f : 57.2958f) + impactDirection * tip, 0, 0, 1);
    if (!walking) commuter(rider.wheel, player ? violet : trafficColor(rider.personality),
                           rider.personality == Personality::Delivery,
                           player ? Personality::Leisure : rider.personality, player);
    if (walking) rlScalef(1 + 0.12f * std::abs(response), 1 - 0.16f * std::abs(response), 1);
    if (player) mochiPebble(rider, walking, response);
    else mascot(rider, trafficColor(rider.personality), time, std::abs(z) > 7.0f);
    rlPopMatrix();
}

void deliveryEffects(const Rider& rider, float baseZ, float time) {
    // Dust stays where the tire kicked it up as the e-bike moves away.
    for (const DeliveryDust& dust : rider.dust) {
        if (dust.remaining <= 0) continue;
        const float age = 1.f-dust.remaining/deliveryDustSeconds;
        const float radius = .13f+.24f*age;
        const Color powder = Fade(Color{247,210,155,255},.89f*(1-age*age));
        DrawSphereEx({dust.x-.09f*age,.09f+.13f*age,dust.z-baseZ},radius,6,8,powder);
        DrawSphereEx({dust.x+radius*.56f,.11f+.12f*age,dust.z-baseZ+.07f},radius*.70f,5,7,powder);
    }
    if (rider.deliveryBurst <= 0) return;
    const float heading = rider.junctionMotion == JunctionMotion::Road
        ? (rider.direction < 0 ? 180.f : 0.f) : rider.heading;
    const float alpha = std::min(1.f,rider.deliveryBurst / .22f);
    rlPushMatrix();
    rlTranslatef(rider.x,0,rider.z-baseZ);
    rlRotatef(heading,0,1,0);
    for (int line = 0; line < 3; ++line) {
        const float side = (line-1)*.40f;
        const float pulse = .23f * std::sin(time*34.f+line);
        tube({side,.40f + .13f*line,-.61f},
             {side,.40f + .13f*line,-1.78f-pulse},.035f,Fade(arcadePaper,alpha));
    }
    rlPopMatrix();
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
RenderTexture2D guideTarget{};
std::array<RenderTexture2D, 2> destinations{};

Model compileDorm(float side, int block) {
    std::vector<Vector3> vertices;
    std::vector<Color> colors;
    const auto box = [&](Vector3 center, float width, float height, float length, Color color) {
        const float x = width / 2, y = height / 2, z = length / 2;
        const Vector3 corners[]{
            {-x,-y,-z}, {x,-y,-z}, {x,y,-z}, {-x,y,-z},
            {-x,-y,z}, {x,-y,z}, {x,y,z}, {-x,y,z}
        };
        constexpr int triangles[]{
            0,2,1,0,3,2,4,5,6,4,6,7,0,4,7,0,7,3,
            1,2,6,1,6,5,3,7,6,3,6,2,0,1,5,0,5,4
        };
        for (int index : triangles) {
            const Vector3 corner = corners[index];
            vertices.push_back({center.x + corner.x, center.y + corner.y, center.z + corner.z});
            colors.push_back(color);
        }
    };
    dorm(side, 0, block, box);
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
    for (float pier : {-3.8f, -1.43f, 1.43f, 3.8f}) {
        DrawCube({pier, 1.44f, z}, 0.53f, 2.88f, 1.13f, cream);
        DrawCube({pier, 0.19f, z}, 0.72f, 0.38f, 1.27f, tint(cream, -0.14f));
        DrawCube({pier, 2.81f, z}, 0.69f, 0.18f, 1.26f, cream);
    }
    for (float center : {-2.61f, 0.0f, 2.61f}) {
        const float radius = center == 0 ? 1.18f : 0.89f;
        for (int stone = 0; stone < 9; ++stone) {
            const float angle = (stone + 0.5f) * 3.141593f / 9;
            rlPushMatrix();
            rlTranslatef(center + radius * std::cos(angle), 2.55f + radius * std::sin(angle), z);
            rlRotatef(angle * 57.2958f, 0, 0, 1);
            DrawCube({0, 0, 0}, 0.38f, 0.43f, 1.11f, tint(cream, stone % 2 ? -0.06f : 0.07f));
            rlPopMatrix();
        }
    }
    DrawCube({0, 3.90f, z}, 8.23f, 0.38f, 1.16f, cream);
    DrawCube({0, 4.14f, z}, 8.48f, 0.13f, 1.32f, roof);
    DrawCube({0, 4.34f, z}, 3.35f, 0.43f, 1.13f, cream);
    DrawCube({0, 4.59f, z}, 3.55f, 0.13f, 1.24f, tint(cream, 0.18f));
    // Stroke-built 清华园 plaque, facing approaching riders. No font asset.
    const auto stroke = [&](float base, float x, float y, float u, float v) {
        DrawLine3D({base - x * 0.24f, 4.2f + y * 0.27f, z - 0.572f},
                   {base - u * 0.24f, 4.2f + v * 0.27f, z - 0.572f}, dark);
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

void auditorium(float z) {
    const float x = 10.4f;
    DrawCube({x, 2.2f, z}, 6.0f, 4.4f, 8.3f, brick);
    DrawCube({x + 1.5f, 2.35f, z}, 5.2f, 4.7f, 9.6f, tint(brick, -0.10f));
    DrawCylinder({x, 4.14f, z}, 2.72f, 2.72f, 0.72f, 20, cream);
    softShape({x, 4.78f, z}, {2.62f, 1.37f, 2.62f}, {124, 167, 154, 255});
    DrawCube({x - 3.13f, 2.0f, z}, 0.16f, 3.24f, 5.8f, tint(brick, -0.28f));
    for (int door = -1; door <= 1; ++door) {
        const float dz = z + door * 1.49f;
        DrawCube({x - 3.24f, 1.12f, dz}, 0.07f, 2.06f, 0.91f, dark);
        softShape({x - 3.24f, 2.06f, dz}, {0.06f, 0.49f, 0.47f}, dark);
    }
    for (float dz : {-2.60f, -0.87f, 0.87f, 2.60f}) {
        DrawCylinder({x - 4.32f, 0.41f, z + dz}, 0.17f, 0.22f, 2.94f, 9, cream);
        DrawCube({x - 4.32f, 3.38f, z + dz}, 0.48f, 0.20f, 0.43f, cream);
    }
    DrawCube({x - 3.75f, 3.59f, z}, 1.70f, 0.30f, 6.55f, cream);
    DrawTriangle3D({x - 4.62f, 3.71f, z + 3.28f}, {x - 4.62f, 3.71f, z - 3.28f},
                   {x - 4.62f, 4.55f, z}, cream);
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
    constexpr Color court{110, 166, 150, 255};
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
        DrawCube({x, courtTop + .002f, key}, 2.3f, .004f, 2.65f, tint(court,-.18f));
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

void drawJunction(const Junction& junction, float centre, Signal signal, int singleArm = 0, bool lunch = false) {
    const bool residential = junction.layout == JunctionLayout::Residential;
    const bool library = junction.layout == JunctionLayout::Library;
    const float width = lunch && singleArm == lunchSecondArm ? 3.9f : residential ? 5.10f : library ? 3.45f : 4.20f;
    for (float side : {-1.0f, 1.0f}) {
        if ((singleArm && side != singleArm) || (library && side < 0)) continue;
        const float offset = !residential && !library && side < 0 ? 1.85f : 0;
        const float arm = centre + offset;
        const float reach = lunch ? lunchArmEndX-campusRoadHalfWidth :
                            residential ? 17.0f : library ? 12.4f : 14.0f;
        DrawCube({side * (3.3f + reach / 2), 0.119f, arm}, reach, 0.045f, width, road);
        if (lunch) {
            DrawCube({0,.062f,centre},6.6f,.045f,width,road);
            DrawCube({side*3.38f,.099f,arm},.42f,.09f,width,road);
            for (int stripe = -3; stripe <= 3; ++stripe)
                DrawCube({side*4.45f,.149f,arm+stripe*.63f},1.64f,.009f,.29f,cream);
        }
        for (float edge : {-1.0f, 1.0f}) {
            DrawCube({side * (4.08f + reach / 2), 0.148f, arm + edge * (width * 0.5f + 0.65f)},
                     reach - 1.55f, 0.07f, 1.30f, paving);
            DrawCube({side * (4.08f + reach / 2), 0.16f, arm + edge * (width * 0.5f + 0.07f)},
                     reach - 1.55f, 0.08f, 0.14f, cream);
        }
        DrawCube({side * 6.24f, 0.144f, arm}, 0.11f, 0.016f, width - 0.45f, cream);
        for (int i = 0; i < 3; ++i) {
            const float x = side * (7.1f + i * 1.25f);
            DrawCube({x, 0.145f, arm}, 0.70f, 0.014f, 0.075f, cream);
        }
        plantedTree(side * (residential ? 9.5f : 10.2f), arm + width / 2 + 2.05f,
                    junction.block * 9 + (side > 0 ? 7 : 2), residential ? 0 : 1);
        DrawCube({side * 7.13f, 0.11f, centre - 4.02f}, 3.46f, 0.024f, 1.82f, tint(grass, -0.13f));
        for (int i = 0; i < 3; ++i) {
            const float x = side * (6.1f + i * 0.8f);
            DrawCylinder({x, 0, centre - 4.02f}, 0.042f, 0.047f, 0.52f, 6, roof);
        }
        rlPushMatrix();
        rlTranslatef(side * 7.18f, 0.06f, centre - 4.13f);
        rlRotatef(side * 42, 0, 1, 0);
        commuter(0, residential ? violet : jade, false);
        rlPopMatrix();
    }
    const float crossing = centre + 3.65f;
    for (int i = -4; i <= 4; ++i)
        DrawCube({0.67f * i, 0.004f, crossing}, 0.34f, 0.009f, 1.89f, cream);
    DrawCube({0, 0.004f, centre - 3.0f}, 6.16f, 0.009f, 0.23f, cream);
    DrawCube({0, 0.004f, centre + 5.15f}, 6.16f, 0.009f, 0.20f, cream);
    const Color lamp = signal == Signal::Stop ? Color{234, 112, 105, 255} :
                       signal == Signal::Prepare ? sun : jade;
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

void teachingSix(float roadsideZ, float time) {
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
    DrawCube({12.8f,.039f,z}, 16.0f,.08f,22.5f,paving);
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
            DrawCube({0,y,.12f},length*.86f,.36f,.08f,glass);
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
    groundName(6.42f,.132f,z-.73f,"TEACHING SIX",.014f,cream,true);
    groundName(10.4f,5.36f,z-7.2f,"A",.048f,cream,true);
    groundName(14.4f,7.56f,z+7.65f,"B",.048f,cream,true);
    groundName(18.45f,3.83f,z-1.15f,"C",.044f,cream,true);
    for(int i=0;i<5;++i) {
        const float x=10.0f+.91f*i;
        const float pz=z+2.55f+(i%2)*.95f;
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
    for(int i=0;i<2;++i) {
        Rider student{9.5f+i*1.7f+.65f*std::sin(time+i),z+1.78f-i*.46f};
        student.personality=Personality::WalkGroup;
        student.wheel=time*2;
        actor(student,0,time,false,0,1,false,.11f);
    }
    rlPopMatrix();
}

Vector2 trackPoint(float width, float length, float radius, int index) {
    constexpr int perCorner = 8;
    constexpr float halfPi = tau / 4;
    const int corner = (index / (perCorner + 1)) % 4;
    const float angle = (corner + (index % (perCorner + 1)) / float(perCorner)) * halfPi;
    return {(corner==0||corner==3 ? 1 : -1)*(width-radius)+radius*std::cos(angle),
            (corner<2 ? 1 : -1)*(length-radius)+radius*std::sin(angle)};
}

void trackRing(float x,float z,float width,float length,float radius,float stripe,float height,Color color) {
    constexpr int points=36;
    for(int i=0;i<points;++i) {
        const auto point = [&](int j, float inset) {
            const Vector2 p=trackPoint(width-inset,length-inset,radius-inset,j);
            return Vector3{x+p.x,height,z+p.y};
        };
        const Vector3 a=point(i,0),b=point(i+1,0),c=point(i+1,stripe),d=point(i,stripe);
        DrawTriangle3D(a,c,b,color);
        DrawTriangle3D(a,d,c,color);
    }
}

void zijingField(float z,float time) {
    constexpr float x=-23.0f;
    DrawCube({x,.005f,z},35,.045f,27.6f,paving);
    DrawCube({x,.03f,z},32,.012f,24.6f,{110,162,104,255});
    trackRing(x,z,16.5f,12.8f,3.3f,2.9f,.044f,{185,99,94,255});
    for(int lane=0;lane<=5;++lane) {
        const float inset=.08f+.54f*lane;
        trackRing(x,z,16.5f-inset,12.8f-inset,3.3f-inset,.04f,.051f,cream);
    }
    for(int strip=0;strip<6;++strip)
        DrawCube({x+(strip-2.5f)*4.0f,.039f,z},4,.004f,18.4f,
                 strip%2 ? Color{118,170,110,255} : Color{126,177,116,255});
    for(int row=0;row<3;++row)
        DrawCube({x-17.3f-row*.35f,.12f+row*.16f,z},.44f,.25f+row*.30f,15,tint(paving,-.15f));
    for(float side : {-1.f,1.f}) {
        DrawCube({x+side*11.97f,.044f,z},.07f,.005f,18.35f,cream);
        DrawCube({x,.044f,z+side*9.16f},24,.005f,.07f,cream);
        DrawCube({x+side*8.1f,.044f,z},.055f,.005f,18.3f,cream);
        DrawCube({x+side*15.0f,.054f,z+side*11.8f},2.0f,.06f,1.5f,paving);
        DrawLine3D({x+side*10.9f,1.03f,z-1.5f},{x+side*10.9f,1.03f,z+1.5f},cream);
        for(float edge : {-1.f,1.f})
            tube({x+side*10.9f,.04f,z+edge*1.5f},{x+side*10.9f,1.58f,z+edge*1.5f},.04f,cream);
    }
    DrawCube({x,.044f,z},.055f,.005f,18.3f,cream);
    DrawCube({-5.55f,.034f,z},2.35f,.055f,2.3f,paving);
    groundName(-7.9f,.058f,z,"ZIJING FIELD",.008f,dark);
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
        const Vector2 p=trackPoint(15.95f-.54f*i,12.25f-.54f*i,2.75f-.54f*i,int(travel));
        const Vector2 q=trackPoint(15.95f-.54f*i,12.25f-.54f*i,2.75f-.54f*i,int(travel)+1);
        const float f=travel-std::floor(travel);
        Rider runner{x+p.x+(q.x-p.x)*f,z+p.y+(q.y-p.y)*f};
        runner.personality=Personality::WalkGroup;
        runner.junctionMotion=JunctionMotion::Turning;
        runner.heading=std::atan2(q.x-p.x,q.y-p.y)*57.29578f;
        runner.wheel=time*5;
        actor(runner,0,time,false,0,1,false,.05f);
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
            tube({6.8f+i*2.88f,.05f,ez},{6.8f+i*2.88f,1.0f,ez},.045f,jade);
        DrawLine3D({6.8f,.92f,ez},{32.72f,.92f,ez},jade);
        DrawLine3D({6.8f,.45f,ez},{32.72f,.45f,ez},jade);
    }
    for (float half : {-1.f,1.f}) {
        const float open = z + 1.35f * half;
        const float corner = z + 10.85f * half;
        for (int i = 0; i < 4; ++i) {
            const float pz = open + (corner - open) * i / 3;
            tube({6.8f,.04f,pz},{6.8f,1.0f,pz},.045f,jade);
        }
        for (float y : {.45f,.92f}) DrawLine3D({6.8f,y,open},{6.8f,y,corner},jade);
    }
    DrawCube({5.73f,.046f,z},1.75f,.06f,2.2f,paving);
    groundName(5.85f,.082f,z,"COURTS",.006f,dark);
    for(float side : {-1.f,1.f}) {
        DrawCube({6.02f,.37f,z+4.2f*side},.55f,.16f,1.52f,brick);
        plantedTree(6.1f,z+8.2f*side,31+int(side),1);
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
        for (int i=0;i<2;++i) {
            const int seed=block*127+i*37+int(center)*7+(side>0?31:0);
            const float offset = (i == 0 ? -1.7f : 1.5f) + .10f * (seed % 9);
            plantedTree(side*(6.17f+.09f*(seed%4)),z+center+offset,seed,seed%7==0?1:0,true,1.95f);
        }
        softShape({side*5.65f,.24f,z+center},{.37f,.29f,bedLength*.40f},
                  tint(jade,.24f),true,true);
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
    const auto roofPoint = [z](float angle, float radius) {
        return Vector3{3.f+radius*std::cos(angle),3.58f,z+radius*std::sin(angle)};
    };
    DrawCube({8.15f,.031f,z},8.95f,.06f,16.f,paving);
    DrawCube({5.05f,.063f,z},3.45f,.022f,3.4f,tint(paving,.19f));
    for (int i=0;i<panels;++i) {
        const float a = (i - (panels - 1) / 2.f) * panelAngle;
        const float start = a - panelAngle / 2, end = a + panelAngle / 2;
        const Vector3 innerStart = roofPoint(start,10.61f), innerEnd = roofPoint(end,10.61f);
        const Vector3 outerStart = roofPoint(start,14.56f), outerEnd = roofPoint(end,14.56f);
        DrawTriangle3D(innerStart,innerEnd,outerEnd,tint(wall,.20f));
        DrawTriangle3D(innerStart,outerEnd,outerStart,tint(wall,.20f));
        rlPushMatrix();
        rlTranslatef(3.0f+10.7f*std::cos(a),0,z+10.7f*std::sin(a));
        rlRotatef(-a*57.29578f,0,1,0);
        DrawCube({1.80f,1.73f,0},3.60f,3.46f,1.24f,wall);
        for (int floor=0;floor<3;++floor)
            DrawCube({-.035f,.77f+floor*1.02f,0},.10f,.54f,.74f,glass);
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
    groundName(5.82f,.074f,z,"C BUILDING",.008f,dark);
}

void canteenSign(float y, float z) {
    // Stylized strokes for 紫荆园, built in world space to avoid a font dependency.
    const auto stroke = [y,z](int character, float x, float v, float endX, float endV) {
        const float left = (1-character)*1.12f + .44f;
        constexpr Color gold{255,215,107,255};
        tube({left-.88f*x,y+.62f*v,z+.54f*v},
             {left-.88f*endX,y+.62f*endV,z+.54f*endV},.033f,gold);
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

void lunchCanteen(float z) {
    const float front = z + 2.25f;
    constexpr Color wall{198,196,186,255};
    DrawCube({0,.033f,z+1},23,.062f,10.f,paving);
    // Sweep each façade and roof from the same curve so all bays share the same seams.
    const auto surface = [](Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color color) {
        DrawTriangle3D(a,b,c,color);
        DrawTriangle3D(a,c,d,color);
        DrawTriangle3D(c,b,a,color);
        DrawTriangle3D(d,c,a,color);
    };
    for (int side : {-1,1}) {
        const auto point = [&](float x, float y, float depth) {
            const float shoulder = x - 6.15f;
            return Vector3{side*x,y,front - 1.18f + .073f*shoulder*shoulder + depth};
        };
        constexpr int bays = 13;
        for (int bay = 0; bay < bays; ++bay) {
            constexpr float inner = 2.70f, bayWidth = .68f, height = 5.21f, depth = 6.35f;
            const float left = inner+bay*bayWidth, right = left+bayWidth;
            surface(point(left,height,-.22f),point(right,height,-.22f),
                    point(right,height,depth),point(left,height,depth),tint(wall,.19f));
            surface(point(left,0,depth),point(right,0,depth),
                    point(right,height,depth),point(left,height,depth),wall);
            if (bay==0 || bay+1==bays) {
                const float end = bay==0 ? left : right;
                surface(point(end,0,0),point(end,0,depth),point(end,height,depth),point(end,height,0),wall);
            }
            for (int floor = 0; floor < 4; ++floor) {
                const float sill = .35f + floor*1.23f, head = sill+.89f;
                surface(point(left,sill,0),point(right,sill,0),point(right,head,0),
                        point(left,head,0),tint(glass,bay%3==0 ? .08f : -.08f));
                surface(point(left,head,-.17f),point(right,head,-.17f),
                        point(right,head+.34f,-.17f),point(left,head+.34f,-.17f),cream);
                surface(point(left,head,-.17f),point(right,head,-.17f),
                        point(right,head,0),point(left,head,0),tint(wall,-.13f));
                surface(point(left,sill,-.025f),point(left+.044f,sill,-.025f),
                        point(left+.044f,head,-.025f),point(left,head,-.025f),tint(glass,.45f));
            }
            surface(point(left,0,0),point(right,0,0),point(right,.37f,0),point(left,.37f,0),wall);
        }
        DrawCube({side*2.35f,1.03f,front-.97f},.22f,2.05f,.22f,cream);
        for (int bike = 0; bike < 3; ++bike) {
            rlPushMatrix();
            rlTranslatef(side*(4.50f+bike*.91f),.064f,z+.35f);
            rlRotatef(side*30,0,1,0);
            commuter(0,bike%2 ? violet : jade,false);
            rlPopMatrix();
        }
    }
    DrawCube({0,2.94f,front+3.32f},5.78f,5.88f,6.64f,wall);
    DrawCube({0,5.90f,front+3.18f},5.95f,.18f,7.01f,cream);
    DrawCube({0,3.1f,front-.085f},5.45f,4.55f,.16f,tint(glass,-.19f));
    for (float x : {-2.15f,-1.1f,0.f,1.1f,2.15f})
        DrawCube({x,3.02f,front-.18f},.075f,4.26f,.095f,cream);
    for (float y : {2.16f,3.43f,4.63f})
        DrawCube({0,y,front-.16f},5.49f,.115f,.17f,cream);
    DrawCube({0,.95f,front-.224f},3.1f,1.8f,.12f,tint(glass,-.30f));
    DrawCube({0,2.12f,front-.68f},5.40f,.25f,1.63f,cream);
    const Vector3 signBottomLeft{-2.05f,2.30f,front-1.24f}, signBottomRight{2.05f,2.30f,front-1.24f};
    const Vector3 signTopLeft{-2.05f,3.14f,front-.51f}, signTopRight{2.05f,3.14f,front-.51f};
    surface(signBottomLeft,signBottomRight,signTopRight,signTopLeft,tint(dark,-.24f));
    canteenSign(2.38f,front-1.21f);
    groundName(0,.075f,z-1.1f,"ZIJING CANTEEN",.025f,dark);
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

void crossingVehicle(const Rider& rider,float z) {
    const bool shuttle=rider.vehicle==Vehicle::Shuttle;
    const float length = vehicleLength(rider.vehicle);
    const float height=shuttle ? 1.86f : 1.25f;
    contactShadow(rider.x,z,length*.65f,1.01f);
    rlPushMatrix();
    rlTranslatef(rider.x,0,z);
    rlRotatef(rider.heading,0,1,0);
    const Color body=shuttle ? violet : Color{208,134,117,255};
    DrawCube({0,.54f,0},vehicleWidth,.68f,length,body);
    DrawCube({0,height*.65f,shuttle ? 0.f : -.12f},1.44f,height*.59f,length*(shuttle?.94f:.57f),body);
    for(float side : {-1.f,1.f}) {
        for(int window=0;window<(shuttle ? 5 : 2);++window)
            DrawCube({side*.728f,height*.74f,(window-(shuttle ? 2.f : .5f))*.87f},.038f,.45f,.70f,glass);
        for(float end : {-1.f,1.f})
            tube({side*.68f,.28f,end*length*.31f},{side*.81f,.28f,end*length*.31f},.255f,dark);
        DrawCube({side*.50f,.50f,length*.503f},.21f,.16f,.03f,cream);
    }
    DrawCube({0,height*.71f,length*(shuttle?.474f:.249f)},1.25f,.40f,.05f,glass);
    if (shuttle) groundName(0,height*.945f+.006f,0,"TSINGHUA",.014f,cream);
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

void canteenDistrict(float z, float time) {
    lunchCanteen(z);
    for (float side : {-1.f,1.f}) {
        DrawCube({side*12.7f,.031f,z+.6f},9.5f,.056f,15.2f,paving);
        DrawCube({side*10.8f,.038f,z-7.0f},5.6f,.064f,14.4f,paving);
        DrawCube({side*12.15f,.12f,z+3.0f},1.1f,.23f,5.3f,tint(grass,-.13f));
        rlPushMatrix();
        rlTranslatef(side*6.3f,0,0);
        DrawModel(dormModels[side > 0 ? 1 : 0][3],{0,0,z + 4},1,WHITE);
        rlTranslatef(side*6.0f,0,0);
        DrawModel(dormModels[side > 0 ? 1 : 0][7],{0,0,z-9.f},1,WHITE);
        rlPopMatrix();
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

void roadSection(float z, int block, Zone zone, float time, bool algebra = false, bool lunch = false) {
    const bool teaching = landmarkAt(LandmarkId::TeachingSix, block);
    const bool courts = landmarkAt(LandmarkId::Sports, block);
    const bool field = landmarkAt(LandmarkId::ZijingField, block);
    const float roadLength = lunch && block == 14 ? 7.2f : 24.f;
    DrawCube({0,-.10f,z+roadLength/2},2*campusRoadHalfWidth,.20f,roadLength,road);
    for (float side : {-1.0f, 1.0f}) {
        DrawCube({side*4.25f,.001f,z+roadLength/2},1.9f,.09f,roadLength,paving);
        if (lunch && block == 14) continue;
        if (teaching && side == teachingSide) {
            const float before = teachingEntranceOffset - 1.7f;
            const float after = teachingEntranceOffset + 1.7f;
            DrawCube({side*3.36f,.048f,z+before/2},.13f,.10f,before,tint(cream,-.16f));
            DrawCube({side*3.36f,.048f,z+(24+after)/2},.13f,.10f,24-after,tint(cream,-.16f));
        } else DrawCube({side * 3.36f, 0.048f, z + 12}, 0.13f, 0.10f, 24, tint(cream, -0.16f));
        for (int square = 0; square < 12; ++square) {
            DrawCube({side * 4.31f, 0.049f, z + 1 + 2 * square},
                     1.71f, 0.011f, 0.025f, tint(paving, -0.12f));
        }
        const float buildingZ = z + (side < 0 ? 9 : 11);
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
                for (int tree = 0; tree < 3; ++tree) {
                    const float along = z+3.f+tree*8.f;
                    plantedTree(side*6.18f,along,block*31+tree*27+int(side),0,true,1.8f,2.75f);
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
        zijingField(z+11,time);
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
        canteenDistrict(z+12,time);
    }
    if (teaching) teachingSix(z+teachingEntranceOffset,time);
    if (landmarkAt(LandmarkId::Auditorium,block)) auditorium(z+12);
    if (landmarkAt(LandmarkId::SecondGate,block)) secondGate(z+14);
    if (zone != Zone::Intersection && !(lunch && block == 14)) {
        for (int dash = 0; dash < 8; ++dash) {
            DrawCube({0, 0.004f, z + 1.5f + dash * 3.0f},
                     0.12f, 0.009f, 1.35f, cream);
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
bool visibleWithCamera(const Simulation& s, const Rider& rider, Camera3D camera) {
    if (!rider.active) return false;
    const float gap = rider.z - s.player.z;
    if (gap < -28 || gap > 36) return false;
    if (rider.vehicle != Vehicle::None) {
        const float heading = rider.heading * tau / 360;
        const float halfLength = vehicleLength(rider.vehicle) / 2;
        const float halfWidth = vehicleWidth / 2;
        float left = float(GetScreenWidth()), right = 0;
        float top = float(GetScreenHeight()), bottom = 0;
        for (float along : {-halfLength,halfLength})
            for (float across : {-halfWidth,halfWidth})
                for (float height : {0.f,1.9f}) {
                    const Vector2 p = GetWorldToScreen({
                        rider.x + along * std::sin(heading) + across * std::cos(heading), height,
                        gap + along * std::cos(heading) - across * std::sin(heading)}, camera);
                    left = std::min(left,p.x); right = std::max(right,p.x);
                    top = std::min(top,p.y); bottom = std::max(bottom,p.y);
                }
        return left < GetScreenWidth() && right > 0 && top < GetScreenHeight() && bottom > 0;
    }
    const Vector2 screen = GetWorldToScreen({rider.x, 0.85f, gap}, camera);
    const Vector2 edge = GetWorldToScreen({rider.x, 0.85f, gap + 1.05f}, camera);
    const float margin = std::max(32.0f, std::hypot(screen.x - edge.x, screen.y - edge.y) * 1.65f);
    return screen.x >= -margin && screen.x <= GetScreenWidth() + margin &&
           screen.y >= -margin && screen.y <= GetScreenHeight() + margin;
}
}

bool Renderer::trafficVisible(const Simulation& s, const Rider& rider, float perspective) const {
    return visibleWithCamera(s, rider, streetCamera(s.cameraX(), perspective));
}

Camera3D Renderer::comparisonCamera(float cameraX, float elevation, float perspective) const {
    return streetCamera(cameraX, perspective, elevation);
}

void Renderer::drawTrafficGuide(float x, float y, float time, bool vehicles) const {
    if (!guideTarget.id) return;
    constexpr Personality types[]{Personality::Delivery, Personality::Racer, Personality::Distracted,
                                  Personality::Leisure, Personality::Controller};
    BeginTextureMode(guideTarget);
    ClearBackground({0,0,0,0});
    BeginMode3D({{0,4,7},{0,.85f,0},{0,1,0},2.6f,CAMERA_ORTHOGRAPHIC});
    if (vehicles) {
        Rider shuttle{-3.5f,0};
        shuttle.vehicle = Vehicle::Shuttle;
        shuttle.heading = 67;
        crossingVehicle(shuttle,0);
        Rider car{3.5f,0};
        car.vehicle = Vehicle::Car;
        car.heading = 67;
        crossingVehicle(car,0);
    }
    for (int i = 0; !vehicles && i < 5; ++i) {
        Rider rider{(i - 2) * 2.80f,0};
        rider.personality = types[i];
        rider.state = TrafficState::Waiting;
        rider.junctionMotion = JunctionMotion::Turning;
        rider.heading = -46;
        rider.wheel = time * 4;
        if (i == 0) {
            const float pass = std::fmod(time*.53f,1.f);
            Rider slow{rider.x-.53f,0};
            slow.personality = Personality::Leisure;
            slow.heading = -13.f;
            slow.junctionMotion = JunctionMotion::Turning;
            slow.wheel = time*2.f;
            actor(slow,0,time,false);
            rider.x += .29f+.46f*std::sin(pass*tau/2);
            rider.z = -1.f+2.f*pass;
            rider.heading = -13.f;
            rider.deliveryBurst = .45f;
            for (int puff = 0; puff < 3; ++puff)
                rider.dust[puff] = {rider.x+.07f*puff,rider.z-.62f-.26f*puff,
                                    deliveryDustSeconds*(.85f-.20f*puff)};
            deliveryEffects(rider,0,time);
        }
        actor(rider,0,time,false);
    }
    EndMode3D();
    EndTextureMode();
    DrawTextureRec(guideTarget.texture,{0,0,560,-104},{x,y},WHITE);
}

void Renderer::drawBumpGuide(float x, float y, float time) const {
    if (!guideTarget.id) return;
    BeginTextureMode(guideTarget);
    ClearBackground({0,0,0,0});
    BeginMode3D({{0,4.4f,7},{0,.55f,0},{0,1,0},2.8f,CAMERA_ORTHOGRAPHIC});
    const float phase = std::fmod(time*.85f,1.f);
    for (int side : {-1,1}) {
        rlPushMatrix();
        rlTranslatef(side*3.75f,0,0);
        rlScalef(.55f,1.f,1.f);
        lunchSpeedBump(0);
        rlPopMatrix();
        Rider mochi{side*3.75f,-.95f+phase*1.9f};
        mochi.wheel = phase*6.4f;
        const float flight = std::max(0.f,std::sin(std::clamp((phase-.50f)/.45f,0.f,1.f)*tau/2));
        actor(mochi,0,time,true,0,1,false,flight*(side<0 ? .08f : .71f));
    }
    EndMode3D();
    EndTextureMode();
    DrawTextureRec(guideTarget.texture,{0,0,560,-104},{x,y},WHITE);
}

void Renderer::drawDestination(RideMode mode, Rectangle box, bool locked) const {
    const auto& target = destinations[mode == RideMode::Lunch ? 1 : 0];
    if (target.id) DrawTexturePro(target.texture,{0,0,360,-180},box,{0,0},0,
                                  locked ? Color{177,176,193,255} : WHITE);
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

void Renderer::prepareCampus() const {
    if (dormsPrepared) return;
    for (int side = 0; side < 2; ++side) {
        for (int variant = 0; variant < 12; ++variant)
            dormModels[side][variant] = compileDorm(side == 0 ? -1 : 1, variant);
    }
    sliceTarget = LoadRenderTexture(1280, 720);
    SetTextureFilter(sliceTarget.texture, TEXTURE_FILTER_BILINEAR);
    guideTarget = LoadRenderTexture(560, 104);
    for (int i = 0; i < 2; ++i) {
        destinations[i] = LoadRenderTexture(360,180);
        SetTextureFilter(destinations[i].texture,TEXTURE_FILTER_BILINEAR);
        BeginTextureMode(destinations[i]);
        ClearBackground(i == 0 ? Color{238,224,249,255} : Color{205,239,219,255});
        const Camera3D camera = i == 0
            ? Camera3D{{9,19,22},{-13,1.5f,0},{0,1,0},21.f,CAMERA_ORTHOGRAPHIC}
            : Camera3D{{13,14,-19},{0,2.1f,4},{0,1,0},12.5f,CAMERA_ORTHOGRAPHIC};
        BeginMode3D(camera);
        if (i == 0) teachingSix(0,0);
        else lunchCanteen(0);
        EndMode3D();
        EndTextureMode();
    }
    dormsPrepared = true;
}

void Renderer::releaseCampus() const {
    if (!dormsPrepared) return;
    for (auto& side : dormModels)
        for (Model& model : side) UnloadModel(model);
    if (sliceTarget.id != 0) {
        UnloadRenderTexture(sliceTarget);
        sliceTarget = {};
    }
    if (guideTarget.id != 0) {
        UnloadRenderTexture(guideTarget);
        guideTarget = {};
    }
    for (auto& destination : destinations) {
        if (destination.id) UnloadRenderTexture(destination);
        destination = {};
    }
    dormsPrepared = false;
}

void Renderer::draw3D(const Simulation& s, float cameraX, float time, float perspective,
                      const CollisionAnimation& collision, float arrival, const Camera3D* comparison,
                      bool showRiders) const {
    // Keep scenery at gameplay resolution on Retina. The HUD is drawn afterwards.
    const bool useSliceTarget = (s.mode() == RideMode::Class || s.mode() == RideMode::Lunch) && sliceTarget.id != 0 &&
        GetScreenWidth() == 1280 && GetScreenHeight() == 720 &&
        (GetRenderWidth() > 1280 || GetRenderHeight() > 720);
    if (useSliceTarget) BeginTextureMode(sliceTarget);
    ClearBackground({183, 220, 231, 255});
    const bool classArrival = s.mode() == RideMode::Class && arrival >= 0;
    const float panTime = std::clamp(arrival / 1.3f,0.f,1.f);
    const float pan = panTime * panTime * (3 - 2 * panTime);
    Camera3D camera = comparison ? *comparison : streetCamera(cameraX,perspective,classArrival ? 65-10*pan : 65);
    if (s.mode() == RideMode::Lunch && arrival >= 0 && !comparison) {
        camera = streetCamera(cameraX,perspective,65.f - 13.f*pan);
        camera.target.z += 2.15f*pan;
        camera.position.z += .85f*pan;
    }
    if (classArrival && !comparison) {
        camera.target.x -= 5.9f * pan;
        camera.position.x -= 3.1f * pan;
    }
    if (!comparison && collision.event.serial && collision.elapsed < .32f) {
        const float strength = (1 - collision.elapsed/.32f) * .28f;
        camera.position.x += std::sin(collision.elapsed*75.f)*strength;
        camera.target.z += std::cos(collision.elapsed*58.f)*strength;
    }
    // The elevated camera never needs a near plane at ground-detail scale.
    rlSetClipPlanes(0.75, 160);
    BeginMode3D(camera);
    DrawPlane({0, -0.015f, comparison ? 42.0f : 5.0f}, {104, comparison ? 132.0f : 96.0f}, grass);
    const int current = static_cast<int>(std::floor(s.player.z / 24));
    for (int block = current - 1; block <= current + (comparison ? 4 : 1); ++block) {
        if (s.mode() == RideMode::Lunch && block >= static_cast<int>(lunchBlocks.size())) break;
        const float start = block * 24.0f - s.player.z;
        if (start > (comparison ? 96 : 21) || start + 24 < -11) continue;
        const int id = worldBlock(s.mode(), block);
        roadSection(start, id, zoneAt(s.mode(), block), time, s.mode() == RideMode::Class, s.mode() == RideMode::Lunch);
        if (s.mode() == RideMode::Lunch && id == 6)
            drawJunction({JunctionLayout::Residential,6,12.f,"Campus Crossing"},
                         lunchEarlyCrossing-s.player.z,s.junctionSignal(lunchEarlyCrossing),lunchFirstArm,true);
        if (s.mode() == RideMode::Lunch && id == 2)
            drawJunction({JunctionLayout::Residential,2,4.f,"Residence Crossing"},
                         lunchSecondCrossing-s.player.z,s.junctionSignal(lunchSecondCrossing),lunchSecondArm,true);
        if (s.mode() == RideMode::Lunch && id == 1)
            drawJunction({JunctionLayout::Residential,1,13.f,"Zijing Canteen Junction"},
                         lunchJunction-s.player.z,s.junctionSignal(lunchJunction),0,true);
        for (const Junction& junction : campusJunctions) {
            if (junction.block != id) continue;
            const float location = block * campusBlockMetres + junction.centre;
            drawJunction(junction, location - s.player.z, s.junctionSignal(location));
        }
    }
    if (s.mode() == RideMode::Lunch) {
        if (std::abs(lunchBikeBay[1]-s.player.z) < 25.f) roadsideBicycleBay(s.player.z);
        for (float bump : lunchBumps)
            if (std::abs(bump-s.player.z)<22) lunchSpeedBump(bump-s.player.z);
    }
    const float finish = s.definition().metres - s.player.z;
    if (s.mode() != RideMode::Endless && finish >= -2 && finish < 19 &&
        s.definition().destination != Zone::Gate && s.mode() != RideMode::Class && s.mode() != RideMode::Lunch) {
        DrawCube({4.45f, 0.07f, finish}, 2.18f, 0.043f, 4.25f, tint(paving, 0.36f));
        DrawCube({5.35f, 0.91f, finish - 1.2f}, 0.29f, 1.8f, 0.28f, jade);
        DrawCube({5.35f, 1.74f, finish - 1.2f}, 0.34f, 0.43f, 1.10f, jade);
    }
    for (int i = 0; showRiders && i < s.trafficCount(); ++i) {
        const Rider& rider = s.traffic[i];
        const float gap = rider.z - s.player.z;
        if (!visibleWithCamera(s, rider, camera)) continue;
        const bool involved = collision.event.rider == i && rider.reaction > 0 && !collision.finished();
        if (rider.vehicle != Vehicle::None) {
            crossingVehicle(rider,gap);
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
        if (rider.state == TrafficState::Braking || rider.state == TrafficState::Following)
            DrawSphere({rider.x, 0.59f, gap - rider.direction * 0.61f}, 0.085f, brick);
        if (rider.state == TrafficState::Drifting && std::abs(rider.x - rider.homeX) < 0.46f)
            DrawSphere({rider.x, 1.66f, gap}, 0.08f, sun);
        if (rider.personality == Personality::Racer && gap > 1.2f && gap < 11.f) {
            for (float x : {rider.x - .25f,rider.x - .08f}) {
                tube({x,1.78f,gap-.12f},{x-.07f,2.05f,gap+.02f},.037f,sun);
                DrawSphereEx({x,1.68f,gap-.16f},.046f,4,6,sun);
            }
        }
        if (rider.personality == Personality::Pedestrian && rider.age < 2.5f) {
            DrawCube({rider.x, 1.07f + 0.045f * std::sin(time * 6), gap}, 0.14f, 0.21f, 0.14f, sun);
        }
    }
    if (arrival >= 0.0f && s.mode() == RideMode::Lunch) {
        const float roll = std::clamp(arrival/.65f,0.f,1.f);
        const float walk = std::clamp((arrival-.70f)/1.9f,0.f,1.f);
        Rider mochi=s.player;
        mochi.x += (lunchParkingX-mochi.x)*roll;
        mochi.z += finish*roll + .28f*roll;
        mochi.junctionMotion = JunctionMotion::Turning;
        mochi.heading = -80*roll;
        mochi.wheel += std::abs(mochi.x-s.player.x)/.32f;
        if (roll < 1) actor(mochi,s.player.z,time,true);
        else {
            rlPushMatrix();
            rlTranslatef(lunchParkingX,.065f,finish+.28f);
            rlRotatef(-80,0,1,0);
            commuter(0,violet,false,Personality::Leisure,true);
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
        const float parkZ = classArrival ? (entranceZ - .90f) * easedRoll + .39f * std::sin(roll * tau / 2)
                                        : (1 - (1 - roll) * (1 - roll)) * 0.9f;
        if (arrival < 0.65f) {
            Rider rider = s.player;
            rider.x = parkX;
            rider.z += parkZ;
            rider.wheel += std::hypot(parkX - s.player.x,parkZ) / 0.32f;
            if (classArrival) {
                rider.junctionMotion = JunctionMotion::Turning;
                rider.heading = -90 * std::min(1.f,roll * 2);
                rider.lean *= 1 - roll;
            }
            actor(rider, s.player.z, time, true,0,1,false,
                  classArrival ? .046f * easedRoll : 0);
        } else {
            rlPushMatrix();
            rlTranslatef(parkX,classArrival ? .046f : 0,parkZ);
            if (classArrival) rlRotatef(-90,0,1,0);
            rlRotatef(13, 0, 0, 1);
            commuter(0, violet, false, Personality::Leisure, true);
            rlPopMatrix();
            Rider student{parkX + walk * (classArrival ? teachingEntranceX - teachingDropOffX : photo ? 0.8f : 3.15f),
                          s.player.z + parkZ + walk * (classArrival ? .90f : .50f)};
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
        const float wobble = collision.event.kind == ImpactKind::Oncoming ? 1.32f :
                             collision.event.kind == ImpactKind::Walker ? 0.69f : 1.0f;
        Rider playerPose=s.player;
        playerPose.lean+=s.bumpLean();
        actor(playerPose,s.player.z,time,true,collision.reaction()*wobble*1.46f,collision.event.direction,
              collision.event.final,s.bumpLift());
    }
    if (collision.event.serial && collision.elapsed < (collision.event.final ? 2.0f : 0.55f)) {
        for (int i = 0; i < 5; ++i) {
            const float phase = i * tau / 5 + collision.elapsed * 5;
            const float r = 0.38f + std::min(0.5f, collision.elapsed);
            const Vector3 at{s.player.x + std::cos(phase) * r, 1.17f + std::sin(phase * 2) * 0.17f,
                             std::sin(phase) * r};
            DrawLine3D({at.x - 0.12f, at.y, at.z}, {at.x + 0.12f, at.y, at.z}, sun);
            DrawLine3D({at.x, at.y, at.z - 0.12f}, {at.x, at.y, at.z + 0.12f}, sun);
        }
    }
    EndMode3D();

    const auto cue = [&](Vector3 at, const char* label, Color tone, int size) {
        const Vector2 screen = GetWorldToScreen(at, camera);
        const int wide = MeasureText(label, size);
        DrawRectangleRounded({screen.x - wide / 2.0f - 5, screen.y - 3, static_cast<float>(wide + 10),
                              static_cast<float>(size + 6)}, 0.55f, 6, Fade(cream, 0.88f));
        DrawText(label, static_cast<int>(screen.x) - wide / 2, static_cast<int>(screen.y), size, tone);
    };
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
    if (collision.event.serial && collision.elapsed < 0.49f)
        cue({s.player.x, 2.05f + collision.elapsed, -0.46f},
            collision.event.kind == ImpactKind::MotorVehicle ? "CRASH!" :
            collision.event.kind == ImpactKind::Walker ? "OUCH!" : "BONK!", brick, 43);
    else if (s.bumpSurprised())
        cue({s.player.x+.65f,2.05f,.1f},"!!!",dark,23);
    if (arrival > 1.14f && arrival < 2.9f)
        cue({classArrival ? teachingEntranceX + 1.2f : s.player.x + (s.mode() == RideMode::Crossing ? 1.12f : 3.75f),
             2.45f, classArrival ? finish + 2.1f : 1.35f},
            s.mode() == RideMode::Crossing ? "CLICK!" :
            s.mode() == RideMode::Lunch ? "LUNCH SECURED!" :
            s.mode() == RideMode::Dinner ? "PHEW!" : "I MEANT TO DO THAT!", jade, 21);

    if (useSliceTarget) {
        EndTextureMode();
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

void Renderer::drawHud(const Simulation& s, const CollisionAnimation& collision, RecordUpdate records,
                       bool saveFailed, float arrival, float resultTime, bool showResults, int selected) const {
    constexpr Color paper{252, 240, 218, 246};
    const int width = GetScreenWidth();
    const bool endless = s.mode() == RideMode::Endless;
    const Zone zone = zoneAt(s.mode(), static_cast<int>(s.player.z / 24));
    if (collision.elapsed < 0.24f) {
        DrawRectangleLinesEx({3, 3, static_cast<float>(width - 6),
                              static_cast<float>(GetScreenHeight() - 6)}, 5, Fade(brick, 0.83f));
    }
    arcadePanel({22, 21, 302, 95}, paper);
    DrawText(s.definition().title, 37, 33, 22, dark);
    DrawText(zoneName(endless ? zone : s.definition().destination), 37, 61, 16, dark);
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
        for (int dy : {-2,0,2}) DrawText(timer,timerX+dx,25+dy,timerSize,arcadeInk);
    DrawText(timer,timerX,25,timerSize,urgent ? arcadeGold : arcadePaper);

    arcadePanel({static_cast<float>(width - 193), 21, 171, 95},paper);
    const float speed = arrival >= 0 && s.result() == RouteResult::Arrived
        ? s.player.speed * std::max(0.0f, 1 - arrival / 0.65f) : s.player.speed;
    const Vector2 gauge{float(width-154),58};
    DrawRing(gauge,18,23,155,385,20,Fade(arcadeInk,.16f));
    const float speedArc = 230 * std::clamp(speed * .10f,0.f,1.f);
    if (speedArc > 0) DrawRing(gauge,18,23,155,155+speedArc,20,jade);
    const float angle = (155 + speedArc) * tau / 360;
    DrawLineEx(gauge,{gauge.x+15*std::cos(angle),gauge.y+15*std::sin(angle)},2,arcadeViolet);
    DrawText(TextFormat("%02d km/h", static_cast<int>(std::round(speed * 3.6f))),
             width - 120, 48, 17, dark);
    constexpr Color heart{201,75,103,255};
    for (int i = 0; i < 3; ++i) {
        const int live = 3 - s.collisions() + (collision.elapsed < .58f ? 1 : 0);
        pixelHeart(width - 158 + i * 39, 87, 3, i < live ? heart : tint(road,.14f), i >= live);
    }
    if (collision.event.serial && collision.elapsed < .58f) {
        const bool broke = collision.elapsed > .13f;
        const float t = std::clamp((collision.elapsed - .13f) / .45f,0.f,1.f);
        const int scale = 9 - int(6 * t);
        const float move = t * t;
        const int center = width / 2;
        const int slot = width - 158 + (3 - s.collisions()) * 39;
        const int x = int((center - scale * 3.5f)*(1-move) + slot*move);
        const int y = int(GetScreenHeight()*.37f*(1-move) + 87*move);
        pixelHeart(x,y,scale,Fade(heart,1-.45f*t),broke,int(17*std::sin(t*tau/2)));
    }
    if (s.mode() == RideMode::Class || s.mode() == RideMode::Lunch) {
        arcadePanel({22, 133, 213, 63}, arcadeViolet);
        DrawText("SCORE",35,150,14,arcadeGold);
        arcadeWord(TextFormat("%06d", s.score().points), 35, 166, 24, WHITE);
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
        if (combo > 1) arcadeWord(TextFormat("x%d", combo),151,149,shout ? 27 : 22,arcadeGold);
        if (shout) {
            const char* label = event == "CLOSE CALL!" ? "CLOSE CALL!" :
                                milestone ? TextFormat("COMBO x%d!",combo) :
                                event == "NICE PASS!" ? "NICE OVERTAKE!" : s.score().feedback;
            const float t = (1.55f - s.score().pulse) / .45f;
            const float bounce = 1 + .11f * std::sin(t*tau);
            const Vector2 center{173,245-13*t};
            const float radius = 108 * bounce;
            for (int i = 0; i < 24; ++i) {
                const float a = -i*tau/24, b = -(i+1)*tau/24;
                const float r = i%2 ? .83f : 1;
                const float q = i%2 ? 1 : .83f;
                DrawTriangle(center,{center.x+radius*r*std::cos(a),center.y+35*r*std::sin(a)},
                             {center.x+radius*q*std::cos(b),center.y+35*q*std::sin(b)},arcadeGold);
            }
            const int size = int(23*bounce);
            arcadeWord(label,int(center.x-MeasureText(label,size)/2),int(center.y-size/2),size);
            for (int i = 0; i < 6; ++i) {
                const float a = i*tau/6;
                DrawPoly({center.x+(radius+15*t)*std::cos(a),center.y+(35+14*t)*std::sin(a)},
                         4,4,45,Fade(arcadeGold,1-t));
            }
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
            DrawRectangleRounded({(width-labelWidth)*.5f-15,GetScreenHeight()-60.f,labelWidth+30.f,32},
                                 .35f,8,paper);
            DrawText(notice,(width-labelWidth)/2,GetScreenHeight()-53,17,arcadeInk);
        }
    }
    if (!showResults || s.result() == RouteResult::Riding || (collision.event.final && !collision.finished()) ||
        (s.result() == RouteResult::Arrived && arrival < 2.9f)) return;

    const int centerY = GetScreenHeight() / 2;
    const bool success = s.result() == RouteResult::Arrived;
    const float left = width / 2.f - 310;
    arcadePanel({left,centerY-222.f,620,350},success ? arcadeMint : Color{249,193,194,255});
    const char* title = success ? "MISSION COMPLETE!" : "MISSION FAILED";
    arcadeWord(title,(width-MeasureText(title,34))/2,centerY-197,34);
    const char* story = success ? s.definition().success : s.result() == RouteResult::Timeout
        ? "TIME'S UP!" : s.impact().kind == ImpactKind::MotorVehicle ? "VEHICLE CRASH!" : "THREE COLLISIONS!";
    DrawText(story,(width-MeasureText(story,19))/2,centerY-154,19,dark);
    const MissionResult score = s.missionResult();
    const int hearts = std::max(0,3-s.collisions());
    const char rank[]{score.grade(hearts,s.mode()),'\0'};
    const float rankMotion = std::clamp(resultTime / .29f,0.f,1.f);
    const int rankSize = 144 + int(18*std::sin(rankMotion*tau/2));
    const int rankX = int(left+129-MeasureText(rank,rankSize)/2);
    const int rankY = centerY-135;
    for (int depth : {12,8,4})
        DrawText(rank,rankX+depth,rankY+depth,rankSize,depth == 12 ? arcadeInk : arcadeViolet);
    DrawText(rank,rankX,rankY,rankSize,success ? arcadeGold : arcadePaper);
    const char* rankCaption = success && hearts == 3 ? "PERFECT RIDE" : "RANK";
    DrawText(rankCaption,int(left+129-MeasureText(rankCaption,16)/2),centerY+18,16,arcadeInk);
    const int detailX = int(left+258);
    DrawText("FINAL SCORE",detailX,centerY-120,16,arcadeInk);
    arcadeWord(TextFormat("%06d",score.total()),detailX,centerY-99,41);
    DrawText(TextFormat("TIME   %.2f s",s.elapsed()),detailX,centerY-46,17,dark);
    for (int i=0;i<3;++i) pixelHeart(detailX+164+i*27,centerY-47,3,i<hearts ? heart : Fade(arcadeInk,.24f));
    DrawText(TextFormat("Skill %d     Finish %d",score.skill,score.completion),detailX,centerY-13,16,arcadeInk);
    DrawText(TextFormat("Time bonus %d     Heart bonus %d",score.time,score.hearts),detailX,centerY+11,16,arcadeInk);
    if (saveFailed || (resultTime < 4.0f && records)) {
        const char* label = saveFailed ? "RECORD SAVE FAILED" : records.highScore ? "NEW RECORD" : "NEW BEST TIME";
        const int size = records.highScore && !saveFailed ? 18 : 15;
        const int x = (width-MeasureText(label,size))/2;
        if (records.highScore && !saveFailed) {
            const float pulse = .6f + .4f * std::sin(resultTime*6.f);
            DrawRectangleRounded({x-18.f,centerY+33.f,width-2.f*x+36.f,25},.28f,8,arcadeGold);
            for (float side : {-1.f,1.f}) {
                const Vector2 star{width*.5f+side*(width*.5f-x+27),centerY+45.f-3*pulse};
                DrawPoly(star,4,4+4*pulse,0,Fade(WHITE,pulse));
            }
        }
        DrawText(label,x,centerY+37,size,arcadeInk);
    }
    arcadeButton(resultButton(0),"RETRY",selected==0);
    arcadeButton(resultButton(1),"MENU",selected==1,UiIcon::Home);
    for (int i=0;i<2;++i) {
        const Rectangle button = resultButton(i);
        keycap({button.x + 10,button.y + 7,24,24},i==0 ? "R" : "M",13);
    }
}

void Renderer::drawTrafficCalls(const Simulation& simulation, float perspective, bool projected) const {
    if (simulation.mode() != RideMode::Lunch || simulation.result() != RouteResult::Riding) return;
    const Camera3D camera = streetCamera(simulation.cameraX(),perspective);
    const Projection projection{simulation.cameraX(),simulation.player.z};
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
                                           GetWorldToScreen({x,1.35f,relativeZ},camera);
        const float age = trafficCallSeconds - call.remaining;
        const float opacity = std::min(1.f,call.remaining/.35f);
        const int size = int((call.horn ? 51 : 36)*(.62f+.38f*ease(age/.14f)));
        const char* label = call.horn ? "HONK! HONK!" : "RING! RING!";
        const int width = MeasureText(label,size);
        const float y = std::clamp(anchor.y - 53.f - float(call.riderId%4)*32.f,13.f,645.f) +
                        std::cos(age*37.f+call.riderId%11)*5.f;
        const float left = std::clamp(anchor.x-width/2.f,24.f,float(GetScreenWidth()-width-24)) +
                           std::sin(age*46.f+call.riderId%11)*7.f;
        DrawLineEx({left+width*.5f,y+size*.75f},anchor,3.f,Fade(arcadeInk,opacity*.75f));
        DrawEllipse(int(left+width*.5f),int(y+size*.51f),width*.56f,size*.66f,Fade(arcadeInk,opacity));
        DrawEllipse(int(left+width*.5f),int(y+size*.45f),width*.54f,size*.59f,
                    Fade(call.horn ? arcadeGold : arcadeMint,opacity));
        DrawText(label,int(left),int(y),size,Fade(arcadeInk,opacity));
    }
}
