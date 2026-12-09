#pragma once

#include <vector>

#include "map.hpp"

namespace game {

class Level {
    Map map;
    std::vector<engine::ecs::Entity> robots;

public:
    explicit Level(Map map);
    // Вызывается до запуска Runtime или в его потоке через enqueueBeforeStep().
    void reset(engine::ecs::World& world);
    const std::vector<engine::ecs::Entity>& getRobots() const;
};

}
