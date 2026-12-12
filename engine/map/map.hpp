#pragma once

#include "entity_description.hpp"

namespace engine {
class Map {
	// карта хранит описания сущностей
	std::vector<EntityDescription> entities;

public:
	void add(EntityDescription entity);

	std::vector<ecs::Entity> create(ecs::World& world) const;
};
}
