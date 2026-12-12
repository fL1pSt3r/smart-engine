#include "assets.hpp"

#include "renderer/renderer.hpp"

namespace engine {
// на будущее сюда закинул
Assets::Assets(const Renderer& renderer) : textures(renderer.renderer) {
}

TextureId Assets::loadTexture(const std::filesystem::path& path) {
	return textures.load(path);
}

SDL_Texture* Assets::getTexture(TextureId id) const {
	return textures.get(id);
}
}
