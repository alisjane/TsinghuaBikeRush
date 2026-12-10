#include "Renderer.h"
#include "rlgl.h"
#include <cmath>
#include <algorithm>
#include <vector>
namespace {
const Color road={151,163,181,255}, grass={183,209,128,255}, cream={246,233,215,255}, jade={75,154,140,255}, lime={179,209,107,255}, sun={240,239,160,255}, violet={166,161,216,255}, dark={72,88,109,255};
Color trafficColor(Personality type);

void tube(Vector3 a, Vector3 b, float radius, Color color) {
    DrawCylinderEx(a, b, radius, radius, 6, color);
}
struct Projection{float x,z;Vector2 p(float a,float b,float h=0)const{float d=std::max(1.f,b-z+6);float k=570/d;return {GetScreenWidth()*.5f-(a-x)*k,GetScreenHeight()*.34f+(3.5f-h)*k};}float scale(float b)const{return 570/std::max(1.f,b-z+6);}};
void quad(Vector2 a,Vector2 b,Vector2 c,Vector2 d,Color col){DrawTriangle(a,c,b,col);DrawTriangle(a,d,c,col);}
void sprite(const Projection&p,const Rider&r,Color c,bool rider){float k=p.scale(r.z);Vector2 a=p.p(r.x,r.z);DrawEllipse((int)a.x,(int)a.y,k*.43f,k*.16f,{74,106,142,65});Vector2 b=p.p(r.x,r.z-.55f,.32f),f=p.p(r.x,r.z+.55f,.32f);for(auto q:{b,f}){DrawEllipse(q.x,q.y,k*.10f,k*.32f,dark);DrawEllipse(q.x,q.y,k*.065f,k*.24f,cream);DrawLineEx(q,{q.x+std::cos(r.wheel)*k*.06f,q.y+std::sin(r.wheel)*k*.22f},2,dark);}Vector2 seat=p.p(r.x,r.z-.24f,.77f),handle=p.p(r.x,r.z+.43f,1);DrawLineEx(b,seat,k*.07f,c);DrawLineEx(seat,f,k*.07f,c);DrawLineEx(b,f,k*.07f,c);DrawLineEx(f,handle,k*.04f,dark);DrawRectangleRounded({handle.x-k*.17f,handle.y,k*.34f,k*.22f},.3f,6,{205,181,141,255});if(rider){for(int side:{-1,1}){Vector2 hip=p.p(r.x+side*.16f,r.z,.98f),foot=p.p(r.x+side*.16f,r.z+.12f*std::cos(r.wheel+side*1.57f),.36f+.12f*std::sin(r.wheel+side*1.57f));DrawLineEx(hip,foot,k*.1f,cream);}Vector2 m=p.p(r.x,r.z-.17f,1.16f);DrawEllipse(m.x,m.y,k*.34f,k*.39f,{174,174,208,255});DrawEllipse(m.x-k*.035f,m.y-k*.06f,k*.30f,k*.34f,cream);DrawRectangleRounded({m.x-k*.22f,m.y-k*.05f,k*.44f,k*.34f},.5f,8,c);}}
}
void Renderer::draw2D(const Simulation&s,float cx,float time)const{ClearBackground({183,220,231,255});int w=GetScreenWidth(),h=GetScreenHeight();DrawRectangle(0,h*.34f,w,h,grass);Projection p{cx,s.player.z};float near=s.player.z-1,far=s.player.z+80;
 // Extend the ground beyond the bottom edge and use Raylib's counterclockwise winding.
 float groundNear = s.player.z - 3.0f;
 quad(p.p(-3.3f,groundNear),p.p(3.3f,groundNear),p.p(3.3f,far),p.p(-3.3f,far),road);
 for(float x:{-3.95f,3.95f}){
   quad(p.p(x-.65f,groundNear),p.p(x+.65f,groundNear),p.p(x+.65f,far),p.p(x-.65f,far),{224,210,192,255});
 }
 float start=std::floor(s.player.z/40)*40;for(int j=1;j>=0;j--){float z=start+j*40;for(int k=5;k>=0;k--){float zz=z+8+k*2.1f;if(zz<near)continue;quad(p.p(-4.5f,zz),p.p(-4.5f,zz+2.1f),p.p(-4.5f,zz+2.1f,9),p.p(-4.5f,zz,9),cream);for(int f=0;f<5;f++){float y=1.3f+f*1.45f;quad(p.p(-4.45f,zz+.3f,y),p.p(-4.45f,zz+1.8f,y),p.p(-4.45f,zz+1.8f,y+1),p.p(-4.45f,zz+.3f,y+1),{130,164,190,255});}}for(int i=2;i>=0;i--){float zz=z+5+i*12;if(zz<near)continue;float x=i==1?-3.8f:4.8f,k=p.scale(zz),height=i==1?3.5f:i==2?1.8f:2.7f;Vector2 b=p.p(x,zz),top=p.p(x,zz,height);DrawEllipse(b.x,b.y,k,k*.25f,{74,106,142,50});DrawLineEx(b,top,k*.15f,{159,130,103,255});for(int n=0;n<4;n++)DrawEllipse(top.x+std::cos(n*1.57f)*k*.45f+std::sin(time+zz)*k*.04f,top.y+std::sin(n*1.57f)*k*.3f,k*.7f,k*.65f,n==0?jade:n==2?sun:lime);}for(int i=0;i<3;i++){float zz=z+12+i*1.2f;if(zz>=near)sprite(p,Rider{4.5f,zz,0},violet,false);}if(z+19>=near){Vector2 b=p.p(5,z+19,.48f);float k=p.scale(z+19);DrawRectangle(b.x-k*.75f,b.y,k*1.5f,k*.15f,{177,145,112,255});DrawEllipse(b.x,b.y-k*.1f,k*.14f,k*.1f,cream);}if(z+8>=near)DrawLineEx(p.p(-3.8f,z+8),p.p(-3.8f,z+8,3.1f),3,dark);}auto riders = s.traffic;
 std::sort(riders.begin(), riders.begin() + s.trafficCount(),
           [](const Rider& a, const Rider& b) { return a.z > b.z; });
 for (int i = 0; i < s.trafficCount(); ++i) {
     const auto& rider = riders[i];
     if (rider.z < near) continue;
     if (rider.personality == Personality::Pedestrian) {
         const Vector2 pos = p.p(rider.x, rider.z, 0.47f);
         const float scale = p.scale(rider.z);
         DrawEllipse(pos.x, pos.y, scale * 0.28f, scale * 0.38f, trafficColor(rider.personality));
         DrawRectangle(pos.x, pos.y, scale * 0.15f, scale * 0.18f, violet);
     } else {
         sprite(p, rider, trafficColor(rider.personality), true);
     }
 }
 sprite(p,s.player,violet,true);}

namespace {
constexpr float tau = 6.2831853f;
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
void softShape(Vector3 center, Vector3 size, Color color, bool pebble = false) {
    constexpr int rings = 10;
    constexpr int sides = 16;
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
    for (int ring = 0; ring <= rings; ++ring) {
        for (int side = 0; side < sides; ++side) {
            const Vector3 normal = normals[ring][side];
            const float x = normal.x, y = normal.y, z = normal.z;
            const float profile = pebble ? 1 - 0.19f * y + 0.07f * z - 0.06f * x : 1;
            points[ring][side] = {center.x + size.x * x * profile + (pebble ? 0.07f * y : 0),
                                  center.y + size.y * y, center.z + size.z * z * profile};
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
    for (int ring = 0; ring < rings; ++ring) {
        for (int side = 0; side < sides; ++side) {
            const int next = (side + 1) % sides;
            vertex(ring, side); vertex(ring, next); vertex(ring + 1, side);
            vertex(ring, next); vertex(ring + 1, next); vertex(ring + 1, side);
        }
    }
    rlEnd();
}

void contactShadow(float x, float z, float width, float length) {
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < 18; ++i) {
        const float a = tau * i / 18;
        const float b = tau * (i + 1) / 18;
        rlColor4ub(78, 93, 142, 95);
        rlVertex3f(x, 0.018f, z);
        rlColor4ub(78, 93, 142, 0);
        rlVertex3f(x + width * std::cos(b), 0.018f, z + length * std::sin(b));
        rlVertex3f(x + width * std::cos(a), 0.018f, z + length * std::sin(a));
    }
    rlEnd();
}

void tire(float z, float rotation) {
    constexpr int segments = 24;
    constexpr float radius = 0.30f;
    constexpr float thickness = 0.028f;
    const auto vertex = [=](int segment, int side) {
        const float a = segment * tau / segments;
        const float b = side * tau / 6;
        const float r = radius + thickness * std::cos(b);
        const Color c = tint(dark, 0.15f * std::cos(a) + 0.10f * std::sin(b));
        rlColor4ub(c.r, c.g, c.b, 255);
        rlVertex3f(thickness * std::sin(b), 0.328f + r * std::cos(a), z + r * std::sin(a));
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

void commuter(float wheel, Color frame, bool cargo, Personality style = Personality::Leisure) {
    constexpr Vector3 rear{0, 0.328f, -0.55f};
    constexpr Vector3 front{0, 0.328f, 0.55f};
    constexpr Vector3 crank{0, 0.34f, -0.02f};
    constexpr Vector3 seat{0, 0.76f, -0.24f};
    constexpr Vector3 stem{0, 0.73f, 0.38f};
    tire(rear.z, wheel);
    tire(front.z, wheel);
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
        const float a = wheel + (sign == 1 ? 0 : tau / 2);
        const Vector3 pedal{sign * 0.13f, 0.34f + 0.12f * std::sin(a), 0.12f * std::cos(a)};
        tube(crank, pedal, 0.016f, dark);
        DrawCube(pedal, 0.14f, 0.032f, 0.08f, dark);
    }
    if (cargo) {
        DrawCube({0, 0.71f, -0.56f}, 0.45f, 0.36f, 0.42f, {223, 167, 98, 255});
        DrawCube({0, 0.90f, -0.56f}, 0.48f, 0.04f, 0.45f, cream);
        return;
    }
    if (style == Personality::Late || style == Personality::Distracted) {
        DrawCube({0, 0.64f, -0.56f}, 0.30f, 0.055f, 0.47f, frame);
        return;
    }
    const Color wicker{201, 164, 111, 255};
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
    case Personality::Delivery: return {232, 192, 110, 255};
    default: return {186, 213, 130, 255};
    }
}

void mascot(const Rider& rider, Color color, float time, bool player) {
    const bool walking = rider.personality == Personality::Pedestrian && !player;
    const bool hurried = rider.personality == Personality::Late && !player;
    Vector3 body{0.36f, 0.37f, 0.32f};
    switch (rider.personality) {
    case Personality::Late: body = {0.30f, 0.32f, 0.42f}; break;
    case Personality::Distracted: body = {0.33f, 0.45f, 0.29f}; break;
    case Personality::Social: body = rider.variant % 2 == 0 ? Vector3{0.38f, 0.33f, 0.35f}
                                                         : Vector3{0.27f, 0.43f, 0.31f}; break;
    case Personality::Pedestrian: body = {0.25f, 0.43f, 0.24f}; break;
    case Personality::Delivery: body = {0.41f, 0.34f, 0.38f}; break;
    default: body = {0.43f, 0.29f, 0.37f}; break;
    }
    if (player) body = {0.53f, 0.46f, 0.49f};
    const float y = walking ? 0.62f : player ? 1.29f : 1.12f;
    const float z = hurried ? 0.06f : -0.17f;
    const float bob = 0.022f * std::sin(rider.wheel * (hurried ? 2.7f : 2.0f));
    const float turn = player ? 0 : rider.personality == Personality::Distracted
        ? 19 * std::sin(time * 2.2f) : rider.personality == Personality::Social
        ? (rider.variant % 2 == 0 ? -21 : 21) * std::max(0.0f, std::sin(time * 1.8f)) : 0;
    rlPushMatrix();
    rlTranslatef(0, y + bob, z);
    rlRotatef(turn, 0, 1, 0);
    softShape({0, 0, 0}, body, color, true);
    const bool blink = std::fmod(time + rider.homeX + 10, 3.8f) > 3.68f;
    for (float side : {-1.0f, 1.0f}) {
        softShape({side * body.x * 0.34f + 0.04f, body.y * 0.35f, body.z * 0.88f},
                  {0.031f, blink ? 0.008f : 0.033f, 0.022f}, dark);
    }
    rlPopMatrix();
    for (float side : {-1.0f, 1.0f}) {
        const float phase = rider.wheel + (side > 0 ? tau / 2 : 0);
        const float footZ = (walking ? 0.18f : 0.13f) * std::cos(phase);
        const float footY = walking ? 0.11f + 0.06f * std::sin(phase)
                                    : 0.39f + 0.12f * std::sin(phase);
        tube({side * 0.15f, y - body.y * 0.82f, z}, {side * 0.13f, footY, footZ}, 0.052f, color);
        softShape({side * 0.13f, footY, footZ}, {0.074f, 0.052f, 0.083f}, color);
        if (!walking) {
            const bool phone = side > 0 && rider.personality == Personality::Distracted && !player;
            const Vector3 hand{side * 0.29f, phone ? 1.31f : 0.92f, phone ? 0.21f : 0.33f};
            tube({side * body.x * 0.68f, y - 0.06f, z}, hand, 0.043f, color);
            if (phone) {
                DrawCube(hand, 0.17f, 0.09f, 0.25f, dark);
                DrawCube({hand.x, hand.y + 0.048f, hand.z}, 0.13f, 0.009f, 0.19f, {170, 220, 231, 255});
            }
        }
    }
    if (hurried || player) {
        softShape({0, y + 0.01f, z - body.z * 0.89f},
                  {player ? 0.32f : 0.24f, 0.25f, 0.17f}, player ? violet : jade, true);
        if (player) softShape({0.08f, y + 0.41f, z - 0.10f}, {0.34f, 0.085f, 0.23f}, violet, true);
        DrawCube({0, y - 0.09f, z - 0.357f}, 0.12f, 0.028f, 0.015f, cream);
    }
    if (walking) {
        const float swing = 0.08f * std::sin(rider.wheel);
        DrawCube({0.28f, y + 0.09f + swing, 0.18f}, 0.22f, 0.095f, 0.27f, violet);
        DrawCube({0.28f, y + 0.113f + swing, 0.20f}, 0.19f, 0.06f, 0.22f, cream);
    }
    if (rider.personality == Personality::Social && !player) {
        softShape({0, y + body.y * 0.91f, z}, {body.x * 0.74f, 0.092f, 0.24f}, jade);
    }
}

void actor(const Rider& rider, float base, float time, bool player, float response = 0,
           float impactDirection = 1, bool final = false) {
    const bool walking = !player && rider.personality == Personality::Pedestrian;
    const float z = rider.z - base;
    contactShadow(rider.x + 0.12f, z + 0.10f, 0.57f, walking ? 0.42f : 0.91f);
    rlPushMatrix();
    rlTranslatef(rider.x, 0, z);
    const float heading = walking ? rider.direction * 90.0f :
                          rider.direction < 0 ? 180.0f : 0.0f;
    rlRotatef(heading, 0, 1, 0);
    const float tip = final ? 70.0f * response : 24.0f * response;
    rlTranslatef(impactDirection * std::abs(response) * 0.15f, std::abs(response) * 0.07f, 0);
    rlRotatef(-rider.lean * 57.2958f + impactDirection * tip, 0, 0, 1);
    if (!walking) commuter(rider.wheel, player ? violet : trafficColor(rider.personality),
                           rider.personality == Personality::Delivery,
                           player ? Personality::Leisure : rider.personality);
    rlScalef(1 + 0.12f * std::abs(response), 1 - 0.16f * std::abs(response), 1);
    mascot(rider, player ? cream : trafficColor(rider.personality), time, player);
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
    for (int i = 0; i < 2; ++i) {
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
    if (zone == Zone::Teaching) {
        DrawCube({x, 3.35f, z + 3.1f}, 5.3f, 6.7f, 8.7f, brick);
        rlPushMatrix();
        rlTranslatef(x + side * 0.16f, 0, z - 3.5f);
        rlRotatef(side * 17.0f, 0, 1, 0);
        DrawCube({0, 3.8f, 0}, 4.5f, 7.6f, 5.6f, tint(brick, -0.17f));
        DrawCube({0, 7.64f, 0}, 4.65f, 0.16f, 5.7f, cream);
        rlPopMatrix();
        DrawCube({face - side * 0.05f, 2.64f, z + 2.8f}, 0.17f, 5.15f, 5.8f, glass);
        for (int floor = 0; floor < 4; ++floor) {
            DrawCube({face - side * 0.16f, 0.8f + floor * 1.28f, z + 2.8f}, 0.12f, 0.12f, 5.9f, cream);
        }
        DrawCube({x, 6.76f, z + 3.1f}, 5.45f, 0.15f, 8.85f, tint(brick, 0.30f));
        DrawCube({face - side * 0.55f, 2.05f, z + 2.8f}, 1.18f, 0.16f, 4.3f, roof);
    } else if (zone == Zone::Qingfen) {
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

void roadSection(float z, int block, Zone zone) {
    DrawCube({0, -0.10f, z + 12}, 6.6f, 0.20f, 24, road);
    for (float side : {-1.0f, 1.0f}) {
        DrawCube({side * 4.25f, 0.001f, z + 12}, 1.9f, 0.09f, 24, paving);
        DrawCube({side * 3.36f, 0.048f, z + 12}, 0.13f, 0.10f, 24, tint(cream, -0.16f));
        for (int square = 0; square < 12; ++square) {
            DrawCube({side * 4.31f, 0.049f, z + 1 + 2 * square},
                     1.71f, 0.011f, 0.025f, tint(paving, -0.12f));
        }
        const float buildingZ = z + (side < 0 ? 9 : 11);
        if (zone == Zone::Residence) {
            const int variant = (block + (side > 0 ? 1 : 0) + 12) % 12;
            if (dormsPrepared) DrawModel(dormModels[side > 0 ? 1 : 0][variant], {0, 0, buildingZ}, 1, WHITE);
            else dorm(side, buildingZ, variant, DrawCube);
        }
        else if (zone != Zone::Gate) campusBuilding(zone, side, buildingZ);
        streetFurniture(side, buildingZ, block + (side > 0 ? 1 : 0));
        if (zone == Zone::Gate) {
            DrawCube({side * 7.3f, -0.025f, z + 12}, 3.8f, 0.07f, 22, paving);
            foliage(side * 7.3f, z + 13, 1);
        }
    }
    if (zone == Zone::Gate && block % 2 == 0) secondGate(z + 14);
    for (int dash = 0; dash < 5; ++dash) {
        DrawCube({0, 0.004f, z + 2 + dash * 3.0f}, 0.081f, 0.009f, 1.24f, tint(cream, -0.10f));
    }
    for (int stripe = -4; stripe <= 4; ++stripe) {
        DrawCube({stripe * 0.68f, 0.006f, z + 18}, 0.33f, 0.013f, 1.63f, cream);
    }
}

Camera3D streetCamera(float cameraX, float strength) {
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
    return {{target.x + horizontal * std::sin(azimuth), distance * std::sin(elevation),
             target.z - horizontal * std::cos(azimuth)},
            target, {0, 1, 0}, fov, CAMERA_PERSPECTIVE};
}
}

void Renderer::prepareCampus() const {
    if (dormsPrepared) return;
    for (int side = 0; side < 2; ++side) {
        for (int variant = 0; variant < 12; ++variant)
            dormModels[side][variant] = compileDorm(side == 0 ? -1 : 1, variant);
    }
    dormsPrepared = true;
}

void Renderer::releaseCampus() const {
    if (!dormsPrepared) return;
    for (auto& side : dormModels)
        for (Model& model : side) UnloadModel(model);
    dormsPrepared = false;
}

void Renderer::draw3D(const Simulation& s, float cameraX, float time, float perspective,
                      const CollisionAnimation& collision) const {
    ClearBackground({183, 220, 231, 255});
    const Camera3D camera = streetCamera(cameraX, perspective);
    // The elevated camera never needs a near plane at ground-detail scale.
    rlSetClipPlanes(0.75, 160);
    BeginMode3D(camera);
    DrawPlane({0, -0.015f, 5}, {64, 96}, grass);
    const int current = static_cast<int>(std::floor(s.player.z / 24));
    for (int block = current - 1; block <= current + 1; ++block) {
        const float start = block * 24.0f - s.player.z;
        if (start > 21 || start + 24 < -11) continue;
        roadSection(start, block, zoneAt(s.mode(), block));
    }
    const float finish = s.definition().metres - s.player.z;
    if (s.mode() != RideMode::Endless && finish >= -2 && finish < 19) {
        for (float side : {-1.0f, 1.0f}) {
            DrawCube({side * 3.7f, 0.9f, finish}, 0.18f, 1.8f, 0.18f, jade);
            DrawCube({side * 3.7f, 1.87f, finish}, 0.35f, 0.18f, 0.35f, sun);
        }
        for (int tile = -6; tile <= 6; ++tile) {
            DrawCube({tile * 0.48f, 0.018f, finish}, 0.45f, 0.013f, 0.30f,
                     tile % 2 == 0 ? cream : jade);
        }
    }
    for (int i = 0; i < s.trafficCount(); ++i) {
        const Rider& rider = s.traffic[i];
        const float gap = rider.z - s.player.z;
        if (gap < -11 || gap > 23) continue;
        const bool involved = collision.event.rider == i && rider.reaction > 0 && !collision.finished();
        actor(rider, s.player.z, time, false, involved ? collision.reaction() * 0.76f : 0,
              -collision.event.direction);
        if (rider.state == TrafficState::Braking || rider.state == TrafficState::Following)
            DrawSphere({rider.x, 0.59f, gap - rider.direction * 0.61f}, 0.085f, brick);
        if (rider.state == TrafficState::Drifting && std::abs(rider.x - rider.homeX) < 0.46f)
            DrawSphere({rider.x, 1.66f, gap}, 0.08f, sun);
        if (rider.personality == Personality::Pedestrian && rider.age < 2.5f) {
            DrawCube({rider.x, 1.07f + 0.045f * std::sin(time * 6), gap}, 0.14f, 0.21f, 0.14f, sun);
        }
    }
    actor(s.player, s.player.z, time, true, collision.reaction(), collision.event.direction,
          collision.event.final);
    if (collision.elapsed < 0.25f) {
        const float radius = 0.47f + collision.elapsed * 2.8f;
        DrawCircle3D({s.player.x, 0.09f, 0}, radius, {1, 0, 0}, 90,
                     Fade(sun, 1 - collision.elapsed * 4));
    }
    EndMode3D();

    const float blockStart = current * 24.0f - s.player.z;
    const Vector2 sign = GetWorldToScreen({6.26f, 2.09f, blockStart + 9}, camera);
    DrawRectangle(static_cast<int>(sign.x) - 18, static_cast<int>(sign.y) - 8, 36, 16, jade);
    const Zone zone = zoneAt(s.mode(), current);
    constexpr const char* signs[]{"ZJ", "A2", "GATE", "QF", "ZY"};
    DrawText(signs[static_cast<int>(zone)], static_cast<int>(sign.x) - 12,
             static_cast<int>(sign.y) - 6, 13, cream);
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

void Renderer::drawHud(const Simulation& s, const CollisionAnimation& collision, bool personalBest,
                       bool saveFailed) const {
    constexpr Color paper{252, 240, 218, 246};
    const int width = GetScreenWidth();
    const bool endless = s.mode() == RideMode::Endless;
    const Zone zone = zoneAt(s.mode(), static_cast<int>(s.player.z / 24));
    if (collision.elapsed < 0.24f) {
        DrawRectangleLinesEx({3, 3, static_cast<float>(width - 6),
                              static_cast<float>(GetScreenHeight() - 6)}, 5, Fade(brick, 0.83f));
    }
    DrawRectangleRounded({22, 21, 302, 95}, 0.22f, 8, paper);
    DrawText(s.definition().title, 37, 33, 22, dark);
    DrawText(zoneName(endless ? zone : s.definition().destination), 37, 61, 16, dark);
    if (endless) {
        DrawText(TextFormat("%.0f m", s.player.z), 37, 87, 16, jade);
    } else {
        DrawRectangleRounded({37, 90, 270, 7}, 0.65f, 6, tint(road, 0.48f));
        const float progress = std::clamp(s.player.z / s.definition().metres, 0.0f, 1.0f);
        DrawRectangle(37, 90, static_cast<int>(270 * progress), 7, jade);
    }
    DrawRectangleRounded({static_cast<float>(width - 263), 21, 241, 95}, 0.22f, 8, paper);
    const int seconds = static_cast<int>(endless ? s.elapsed() : std::ceil(s.remaining()));
    DrawText(TextFormat("%d:%02d", seconds / 60, seconds % 60), width - 247, 33, 26,
             !endless && seconds < 15 ? brick : dark);
    DrawText(TextFormat("%02d km/h", static_cast<int>(std::round(s.player.speed * 3.6f))),
             width - 151, 40, 17, dark);
    DrawText("HITS", width - 246, 82, 14, dark);
    for (int i = 0; i < 3; ++i)
        DrawCircle(width - 190 + i * 21, 88, 6.0f, i < s.collisions() ? brick : grass);
    if (s.protection() > 0 && s.collisions() < 3) {
        const char* warning = s.collisions() == 2 ? "One hit left" : "Recovering";
        DrawRectangleRounded({static_cast<float>(width / 2 - 69), 24, 138, 32}, 0.5f, 8, paper);
        DrawText(warning, (width - MeasureText(warning, 18)) / 2, 31, 18, brick);
    }
    if (s.result() == RouteResult::Riding || (collision.event.final && !collision.finished())) return;

    const int centerY = GetScreenHeight() / 2;
    DrawRectangleRounded({static_cast<float>(width / 2 - 220), static_cast<float>(centerY - 92),
                          440, 184}, 0.21f, 8, paper);
    const char* title = s.result() == RouteResult::Arrived ? "Destination reached" :
                        s.result() == RouteResult::Timeout ? "Time is up" : "Three collisions";
    DrawText(title, (width - MeasureText(title, 29)) / 2, centerY - 62, 29, dark);
    const char* summary = TextFormat("%.1f s   /   %.0f m   /   %d hits", s.elapsed(), s.player.z, s.collisions());
    DrawText(summary, (width - MeasureText(summary, 19)) / 2, centerY - 15, 19, dark);
    if (personalBest) DrawText(saveFailed ? "Record could not be saved" : "Personal best", width / 2 - 75, centerY + 17, 17, jade);
    DrawText("R Retry   /   M Menu", width / 2 - 91, centerY + 52, 18, dark);
}
