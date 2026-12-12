#pragma once

#include <cstddef>

#include "control.hpp"
#include "level.hpp"
#include "observation.hpp"
#include "simulation/simulation.hpp"

namespace game {
enum class EpisodeEnd {
	None,
	GoalReached,
	StepLimit
};

struct StepResult {
	RobotObservation observation;
	float reward = 0.0f;
	bool terminated = false;
	bool truncated = false;
	EpisodeEnd reason = EpisodeEnd::None;
	std::size_t steps = 0;
};

// ебаннутая обертка/среда для одного робота и одной цели. все методы вызываются в потоке симуляции
// либо до запуска Runtime / после его остановки.
// просто ебанное дерьмо надо че-то с этим сделать
class RobotEnvironment {
public:
	explicit RobotEnvironment(engine::Map map, std::size_t maxSteps = 3600);

	// окружения независимые
	RobotEnvironment(const RobotEnvironment&) = delete;

	RobotEnvironment& operator=(const RobotEnvironment&) = delete;

	RobotEnvironment(RobotEnvironment&&) = delete;

	RobotEnvironment& operator=(RobotEnvironment&&) = delete;

	RobotObservation reset();

	// ровно один фиксированный шаг, без ожидания реального времени.
	// После завершения эпизода требуется reset().
	StepResult step(ControlState action);

	// для Runtime: задать действие перед очередным Simulation::step().
	void setAction(ControlState action);

	const StepResult& getResult() const;

	engine::Simulation& getSimulation();

private:
	void findRobotAndGoal();

	void update(float dt);

	void updateResult(float previousDistance);

	bool isFinished() const;

	void showStepLimitMessage();

	engine::Simulation simulation;
	Level level;
	engine::ecs::Entity robot;
	engine::ecs::Entity goal;
	std::size_t maxSteps;
	ControlState action;
	StepResult result;
};
}
