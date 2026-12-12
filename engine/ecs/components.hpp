#ifndef SMART_ENGINE_COMPONENTS_HPP
#define SMART_ENGINE_COMPONENTS_HPP

#include <string>
#include <vector>

#include "renderer/color.hpp"
#include "assets/asset_id.hpp"

namespace engine::ecs {
struct Position {
	float x = 0.0f;
	float y = 0.0f;
};

struct ScreenPosition {
	float x = 0.0f;
	float y = 0.0f;
};

struct Velocity {
	float x = 0.0f;
	float y = 0.0f;
};

struct Rotation {
	float angle = 0.0f;
};

struct DifferentialDrive {
	float leftSpeed = 0.0f;
	float rightSpeed = 0.0f;
	float wheelDistance = 0.2f;
};

//
// Коллизии
//

struct PointCollider {
};

struct CircleCollider {
	float radius = 0.1f;
};

// половины размеров прямоугольника, чтобы было легче считать его границы (центр + половины)
struct BoxCollider {
	float halfWidth = 0.f;
	float halfHeight = 0.f;
};

//
// Визуал
//

struct PointVisual {
	Color color = {};
};

struct Line {
	Position start;
	Position end;
	Color color;
};

struct LinesVisual {
	std::vector<Line> lines;
};

struct BoxVisual {
	float halfWidth = 0.f;
	float halfHeight = 0.f;
	Color color = {};
};

struct CircleVisual {
	float radius = 0.f;
	Color color = {};
};

struct SpriteVisual {
	TextureId texture;
	float width = 1.0f;
	float height = 1.0f;
	Color color = {};
};

struct TextVisual {
	std::string text;
	Color color = {};
	float scale = 1.0f;
};

};

#endif //SMART_ENGINE_COMPONENTS_HPP
