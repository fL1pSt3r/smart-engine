#pragma once

#include <cstddef>

namespace engine {
struct TextureId {
	std::size_t value = 0;

	bool operator==(const TextureId&) const = default;
	[[nodiscard]] bool isValid() const { return value != 0; }
};
}
