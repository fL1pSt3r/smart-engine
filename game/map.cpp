#include "map.hpp"

namespace game {
engine::EntityDescription createWallDescription(const WallDescription& wall) {
	engine::EntityDescription entity;
	entity.add(wall.position); // заранее заготовленный компонент уже с определенными параметрами
	entity.add(wall.collider);
	entity.add(wall.visual);
	return entity;
}

engine::EntityDescription createRobotDescription(const RobotDescription& robot) {
	engine::EntityDescription entity;
	entity.add(robot.position);
	entity.add(ecs::Robot{});
	entity.add(engine::ecs::Velocity{});
	entity.add(ecs::GoalProgress{});
	entity.add(ecs::Lidar{});
	entity.add(engine::ecs::Rotation{});
	entity.add(engine::ecs::LinesVisual{});
	entity.add(engine::ecs::DifferentialDrive{});
	entity.add(engine::ecs::CircleCollider{.radius = robot.radius});
	entity.add(robot.visual);
	if (robot.sprite) entity.add(*robot.sprite);
	return entity;
}

engine::EntityDescription createGoalDescription(const GoalDescription& goal) {
	engine::EntityDescription entity;
	entity.add(goal.position);
	entity.add(goal.area);
	entity.add(goal.visual);
	return entity;
}

engine::EntityDescription createFlagDescription(engine::ecs::Position goal, engine::ecs::SpriteVisual sprite) {
	engine::EntityDescription entity;
	entity.add(engine::ecs::Position{goal.x, goal.y + sprite.height / 2.0f});
	entity.add(sprite);
	return entity;
}

engine::Map createDemoMap(const GameAssets& assets) {
	engine::Map map;

	// границы карты
	map.add(createWallDescription({{-1.8f, 0.0f}, {0.05f, 1.25f}}));
	map.add(createWallDescription({{1.8f, 0.0f}, {0.05f, 1.25f}}));
	map.add(createWallDescription({{0.0f, -1.2f}, {1.8f, 0.05f}}));
	map.add(createWallDescription({{0.0f, 1.2f}, {1.8f, 0.05f}}));

	// препятствия
	for (int row = 0; row < 5; ++row) {
		map.add(createWallDescription({
			.position = {.x = 0.65f, .y = -0.8f + row * 0.4f}, .collider = {.halfWidth = 0.12f, .halfHeight = 0.12f}
		}));
	}

	// робот
	RobotDescription robot{.position = {.x = -0.8f, .y = -0.4f}, .radius = 0.1f};
	if (assets.robot.isValid()) {
		robot.sprite = engine::ecs::SpriteVisual{.texture = assets.robot, .width = 0.2f, .height = 0.2f};
	}
	map.add(createRobotDescription(robot));

	// финиш
	GoalDescription goal{.position = {.x = 1.3f, .y = 0.8f}, .area = {.radius = 0.2f}};
	map.add(createGoalDescription(goal));
	if (assets.finishFlag.isValid()) {
		map.add(createFlagDescription(goal.position, {
			.texture = assets.finishFlag, .width = 0.24f, .height = 0.32f
		}));
	}

	return map;
}
}
