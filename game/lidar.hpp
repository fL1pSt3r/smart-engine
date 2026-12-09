//
// Created by Петр Буянов on 09.12.2026.
//

#pragma once
#include "ecs/world.hpp"

namespace game {
class Lidar {
public:
    static void update(engine::ecs::World& world, float dt);
};
} // game
