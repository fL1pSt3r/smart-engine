#include <exception>
#include <iostream>
#include <vector>

#include "ecs/components.hpp"
#include "finish.hpp"
#include "control.hpp"
#include "robot_visuals.hpp"
#include "systems/differential_drive.hpp"
#include "level.hpp"
#include "lidar.hpp"
#include "platform/platform.hpp"
#include "renderer/renderer.hpp"
#include "simulation/simulation.hpp"
#include "systems/movement.hpp"
#include "map.hpp"
#include "renderer/snapshots.hpp"
#include "runtime/runtime.hpp"

using namespace engine;

game::Map createMap() {
    game::Map map;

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

        Simulation simulation;

        game::Level level(createMap());
        level.reset(simulation.getWorld());

        simulation.addSystem(systems::DifferentialDrive::update);
        simulation.addSystem(systems::Movement::update);
        simulation.addSystem(game::Finish::update);
        simulation.addSystem(game::Lidar::update);
        simulation.addSystem(game::RobotVisuals::update);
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
                    game::updateRobotControl(world, robot, input);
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
