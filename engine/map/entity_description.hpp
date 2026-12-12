#pragma once

#include <functional>
#include <typeindex>
#include <type_traits>
#include <utility>
#include <vector>

#include "ecs/world.hpp"

namespace engine {

// для сущностей, у которых совпадает набор компонентов
class EntityDescription {
	struct ComponentDescription {
		// тип компонента, еще нужно чтобы исключить повторное добавление
		std::type_index type;
		// функция, добавляющая компонент с определенными параметрами указанной сущности в указанный мир.
		std::function<void(ecs::World&, ecs::Entity)> add;
	};

	std::vector<ComponentDescription> components;

public:
	template<typename T>
	void add(T component) {
		// контракт на конструктор копирования и конструктор перемещения с noexcept
		static_assert(std::is_copy_constructible_v<T>, "Description components must be copy constructible");
		static_assert(std::is_nothrow_move_assignable_v<T>, "World requires noexcept component move assignment");

		// проверка есть ли такой компонент уже
		const std::type_index type(typeid(T));
		for (const auto& saved: components) {
			if (saved.type == type) throw std::invalid_argument("Component already exists in entity description");
		}

		components.push_back({
			type,
			// определение нашей std::function, добавляющий экземпляр компонента
			[component = std::move(component)]
		(ecs::World& world, ecs::Entity entity) {
				world.addComponent(entity, component);
			}
		});
	}

	ecs::Entity create(ecs::World& world) const;
};
}
