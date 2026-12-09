#include "finish.hpp"

#include <cmath>

#include "ecs/components.hpp"
#include "components.hpp"

namespace game {

void Finish::update(engine::ecs::World& world, float) {

    bool reached = false;
    auto goals = world.query<engine::ecs::Position, ecs::GoalArea>();

    for (auto [entity, pos, circle, velocity, progress] :
         world.query<engine::ecs::Position, engine::ecs::CircleCollider, engine::ecs::Velocity, ecs::GoalProgress>()) {
        if (!progress.reached) {
            for (auto [goalEntity, goalPos, area] : goals) {
                const float distance = std::hypot(pos.x - goalPos.x, pos.y - goalPos.y);

                // успех, когда весь корпус находится внутри области финиша.
                if (distance + circle.radius <= area.radius) {
                    progress.reached = true;
                    break;
                }
            }
        }

        if (progress.reached) {
            reached = true;
            velocity = {};
            if (world.hasComponent<engine::ecs::DifferentialDrive>(entity)) {
                auto& drive = world.getComponent<engine::ecs::DifferentialDrive>(entity);
                drive.leftSpeed = 0.0f;
                drive.rightSpeed = 0.0f;
            }
        }
    }

    if (!reached) return;

    auto messages = world.query<FinishMessage>();
    if (!messages.empty()) return;

    const auto message = world.createEntity();
    world.addComponent(message, FinishMessage{});
    world.addComponent(message, engine::ecs::TextVisual{
        .text = "Goal reached",
        .x = 16.0f,
        .y = 16.0f,
        .color = {255, 255, 255, 255},
        .scale = 2.0f
    });
}

}
