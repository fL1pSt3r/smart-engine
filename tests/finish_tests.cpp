#include "../game/finish.hpp"
#include "../game/level.hpp"
#include "runtime/runtime.hpp"

#include <chrono>
#include <thread>
#include "renderer/snapshots.hpp"
#include "simulation/simulation.hpp"
#include "../game/map.hpp"
#include "systems/movement.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace engine;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void checkPosition(ecs::Position position, float radius, bool expected) {
    ecs::World world;
    game::Map map;
    map.addGoal({{0.0f, 0.0f}, {0.5f}});
    map.addRobot({position, radius});
    const auto robots = map.create(world);
    game::Finish::update(world, 0.0f);
    check(world.getComponent<game::ecs::GoalProgress>(robots[0]).reached == expected,
          "Whole body must fit in circular goal");
    check((buildRenderSnapshot(world).texts.size() == 1) == expected, "Result must reach snapshot");
}

int main() {
    try {
        checkPosition({0.0f, 0.0f}, 0.25f, true);
        checkPosition({0.25f, 0.0f}, 0.25f, true); // Точная граница.
        checkPosition({0.2501f, 0.0f}, 0.25f, false);
        checkPosition({0.4f, 0.0f}, 0.25f, false); // Только часть корпуса внутри.
        checkPosition({0.4f, 0.4f}, 0.1f, false); // Угол квадрата за пределами круга.
        checkPosition({0.0f, 0.0f}, 0.75f, false); // Робот больше финиша.
        checkPosition({0.0f, 0.0f}, 0.5f, true);

        Simulation simulation;
        auto& world = simulation.getWorld();
        game::Map map;
        map.addGoal({{-5.0f, -5.0f}, {0.5f}});
        map.addGoal({{0.0f, 0.0f}, {0.5f}});
        map.addRobot({{-0.3f, 0.0f}, 0.25f});
        map.addRobot({{2.0f, 0.0f}, 0.25f});
        const auto robots = map.create(world);
        auto& velocity = world.getComponent<ecs::Velocity>(robots[0]);
        velocity = {6.0f, 0.0f};
        simulation.addSystem(systems::Movement::update);
        simulation.addSystem(game::Finish::update);
        simulation.step();
        check(world.getComponent<game::ecs::GoalProgress>(robots[0]).reached,
              "Finish checked after movement; goal must not block robot");
        check(!world.getComponent<game::ecs::GoalProgress>(robots[1]).reached, "Independent robot results");
        check(velocity.x == 0.0f && velocity.y == 0.0f, "Stop on finish");
        const auto stopped = world.getComponent<ecs::Position>(robots[0]);
        simulation.step();
        check(world.getComponent<ecs::Position>(robots[0]).x == stopped.x, "Stay stopped next step");
        check(world.getComponent<game::ecs::GoalProgress>(robots[0]).reached, "Persistent success");

        for (auto [entity, pos, area] : world.query<ecs::Position, game::ecs::GoalArea>()) {
            check(!world.hasComponent<ecs::CircleCollider>(entity)
                  && !world.hasComponent<ecs::BoxCollider>(entity), "Non-blocking goal");
            const auto& visual = world.getComponent<ecs::CircleVisual>(entity);
            check(visual.radius == area.radius, "Visual matches circular goal");
        }
        const auto snapshot = buildRenderSnapshot(world);
        check(snapshot.texts.size() == 1 && snapshot.texts[0].text == "Goal reached", "Finish text in snapshot");
        check(snapshot.circles.size() == 4, "Goals and robots visible");
        check(snapshot.circles[0].color.g == 220, "Goal rendered below robot");

        ecs::World empty;
        game::Map noGoals;
        noGoals.addRobot({{0.0f, 0.0f}, 0.25f});
        const auto alone = noGoals.create(empty);
        game::Finish::update(empty, 0.0f);
        check(!empty.getComponent<game::ecs::GoalProgress>(alone[0]).reached, "No goal means no success");
        check(buildRenderSnapshot(empty).texts.empty(), "No success message before finish");
        // Тексты копируются в снапшот без зависимости от игрового состояния.
        const auto label = empty.createEntity();
        empty.addComponent(label, ecs::TextVisual{"Any text", 30.0f, 50.0f, {10, 20, 30, 200}, 3.0f});
        const auto textSnapshot = buildRenderSnapshot(empty);
        auto& text = empty.getComponent<ecs::TextVisual>(label);
        text.text = "Changed";
        text.x = 100.0f;
        check(textSnapshot.texts.size() == 1 && textSnapshot.texts[0].text == "Any text",
              "Snapshot owns its text");
        check(textSnapshot.texts[0].x == 30.0f && textSnapshot.texts[0].y == 50.0f
              && textSnapshot.texts[0].scale == 3.0f && textSnapshot.texts[0].color.a == 200,
              "Text render parameters");

        game::Map resetMap;
        resetMap.addWall({{-3.0f, 0.0f}, {0.1f, 1.0f}});
        resetMap.addGoal({{0.0f, 0.0f}, {0.5f}});
        resetMap.addRobot({{-1.0f, 0.0f}, 0.25f});
        game::Level level(resetMap);
        level.reset(world);
        auto robot = level.getRobots()[0];
        world.getComponent<ecs::Position>(robot) = {};
        game::Finish::update(world, 0.0f);
        game::Finish::update(world, 0.0f);
        check(buildRenderSnapshot(world).texts.size() == 1, "No duplicate finish text");
        for (int i = 0; i < 10; ++i) {
            level.reset(world);
            robot = level.getRobots()[0];
            check(world.getComponent<ecs::Position>(robot).x == -1.0f, "Initial position restored");
            const auto v = world.getComponent<ecs::Velocity>(robot);
            check(v.x == 0.0f && v.y == 0.0f, "Initial velocity restored");
            check(!world.getComponent<game::ecs::GoalProgress>(robot).reached, "Finish state reset");
            const auto fresh = buildRenderSnapshot(world);
            check(fresh.texts.empty() && fresh.boxes.size() == 1 && fresh.circles.size() == 2,
                  "Restart removes text without duplicating scene");
            world.getComponent<ecs::Velocity>(robot) = {1.0f, 0.0f};
            systems::Movement::update(world, 0.1f);
            check(world.getComponent<ecs::Position>(robot).x > -1.0f, "Can move after restart");
        }

        // Однократные команды не теряются при обновлениях непрерывного управления.
        Simulation queuedSimulation;
        int resets = 0;
        int controls = 0;
        level.reset(queuedSimulation.getWorld());
        queuedSimulation.getWorld().getComponent<ecs::Position>(level.getRobots()[0]).x = 5.0f;
        {
            Runtime runtime(queuedSimulation);
            runtime.enqueueBeforeStep([&](ecs::World& target) { level.reset(target); ++resets; });
            runtime.enqueueBeforeStep([&](ecs::World&) { ++resets; });
            for (int i = 0; i < 10; ++i) {
                runtime.setBeforeStep([&](ecs::World&) { ++controls; });
            }
            runtime.start();
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
            while (runtime.getSnapshot().circles.back().x != -1.0f
                   && std::chrono::steady_clock::now() < deadline) {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            runtime.stop();
            runtime.rethrowIfFailed();
        }
        check(resets == 2 && controls >= 1, "Commands executed once before control");
        check(queuedSimulation.getWorld().getComponent<ecs::Position>(level.getRobots()[0]).x == -1.0f,
              "Restart applied in simulation thread");
        std::cout << "All finish tests passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
