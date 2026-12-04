#include "finish.hpp"

#include <cmath>

#include "ecs/components.hpp"

namespace game {

void Finish::update(engine::ecs::World& world, float) {
    using namespace engine;

    bool reached = false;
    auto goals = world.query<ecs::Position, ecs::GoalArea>();

    for (auto [entity, pos, circle, velocity, progress] :
         world.query<ecs::Position, ecs::CircleCollider, ecs::Velocity, ecs::GoalProgress>()) {
        if (progress.reached) {
            reached = true;
            velocity = {};
            continue;
        }

        for (auto [goalEntity, goalPos, area] : goals) {
            const float distance = std::hypot(pos.x - goalPos.x, pos.y - goalPos.y);

            // Успех, когда весь корпус находится внутри области финиша.
            if (distance + circle.radius <= area.radius) {
                progress.reached = true;
                reached = true;
                velocity = {};
                break;
            }
        }
    }

    if (!reached) return;

    auto messages = world.query<FinishMessage>();
    if (!messages.empty()) return;

    const auto message = world.createEntity();
    world.addComponent(message, FinishMessage{});
    world.addComponent(message, ecs::TextVisual{
        .text = "Goal reached",
        .x = 16.0f,
        .y = 16.0f,
        .color = {255, 255, 255, 255},
        .scale = 2.0f
    });
}

}
