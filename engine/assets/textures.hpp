#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "asset_id.hpp"

struct SDL_Renderer;
struct SDL_Texture;

namespace engine {
class Textures {
	struct DestroyTexture {
		void operator()(SDL_Texture* texture) const noexcept;
	};

	SDL_Renderer* renderer;
	std::vector<std::unique_ptr<SDL_Texture, DestroyTexture> > textures;
	std::unordered_map<std::string, TextureId> cache;

public:
	explicit Textures(SDL_Renderer* renderer);

	TextureId load(const std::filesystem::path& path);

	[[nodiscard]] SDL_Texture* get(TextureId id) const;
};
}
