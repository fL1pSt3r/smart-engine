#pragma once
#include <vector>

#include "ecs/components.hpp"

namespace engine {
namespace ecs {
class World;
}

struct RenderPoint {
	float x;
	float y;
	Color color;
};

struct RenderLine {
	float x1;
	float y1;
	float x2;
	float y2;
	Color color;
};

struct RenderBox {
	float x;
	float y;
	float halfWidth;
	float halfHeight;
	Color color;
};

struct RenderCircle {
	float x;
	float y;
	float radius;
	Color color;
};

struct RenderSprite {
	TextureId texture;
	float x;
	float y;
	float angle;
	float width;
	float height;
	Color color;
};

struct RenderText {
	std::string text;
	float x;
	float y;
	Color color;
	float scale;
	bool screenSpace = true;
};

struct RenderSnapshot {
	std::vector<RenderPoint> points;
	std::vector<RenderLine> lines;
	std::vector<RenderBox> boxes;
	std::vector<RenderCircle> circles;
	std::vector<RenderText> texts;
	std::vector<RenderSprite> sprites;
};

RenderSnapshot buildRenderSnapshot(ecs::World& world);
}
