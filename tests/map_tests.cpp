#include "map/map.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace engine;

void check(bool condition, const char* message) {
	if (!condition) throw std::runtime_error(message);
}

// Типы определены вне движка: карта не требует регистрации новых компонентов.
struct Payload {
	std::string name;
	std::vector<int> values;
};

struct Marker {
	int value = 0;
};

struct ThrowOnCopy {
	static inline bool fail = false;

	ThrowOnCopy() = default;
	ThrowOnCopy(const ThrowOnCopy&) {
		if (fail) throw std::runtime_error("Component copy failed");
	}
	ThrowOnCopy(ThrowOnCopy&&) noexcept = default;
	ThrowOnCopy& operator=(ThrowOnCopy&&) noexcept = default;
};

int main() {
	try {
		ecs::World world;
		check(Map{}.create(world).empty(), "Empty map");
		EntityDescription empty;
		check(world.isAlive(empty.create(world)), "Empty entity description");

		EntityDescription description;
		description.add(Payload{"robot", {1, 2, 3}});
		description.add(Marker{7});
		bool duplicateRejected = false;
		try { description.add(Marker{9}); }
		catch (const std::invalid_argument&) { duplicateRejected = true; }
		check(duplicateRejected, "Duplicate component rejected before creation");

		Map map;
		map.add(description);
		const Map copiedMap = map;
		const auto first = map.create(world);
		world.getComponent<Payload>(first[0]).name = "changed";
		world.getComponent<Payload>(first[0]).values[0] = 100;
		const auto second = copiedMap.create(world);
		check(first[0] != second[0], "Repeated creation returns new entities");
		const auto& saved = world.getComponent<Payload>(second[0]);
		check(saved.name == "robot" && saved.values == std::vector<int>{1, 2, 3}, "Blueprint owns initial values");
		check(world.getComponent<Marker>(second[0]).value == 7, "Rejected duplicate preserves original value");

		EntityDescription other;
		other.add(Marker{8});
		map.add(other);
		const auto ordered = map.create(world);
		check(ordered.size() == 2 && world.getComponent<Marker>(ordered[0]).value == 7 &&
			world.getComponent<Marker>(ordered[1]).value == 8, "Creation preserves description order");

		ecs::World failureWorld;
		const auto existing = failureWorld.createEntity();
		failureWorld.addComponent(existing, Marker{42});
		EntityDescription broken;
		broken.add(Marker{1});
		broken.add(ThrowOnCopy{});
		ThrowOnCopy::fail = true;
		bool failed = false;
		try { broken.create(failureWorld); }
		catch (const std::runtime_error&) { failed = true; }
		check(failed, "Component copy error propagated");
		int count = 0;
		for (auto [entity, marker]: failureWorld.query<Marker>()) {
			check(entity == existing && marker.value == 42, "Only preexisting entity remains");
			++count;
		}
		check(count == 1, "Partially created entity removed");

		Map failingMap;
		ThrowOnCopy::fail = false;
		failingMap.add(other);
		failingMap.add(broken);
		ThrowOnCopy::fail = true;
		failed = false;
		try { failingMap.create(failureWorld); }
		catch (const std::runtime_error&) { failed = true; }
		check(failed, "Map creation error propagated");
		count = 0;
		for (auto [entity, marker]: failureWorld.query<Marker>()) {
			check(entity == existing && marker.value == 42, "Only preexisting entity remains");
			++count;
		}
		check(count == 1 && failureWorld.getComponent<Marker>(existing).value == 42,
			"Failed map removes its entities and preserves existing world");
		ThrowOnCopy::fail = false;
		check(failingMap.create(failureWorld).size() == 2, "Map reusable after failed creation");
		std::cout << "All map tests passed\n";
	} catch (const std::exception& error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
