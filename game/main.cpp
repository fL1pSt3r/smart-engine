#include <exception>
#include <iostream>
#include <filesystem>
#include <stdexcept>
#include <SDL3/SDL.h>

#include "assets/assets.hpp"

#include "assets.hpp"
#include "map.hpp"
#include "environment.hpp"
#include "platform/platform.hpp"
#include "renderer/renderer.hpp"
#include "runtime/runtime.hpp"

using namespace engine;

game::ControlState readControl(const Platform& platform) {
	float forward = platform.isKeyDown(Keys::W) - platform.isKeyDown(Keys::S);
	float turn = platform.isKeyDown(Keys::A) - platform.isKeyDown(Keys::D);

	if (platform.hasGamepad() && forward == 0.0f && turn == 0.0f) {
		forward = -platform.getGamepadAxis(GamepadAxis::LeftY);
		turn = -platform.getGamepadAxis(GamepadAxis::LeftX);
	}

	return {.forward = forward, .turn = turn};
}

int main() {
	try {
		Platform platform("Robot Game", 800, 600);
		Renderer renderer(platform);

		Assets assets(renderer);

		const char* basePath = SDL_GetBasePath();
		if (!basePath) throw std::runtime_error(std::string("SDL_GetBasePath: ") + SDL_GetError());
		const auto gameAssets = game::loadGameAssets(assets, std::filesystem::path(basePath) / "assets");

		game::RobotEnvironment environment(game::createDemoMap(gameAssets));
		Runtime runtime(environment.getSimulation());
		runtime.start();

		while (runtime.isRunning() && platform.pollEvents()) {
			const auto input = readControl(platform);

			if (platform.isKeyPressed(Keys::R)) {
				runtime.enqueueBeforeStep([&environment](ecs::World&) {
					environment.reset();
				});
			}

			runtime.setBeforeStep([&environment, input](ecs::World&) {
				environment.setAction(input);
			});

			const auto snapshot = runtime.getSnapshot();

			renderer.clear();
			renderer.drawSnapshot(snapshot, assets);
			renderer.present();
		}

		runtime.stop();
		runtime.rethrowIfFailed();
	} catch (const std::exception& error) {
		std::cerr << error.what() << '\n';
		return 1;
	} catch (...) {
		std::cerr << "Unknown error\n";
		return 1;
	}

	return 0;
}
