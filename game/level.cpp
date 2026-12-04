#include "level.hpp"

#include <utility>

namespace game {

Level::Level(engine::systems::Map map) : map(std::move(map)) {}

void Level::reset(engine::ecs::World& world) {
    world = engine::ecs::World{};
    robots = map.create(world);
}

const std::vector<engine::ecs::Entity>& Level::getRobots() const {
    return robots;
}

}
