#include "../game/control.hpp"
#include "../game/components.hpp"
#include "../game/finish.hpp"
#include "../game/level.hpp"
#include "../game/lidar.hpp"
#include "../game/observation.hpp"
#include "../game/robot_visuals.hpp"
#include "renderer/snapshots.hpp"
#include "systems/differential_drive.hpp"
#include "systems/movement.hpp"

#include <cmath>
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace e = engine::ecs;

void check(bool condition, const char* message) {
	if (!condition) throw std::runtime_error(message);
}

bool near(float a, float b) { return std::abs(a - b) < 0.0001f; }

int main() {
	try {
		{
			e::World world;
			const auto robot = world.createEntity();
			world.addComponent(robot, e::Position{1, 2});
			world.addComponent(robot, e::Rotation{});
			world.addComponent(robot, game::ecs::Lidar{});
			const auto goal = world.createEntity();
			world.addComponent(goal, e::Position{4, 6});
			game::Lidar::update(world, 0);
			const auto observation = game::observeRobot(world, robot, goal);
			check(near(observation.goalDistance, 5), "Observation distance between centers");
			check(near(observation.goalAngle, std::atan2(4.0f, 3.0f)), "Goal on left has positive angle");
			check(observation.distances.size() == 32 && near(observation.distances.front(), 1.5f),
				"Observation contains updated lidar");
			world.getComponent<game::ecs::Lidar>(robot).distances[0] = 0;
			check(near(observation.distances.front(), 1.5f), "Observation owns lidar distances");
			world.getComponent<e::Position>(goal) = {2, 1};
			check(near(game::observeRobot(world, robot, goal).goalAngle, -std::numbers::pi_v<float> / 4),
				"Goal on right has negative angle");
			world.getComponent<e::Rotation>(robot).angle = 2.0f * std::numbers::pi_v<float>;
			check(near(game::observeRobot(world, robot, goal).goalAngle, -std::numbers::pi_v<float> / 4),
				"Relative angle wraps after full turn");
			world.getComponent<e::Position>(goal) = {1, 2};
			const auto coincident = game::observeRobot(world, robot, goal);
			check(coincident.goalDistance == 0 && coincident.goalAngle == 0, "Coincident centers have zero angle");
		}

		engine::Map map;
		map.add(game::createRobotDescription({{0, 0}, 0.1f}));
		game::Level level(map);
		e::World world;
		auto reset = [&] {
			level.reset(world);
			return level.getRobots().front();
		};
		auto robot = reset();
		for (const float direction: {1.0f, -1.0f}) {
			robot = reset();
			game::updateRobotControl(world, robot, {direction, 0});
			engine::systems::DifferentialDrive::update(world, 0.1f);
			engine::systems::Movement::update(world, 0.1f);
			check(near(world.getComponent<e::Position>(robot).x, direction * 0.05f),
				"Forward and reverse follow heading");
			check(near(world.getComponent<e::Rotation>(robot).angle, 0), "Straight motion keeps heading");
		}
		for (const float turn: {1.0f, -1.0f}) {
			robot = reset();
			game::updateRobotControl(world, robot, {0, turn});
			engine::systems::DifferentialDrive::update(world, 0.1f);
			engine::systems::Movement::update(world, 0.1f);
			check(near(world.getComponent<e::Rotation>(robot).angle, turn * 0.5f), "Left/right turn sign");
			const auto pos = world.getComponent<e::Position>(robot);
			check(near(pos.x, 0) && near(pos.y, 0), "Turn in place");
		}
		game::updateRobotControl(world, robot, {1, 1});
		const auto drive = world.getComponent<e::DifferentialDrive>(robot);
		check(near(drive.leftSpeed, 0) && near(drive.rightSpeed, 0.5f), "Combined input respects wheel limit");
		game::updateRobotControl(world, robot, {});
		engine::systems::DifferentialDrive::update(world, 0.1f);
		const auto velocity = world.getComponent<e::Velocity>(robot);
		check(near(velocity.x, 0) && near(velocity.y, 0), "Released controls stop robot");

		robot = reset();
		const auto wall = world.createEntity();
		world.addComponent(wall, e::Position{0.3f, 0});
		world.addComponent(wall, e::BoxCollider{0.05f, 1});
		game::updateRobotControl(world, robot, {1, 0});
		engine::systems::DifferentialDrive::update(world, 1);
		engine::systems::Movement::update(world, 1);
		check(near(world.getComponent<e::Position>(robot).x, 0.15f), "Wheel motion stops at wall");
		game::Lidar::update(world, 0);
		game::RobotVisuals::update(world, 0);
		auto snapshot = engine::buildRenderSnapshot(world);
		check(snapshot.lines.size() == 32, "32 lidar rays");
		check(near(snapshot.lines.front().x2, 0.25f), "Ray ends on wall");
		check(near(snapshot.lines.front().x1, 0.15f) && snapshot.lines.front().color.g == 220,
			"Lidar rays start at robot position");
		world.getComponent<e::Rotation>(robot).angle = 1.57079632679f;
		game::Lidar::update(world, 0);
		game::RobotVisuals::update(world, 0);
		const auto rotated = engine::buildRenderSnapshot(world);
		check(near(rotated.lines.front().x2, 0.15f) && near(rotated.lines.front().y2, 1.5f),
			"Lidar rotates with body");
		check(near(snapshot.lines.front().y2, 0), "Snapshot owns its lines");
		game::RobotVisuals::update(world, 0);
		check(engine::buildRenderSnapshot(world).lines.size() == 32, "Visuals do not accumulate");

		const auto goal = world.createEntity();
		world.addComponent(goal, e::Position{0.15f, 0});
		world.addComponent(goal, game::ecs::GoalArea{0.5f});
		game::updateRobotControl(world, robot, {1, 1});
		game::Finish::update(world, 0);
		check(world.getComponent<game::ecs::GoalProgress>(robot).reached, "Finish reached");
		const float angle = world.getComponent<e::Rotation>(robot).angle;
		const auto stopped = world.getComponent<e::Position>(robot);
		for (int i = 0; i < 10; ++i) {
			game::updateRobotControl(world, robot, {1, 1});
			engine::systems::DifferentialDrive::update(world, 0.1f);
			engine::systems::Movement::update(world, 0.1f);
			game::Finish::update(world, 0);
		}
		check(near(world.getComponent<e::Rotation>(robot).angle, angle), "Finished robot cannot turn");
		check(near(world.getComponent<e::Position>(robot).x, stopped.x) && near(
			      world.getComponent<e::Position>(robot).y, stopped.y), "Finished robot cannot move");
		robot = reset();
		check(near(world.getComponent<e::Rotation>(robot).angle, 0), "Reset restores heading");
		check(world.getComponent<e::DifferentialDrive>(robot).leftSpeed == 0 && world.getComponent<
			      e::DifferentialDrive>(robot).rightSpeed == 0, "Reset stops wheels");
		check(!world.getComponent<game::ecs::GoalProgress>(robot).reached, "Reset clears finish");
		check(world.getComponent<e::LinesVisual>(robot).lines.empty(), "Reset clears old lines");
		game::updateRobotControl(world, robot, {1, 0});
		engine::systems::DifferentialDrive::update(world, 0.1f);
		engine::systems::Movement::update(world, 0.1f);
		check(world.getComponent<e::Position>(robot).x > 0, "Can drive after reset");
		std::cout << "All robot tests passed\n";
	} catch (const std::exception& error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
