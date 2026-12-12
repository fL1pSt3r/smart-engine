#include "entity_description.hpp"

namespace engine {
ecs::Entity EntityDescription::create(ecs::World& world) const {
	const auto entity = world.createEntity();
	try {
		// обертка
		for (const auto& component: components) {
			component.add(world, entity);
		}
	} catch (...) {
		world.destroyEntity(entity);
		throw;
	}
	return entity;
}
}
