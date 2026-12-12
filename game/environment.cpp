#include "environment.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

#include "components.hpp"
#include "finish.hpp"
#include "lidar.hpp"
#include "robot_visuals.hpp"
#include "systems/differential_drive.hpp"
#include "systems/movement.hpp"

namespace game {
RobotEnvironment::RobotEnvironment(engine::Map map, std::size_t maxSteps)
	: level(std::move(map)), maxSteps(maxSteps) {
	if (maxSteps == 0) {
		throw std::invalid_argument("Episode step limit must be positive");
	}

	simulation.addSystem([this](engine::ecs::World&, float dt) { update(dt); });
	reset();
}

RobotObservation RobotEnvironment::reset() {
	auto& world = simulation.getWorld();
	level.reset(world);
	findRobotAndGoal();

	action = {};
	result = {};
	Finish::update(world, 0.0f);
	Lidar::update(world, 0.0f);
	RobotVisuals::update(world, 0.0f);
	result.observation = observeRobot(world, robot, goal);
	result.terminated = world.getComponent<ecs::GoalProgress>(robot).reached;
	if (result.terminated) {
		result.reason = EpisodeEnd::GoalReached;
	}
	return result.observation;
}

void RobotEnvironment::findRobotAndGoal() {
	if (level.getRobots().size() != 1) {
		throw std::invalid_argument("Robot environment requires exactly one robot");
	}
	robot = level.getRobots().front();

	auto& world = simulation.getWorld();
	std::size_t goalCount = 0;
	for (auto [entity, area]: world.query<ecs::GoalArea>()) {
		goal = entity;
		++goalCount;
	}
	if (goalCount != 1) {
		throw std::invalid_argument("Robot environment requires exactly one goal");
	}
}

void RobotEnvironment::setAction(ControlState value) {
	if (!std::isfinite(value.forward) || !std::isfinite(value.turn)) {
		throw std::invalid_argument("Robot action must be finite");
	}
	action.forward = std::clamp(value.forward, -1.0f, 1.0f);
	action.turn = std::clamp(value.turn, -1.0f, 1.0f);
}

StepResult RobotEnvironment::step(ControlState value) {
	if (isFinished()) {
		throw std::logic_error("Episode has ended; call reset before step");
	}
	setAction(value);
	simulation.step();
	return result;
}

void RobotEnvironment::update(float dt) {
	// Runtime продолжает рисовать завершённый эпизод до команды перезапуска.
	if (isFinished()) return;

	auto& world = simulation.getWorld();
	const float previousDistance = result.observation.goalDistance;

	updateRobotControl(world, robot, action);
	engine::systems::DifferentialDrive::update(world, dt);
	engine::systems::Movement::update(world, dt);
	Finish::update(world, dt);
	Lidar::update(world, dt);
	RobotVisuals::update(world, dt);

	updateResult(previousDistance);
}

void RobotEnvironment::updateResult(float previousDistance) {
	auto& world = simulation.getWorld();
	result.observation = observeRobot(world, robot, goal);
	++result.steps;
	result.reward = previousDistance - result.observation.goalDistance - 0.001f;
	result.terminated = world.getComponent<ecs::GoalProgress>(robot).reached;
	result.truncated = !result.terminated && result.steps >= maxSteps;
	if (result.terminated) {
		result.reward += 10.0f;
		result.reason = EpisodeEnd::GoalReached;
	} else if (result.truncated) {
		result.reason = EpisodeEnd::StepLimit;
		updateRobotControl(world, robot, {});
		world.getComponent<engine::ecs::Velocity>(robot) = {};
		showStepLimitMessage();
	}
}

bool RobotEnvironment::isFinished() const {
	return result.terminated || result.truncated;
}

void RobotEnvironment::showStepLimitMessage() {
	auto& world = simulation.getWorld();
	const auto message = world.createEntity();
	world.addComponent(message, engine::ecs::ScreenPosition{16.0f, 16.0f});
	world.addComponent(message, engine::ecs::TextVisual{
		.text = "Step limit reached - press R",
		.color = {255, 255, 255, 255}, .scale = 2.0f
	});
}

const StepResult& RobotEnvironment::getResult() const {
	return result;
}

engine::Simulation& RobotEnvironment::getSimulation() {
	return simulation;
}
}
