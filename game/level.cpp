#include "level.hpp"

#include <utility>

namespace game {
Level::Level(engine::Map map) : map(std::move(map)) {
}

void Level::reset(engine::ecs::World& world) {
	engine::ecs::World freshWorld;
	const auto entities = map.create(freshWorld);

	std::vector<engine::ecs::Entity> freshRobots;
	for (const auto entity: entities) {
		if (freshWorld.hasComponent<ecs::Robot>(entity)) freshRobots.push_back(entity);
	}

	// мир – место, где хранится карта. при этом у нас карте получается так, что создаются роботы
	// поэтому легче создать новый мир, чтобы полноценно все состояния перезапустить.
	world = std::move(freshWorld);
	robots = std::move(freshRobots);
}

const std::vector<engine::ecs::Entity>& Level::getRobots() const {
	return robots;
}
}
