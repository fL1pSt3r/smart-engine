#pragma once

#include <vector>

#include "map.hpp"

namespace game {
// уровень владеет картой и роботами, миром НЕ владеет, но управляет
class Level {
	engine::Map map;
	std::vector<engine::ecs::Entity> robots;

public:
	explicit Level(engine::Map map);

	// вызывается до запуска Runtime или в его потоке через enqueueBeforeStep(), т.к. создается новый мир.
	void reset(engine::ecs::World& world);

	[[nodiscard]] const std::vector<engine::ecs::Entity>& getRobots() const;
};
}
