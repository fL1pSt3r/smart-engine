#include "map.hpp"
#include "environment.hpp"

#include <exception>
#include <iostream>

int main() {
	try {
		game::RobotEnvironment environment(game::createDemoMap());
		auto observation = environment.reset();
		float totalReward = 0.0f;
		while (!environment.getResult().terminated && !environment.getResult().truncated) {
			// простейший водитель для проверки интерфейса, без обучения и обхода стен.
			game::ControlState action;
			if (observation.goalAngle > 0.1f) {
				action.turn = 1.0f;
			} else if (observation.goalAngle < -0.1f) {
				action.turn = -1.0f;
			} else {
				action.forward = 1.0f;
			}
			const auto result = environment.step(action);
			totalReward += result.reward;
			observation = result.observation;
		}
		const auto& result = environment.getResult();
		std::cout << "reason=" << (result.terminated ? "goal_reached" : "step_limit")
			<< " steps=" << result.steps << " reward=" << totalReward
			<< " distance=" << result.observation.goalDistance << '\n';
	} catch (const std::exception& error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
