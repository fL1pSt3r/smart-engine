#pragma once

#include "ecs/world.hpp"

namespace game {

struct ControlState {
    float forward = 0.0f;
    float turn = 0.0f; // положительное - влево, отрицательное - вправо
};

void updateRobotControl(engine::ecs::World& world, engine::ecs::Entity robot, const ControlState& control);

}
