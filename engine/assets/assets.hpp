#pragma once

#include "textures.hpp"

namespace engine {
// Assets живет меньше Renderer
class Renderer;

class Assets {
	Textures textures;

public:
	explicit Assets(const Renderer& renderer);

	Assets(const Assets&) = delete;

	Assets& operator=(const Assets&) = delete;

	TextureId loadTexture(const std::filesystem::path& path);

	SDL_Texture* getTexture(TextureId id) const;
};
}
