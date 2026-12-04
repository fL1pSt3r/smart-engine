//
// Created by Петр Буянов on 21.11.2026.
//

#pragma once

#include "ecs/world.hpp"

namespace engine::systems {

class DifferentialDrive {
public:
    static void update(ecs::World& world, float dt);
};
} // engine
