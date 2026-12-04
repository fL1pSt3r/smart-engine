#pragma once
#include <vector>

namespace engine {

namespace ecs { class World; }

struct RenderPoint {
    float x;
    float y;
};

struct RenderBox {
    float x;
    float y;
    float halfWidth;
    float halfHeight;
};

struct RenderCircle {
    float x;
    float y;
    float radius;
};

struct RenderSnapshot {
    std::vector<RenderPoint> points;
    std::vector<RenderBox> boxes;
    std::vector<RenderCircle> circles;
};

RenderSnapshot buildRenderSnapshot(ecs::World& world);

}
