#include "observation.hpp"

#include <cmath>
#include <numbers>

#include "components.hpp"
#include "ecs/components.hpp"

namespace game {
RobotObservation observeRobot(const engine::ecs::World& world, engine::ecs::Entity robot, engine::ecs::Entity goal) {
	const auto& position = world.getComponent<engine::ecs::Position>(robot);
	const auto& rotation = world.getComponent<engine::ecs::Rotation>(robot);
	const auto& lidar = world.getComponent<ecs::Lidar>(robot);
	const auto& goalPosition = world.getComponent<engine::ecs::Position>(goal);

	const float dx = goalPosition.x - position.x;
	const float dy = goalPosition.y - position.y;
	const float distance = std::hypot(dx, dy);

	float angle = 0.0f;
	if (distance > 0.0f) {
		angle = std::remainder(std::atan2(dy, dx) - rotation.angle, 2.0f * std::numbers::pi_v<float>);
	}

	return {
		.distances = lidar.distances,
		.goalDistance = distance,
		.goalAngle = angle
	};
}
}
