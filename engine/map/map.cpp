#include "map.hpp"

#include <utility>

namespace engine {
void Map::add(EntityDescription entity) {
	entities.push_back(std::move(entity));
}

std::vector<ecs::Entity> Map::create(ecs::World& world) const {
	std::vector<ecs::Entity> created;
	created.reserve(entities.size());
	try {
		// добавляем все это в наш мир
		for (const auto& entity: entities) {
			created.push_back(entity.create(world));
		}
	} catch (...) {
		for (auto it = created.rbegin(); it != created.rend(); ++it) {
			world.destroyEntity(*it);
		}
		throw;
	}
	return created;
}
}
