#ifndef RAYSOLVER_H
#define RAYSOLVER_H
#include "Vec2.h"
#include <array>
#include <vector>

enum ElemType { MIRROR, PRISM, RECEIVER };
enum class LightColor { Neutral, Red, Green, Blue };

struct OpticalElement {
    ElemType type;
    int id;
    Vec2 pos;      // 元件中心，屏幕向右为 x 正、向下为 y 正
    float angle;   // 角度制，顺时针为正
    float w, h;    // 对镜子而言，w 为镜面全长，h 为绘制厚度
    LightColor receiverColor = LightColor::Neutral;
};

struct MirrorSegment {
    Vec2 start;
    Vec2 end;
};

MirrorSegment mirrorSegment(const OpticalElement& mirror);

struct ReceiverBounds {
    Vec2 topLeft;
    Vec2 bottomRight;
};

ReceiverBounds receiverBounds(const OpticalElement& receiver);

std::array<Vec2, 3> prismVertices(const OpticalElement& prism);
bool prismContains(const OpticalElement& prism, Vec2 point);

struct RayResult {
    std::vector<Vec2> path;
    int hitReceiverId = -1;
};

struct IntersectResult {
    bool hit = false;
    float t = 0.0f;
    Vec2 point;
    Vec2 normal;
    Vec2 inDir;
};

class RaySolver {
public:
    static IntersectResult raySegmentIntersect(Vec2 origin, Vec2 dir, Vec2 p1, Vec2 p2);
    static Vec2 reflectDir(Vec2 inDir, Vec2 normal);
    static Vec2 refractDir(Vec2 inDir, Vec2 normal, float n1, float n2);
    RayResult traceRay(Vec2 origin, Vec2 dir, const std::vector<OpticalElement>& elements,
                       int depth = 0, LightColor color = LightColor::Neutral);
private:
    const int MAX_DEPTH = 8;
};
#endif
