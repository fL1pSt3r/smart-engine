#include "control.hpp"

#include <algorithm>
#include <cmath>

#include "components.hpp"
#include "ecs/components.hpp"

namespace game {

void updateRobotControl(engine::ecs::World& world, engine::ecs::Entity robot, const ControlState& control) {
    auto& drive = world.getComponent<engine::ecs::DifferentialDrive>(robot);

    if (world.getComponent<ecs::GoalProgress>(robot).reached) {

        drive.leftSpeed = 0.0f;
        drive.rightSpeed = 0.0f;
        world.getComponent<engine::ecs::Velocity>(robot) = {};
        return;
    }

    constexpr float maxWheelSpeed = 0.5f;

    const float left = control.forward - control.turn;
    const float right = control.forward + control.turn;
    const float scale = std::max({1.0f, std::abs(left), std::abs(right)});

    drive.leftSpeed = left / scale * maxWheelSpeed;
    drive.rightSpeed = right / scale * maxWheelSpeed;
}

}
