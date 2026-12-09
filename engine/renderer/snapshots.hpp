#pragma once
#include <vector>

#include "ecs/components.hpp"

namespace engine {

namespace ecs { class World; }

struct RenderPoint {
    float x;
    float y;
    ecs::Color color;
};

struct RenderLine {
    float x1;
    float y1;
    float x2;
    float y2;
    ecs::Color color;
};

struct RenderBox {
    float x;
    float y;
    float halfWidth;
    float halfHeight;
    ecs::Color color;
};

struct RenderCircle {
    float x;
    float y;
    float radius;
    ecs::Color color;
};

struct RenderText {
    std::string text;
    float x;
    float y;
    ecs::Color color;
    float scale;
};

struct RenderSnapshot {
    std::vector<RenderPoint> points;
    std::vector<RenderLine> lines;
    std::vector<RenderBox> boxes;
    std::vector<RenderCircle> circles;
    std::vector<RenderText> texts;
};

RenderSnapshot buildRenderSnapshot(ecs::World& world);

}
