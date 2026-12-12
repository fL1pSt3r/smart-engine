#include "../game/environment.hpp"
#include "runtime/runtime.hpp"

#include <chrono>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <thread>

void check(bool condition, const char* message) {
	if (!condition) throw std::runtime_error(message);
}

bool near(float a, float b) {
	return std::abs(a - b) < 0.0001f;
}

template<typename Exception, typename Action>
void expectThrow(Action action, const char* message) {
	try {
		action();
	} catch (const Exception&) {
		return;
	}
	throw std::runtime_error(message);
}

struct ResetComponent {
	static inline bool fail = false;
	ResetComponent() = default;
	ResetComponent(const ResetComponent&) {
		if (fail) throw std::runtime_error("Reset component copy failed");
	}
	ResetComponent(ResetComponent&&) noexcept = default;
	ResetComponent& operator=(ResetComponent&&) noexcept = default;
};

engine::Map createMap(float goalX = 1.0f) {
	engine::Map map;
	map.add(game::createGoalDescription({{goalX, 0}, {0.2f}}));
	map.add(game::createRobotDescription({{0, 0}, 0.1f}));
	return map;
}

int main() {
	try {
		{
			auto map = createMap();
			engine::EntityDescription extra;
			extra.add(ResetComponent{});
			map.add(std::move(extra));
			game::Level level(std::move(map));
			engine::ecs::World world;
			level.reset(world);
			const auto robot = level.getRobots().front();
			world.getComponent<engine::ecs::Position>(robot).x = 5;
			ResetComponent::fail = true;
			expectThrow<std::runtime_error>([&] { level.reset(world); }, "Failed reset propagates error");
			ResetComponent::fail = false;
			check(level.getRobots().front() == robot && world.getComponent<engine::ecs::Position>(robot).x == 5,
				"Failed reset preserves previous world and robot list");
			level.reset(world);
			check(world.getComponent<engine::ecs::Position>(level.getRobots().front()).x == 0,
				"Reset succeeds after component copy failure");
		}
		game::RobotEnvironment environment(createMap(), 3);
		const auto initial = environment.reset();
		check(initial.distances.size() == 32 && near(initial.distances[0], 1.5f), "Lidar ready after reset");
		check(near(initial.goalDistance, 1) && near(initial.goalAngle, 0), "Initial goal observation");
		const auto first = environment.step({1, 0});
		check(near(first.observation.goalDistance, 1 - 0.5f / 60), "Exactly one physics step");
		check(near(first.reward, 0.5f / 60 - 0.001f), "Reward for progress minus time penalty");
		check(first.steps == 1 && !first.terminated && !first.truncated, "Episode continues");
		check(near(initial.goalDistance, 1), "Returned observation is independent");
		const auto second = environment.step({});
		check(near(second.reward, -0.001f), "Idle time penalty");
		const auto last = environment.step({-1, 0});
		check(last.reward < -0.001f && last.truncated && !last.terminated, "Retreat and exact step limit");
		check(last.reason == game::EpisodeEnd::StepLimit && last.steps == 3, "Timeout reason and count");
		expectThrow<std::logic_error>([&] { environment.step({}); }, "Step after timeout must fail");
		environment.reset();
		check(environment.getResult().steps == 0 && environment.getResult().reward == 0, "Reset clears episode");
		check(!environment.getResult().truncated, "Reset clears timeout");
		const auto repeated = environment.step({1, 0});
		check(repeated.observation.distances == first.observation.distances &&
			near(repeated.observation.goalDistance, first.observation.goalDistance) &&
			near(repeated.reward, first.reward), "Same reset and action reproduce the result");

		game::RobotEnvironment success(createMap(0.105f), 1);
		const auto reached = success.step({1, 0});
		check(reached.terminated && !reached.truncated, "Success takes priority over step limit");
		check(reached.reason == game::EpisodeEnd::GoalReached && reached.reward > 10, "Success bonus and reason");
		expectThrow<std::logic_error>([&] { success.step({}); }, "Step after success must fail");
		success.reset();
		check(!success.getResult().terminated, "Reset clears success");

		game::RobotEnvironment straight(createMap());
		float totalReward = 0;
		while (!straight.getResult().terminated && !straight.getResult().truncated) {
			totalReward += straight.step({1, 0}).reward;
		}
		check(straight.getResult().terminated && straight.getResult().steps > 1, "Complete episode reaches goal");
		check(near(totalReward, 1 - straight.getResult().observation.goalDistance + 10 -
			0.001f * straight.getResult().steps), "Episode rewards sum to progress, time penalty and one bonus");

		game::RobotEnvironment alreadyReached(createMap(0));
		check(alreadyReached.getResult().terminated && alreadyReached.getResult().steps == 0,
			"Robot starting inside goal is immediately terminal");
		check(alreadyReached.getResult().reward == 0, "Reset does not grant success bonus");

		auto wallMap = createMap();
		wallMap.add(game::createWallDescription({{0.3f, 0}, {0.05f, 1}}));
		game::RobotEnvironment blocked(wallMap, 100);
		check(near(blocked.reset().distances.front(), 0.25f), "Reset measures wall distance");
		game::StepResult blockedResult;
		for (int i = 0; i < 50; ++i) blockedResult = blocked.step({1, 0});
		check(near(blockedResult.observation.goalDistance, 0.85f), "Robot stops at wall");
		check(near(blockedResult.observation.distances.front(), 0.1f), "Observation follows collision");
		check(!blockedResult.terminated && !blockedResult.truncated, "Wall contact allows continuing episode");
		check(blocked.step({-1, 0}).observation.goalDistance > blockedResult.observation.goalDistance,
			"Robot can leave wall");

		game::RobotEnvironment inputs(createMap());
		const auto clamped = inputs.step({2, 0});
		check(near(clamped.observation.goalDistance, first.observation.goalDistance), "Action clamps to unit range");
		expectThrow<std::invalid_argument>([&] { inputs.step({std::numeric_limits<float>::quiet_NaN(), 0}); },
			"NaN action must fail");
		expectThrow<std::invalid_argument>([&] { inputs.step({0, std::numeric_limits<float>::infinity()}); },
			"Infinite action must fail");
		check(inputs.getResult().steps == 1, "Rejected action does not advance physics");
		expectThrow<std::invalid_argument>([] { game::RobotEnvironment invalid(createMap(), 0); },
			"Zero step limit must fail");
		expectThrow<std::invalid_argument>([] { game::RobotEnvironment invalid(engine::Map{}); },
			"Missing robot must fail");
		auto missingGoal = engine::Map{};
		missingGoal.add(game::createRobotDescription({{0, 0}, 0.1f}));
		expectThrow<std::invalid_argument>([&] { game::RobotEnvironment invalid(missingGoal); },
			"Missing goal must fail");
		auto multipleGoals = createMap();
		multipleGoals.add(game::createGoalDescription({{2, 0}, {0.2f}}));
		expectThrow<std::invalid_argument>([&] { game::RobotEnvironment invalid(multipleGoals); },
			"Ambiguous goals must fail");

		// В GUI тот же шаг выполняется через Runtime; мир читаем только после stop().
		game::RobotEnvironment threaded(createMap());
		engine::Runtime runtime(threaded.getSimulation());
		runtime.setBeforeStep([&](engine::ecs::World&) { threaded.setAction({1, 0}); });
		runtime.start();
		auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
		while (runtime.getSnapshot().circles.back().x == 0 && std::chrono::steady_clock::now() < deadline) {
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
		}
		const bool moved = runtime.getSnapshot().circles.back().x > 0;
		runtime.setBeforeStep([&](engine::ecs::World&) { threaded.setAction({}); });
		runtime.enqueueBeforeStep([&](engine::ecs::World&) { threaded.reset(); });
		deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
		while (runtime.getSnapshot().circles.back().x != 0 && std::chrono::steady_clock::now() < deadline) {
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
		}
		runtime.stop();
		runtime.rethrowIfFailed();
		check(moved && near(threaded.getResult().observation.goalDistance, 1), "Runtime moves and resets environment");
		std::cout << "All environment tests passed\n";
	} catch (const std::exception& error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
