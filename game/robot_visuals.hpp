#pragma once

#include "ecs/world.hpp"

namespace game {

class RobotVisuals {
public:
    static void update(engine::ecs::World& world, float dt);
};

}
