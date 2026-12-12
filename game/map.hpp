#pragma once

#include <optional>

#include "ecs/components.hpp"
#include "map/map.hpp"
#include "components.hpp"
#include "assets.hpp"

namespace game {

struct WallDescription {
	engine::ecs::Position position;
	engine::ecs::BoxCollider collider;
	engine::ecs::BoxVisual visual{collider.halfWidth, collider.halfHeight, {255, 80, 80, 255}};
};

struct RobotDescription {
	engine::ecs::Position position;
	float radius = 0.1f;
	engine::ecs::CircleVisual visual{radius, {80, 220, 255, 255}};
	std::optional<engine::ecs::SpriteVisual> sprite = std::nullopt;
};

struct GoalDescription {
	engine::ecs::Position position;
	ecs::GoalArea area;
	engine::ecs::CircleVisual visual{area.radius, {80, 220, 100, 255}};
};

engine::EntityDescription createWallDescription(const WallDescription& wall);

engine::EntityDescription createRobotDescription(const RobotDescription& robot);

engine::EntityDescription createGoalDescription(const GoalDescription& goal);

engine::EntityDescription createFlagDescription(engine::ecs::Position goal, engine::ecs::SpriteVisual sprite);

// карта временно сделана в коде; потом здесь будет загрузка карты из файла.
engine::Map createDemoMap(const GameAssets& assets = {});
}
