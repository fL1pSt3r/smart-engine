#include <algorithm>
#include <cmath>
#include <exception>
#include <iostream>
#include <vector>

#include "ecs/components.hpp"
#include "finish.hpp"
#include "level.hpp"
#include "platform/platform.hpp"
#include "renderer/renderer.hpp"
#include "simulation/simulation.hpp"
#include "systems/movement.hpp"
#include "systems/map.hpp"
#include "renderer/snapshots.hpp"
#include "runtime/runtime.hpp"

using namespace engine;

systems::Map createMap() {
    systems::Map map;

    // границы карты
    map.addWall({{-1.8f, 0.0f}, {0.05f, 1.25f}});
    map.addWall({{1.8f, 0.0f}, {0.05f, 1.25f}});
    map.addWall({{0.0f, -1.2f}, {1.8f, 0.05f}});
    map.addWall({{0.0f, 1.2f}, {1.8f, 0.05f}});

    // препятствия
    for (int row = 0; row < 5; ++row) {
        map.addWall({
            .position = {.x = 0.65f, .y = -0.8f + row * 0.4f},
            .collider = {.halfWidth = 0.12f, .halfHeight = 0.12f}
        });
    }

    // робот
    map.addRobot({
        .position = {.x = -0.8f, .y = -0.4f},
        .radius = 0.1f
    });

    // финиш
    map.addGoal({
        .position = {.x = 1.3f, .y = 0.8f},
        .area = {.radius = 0.2f}
    });

    return map;
}

struct ControlState {
    float x = 0.0f;
    float y = 0.0f;
};

ControlState readControl(const Platform& platform) {
    float x = platform.isKeyDown(Keys::D) - platform.isKeyDown(Keys::A);
    float y = platform.isKeyDown(Keys::W) - platform.isKeyDown(Keys::S);

    // Клавиатура работает и при подключённом геймпаде.
    if (platform.hasGamepad() && x == 0.0f && y == 0.0f) {
        x = platform.getGamepadAxis(GamepadAxis::LeftX);
        y = -platform.getGamepadAxis(GamepadAxis::LeftY);
    }

    const float scale = std::max(1.0f, std::hypot(x, y));
    return ControlState{.x = x / scale, .y = y / scale};
}

void updateRobotControl(ecs::World& world, ecs::Entity robot, const ControlState& control) {
    constexpr float maxSpeed = 0.5f;
    auto& velocity = world.getComponent<ecs::Velocity>(robot);
    if (world.getComponent<ecs::GoalProgress>(robot).reached) {
        velocity = {};
        return;
    }

    velocity.x = control.x * maxSpeed;
    velocity.y = control.y * maxSpeed;
}

int main() {
    try {
        Platform platform("Robot Game", 800, 600);
        Renderer renderer(platform);

        Simulation simulation;

        game::Level level(createMap());
        level.reset(simulation.getWorld());

        simulation.addSystem(systems::Movement::update);
        simulation.addSystem(game::Finish::update);
        Runtime runtime(simulation);
        runtime.start();

        while (runtime.isRunning() && platform.pollEvents()) {
            const auto input = readControl(platform);

            if (platform.isKeyPressed(Keys::R)) {
                runtime.enqueueBeforeStep([&level](ecs::World& world) {
                    level.reset(world);
                });
            }

            runtime.setBeforeStep([&level, input](ecs::World& world) {
                for (const auto robot : level.getRobots()) {
                    updateRobotControl(world, robot, input);
                }
            });

            const auto snapshot = runtime.getSnapshot();

            renderer.clear();
            renderer.drawSnapshot(snapshot);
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
