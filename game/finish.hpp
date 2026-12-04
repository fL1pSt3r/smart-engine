#pragma once

#include "ecs/world.hpp"

namespace game {

struct FinishMessage {};

class Finish {
public:
    static void update(engine::ecs::World& world, float dt);
};

}
