#pragma once

#include <vector>

#include "ecs/world.hpp"

namespace game {
struct RobotObservation {
	std::vector<float> distances;
	float goalDistance = 0.0f;
	float goalAngle = 0.0f;
};

// вызывается после обновления лидара для передачи данных
RobotObservation observeRobot(const engine::ecs::World& world, engine::ecs::Entity robot, engine::ecs::Entity goal);
}
