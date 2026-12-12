#include "textures.hpp"

#include <SDL3/SDL.h>
#include <stdexcept>

namespace engine {
void Textures::DestroyTexture::operator()(SDL_Texture* texture) const noexcept {
	SDL_DestroyTexture(texture);
}

Textures::Textures(SDL_Renderer* renderer) : renderer(renderer) {
	if (!renderer) throw std::invalid_argument("Textures requires a renderer");
}

TextureId Textures::load(const std::filesystem::path& path) {
	const auto key = std::filesystem::absolute(path).lexically_normal().string();
	if (const auto found = cache.find(key); found != cache.end()) return found->second;

	const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(SDL_LoadPNG(key.c_str()),
		SDL_DestroySurface);
	if (!surface) throw std::runtime_error("Cannot load texture '" + key + "': " + SDL_GetError());

	std::unique_ptr<SDL_Texture, DestroyTexture> texture(SDL_CreateTextureFromSurface(renderer, surface.get()));
	if (!texture) throw std::runtime_error("Cannot create texture '" + key + "': " + SDL_GetError());
	if (!SDL_SetTextureBlendMode(texture.get(), SDL_BLENDMODE_BLEND)) {
		throw std::runtime_error("Cannot set texture blend mode '" + key + "': " + SDL_GetError());
	}

	// нулевая текстура как инвалидная будет у нас, поэтому начинаем с 1
	const TextureId id{textures.size() + 1};
	textures.push_back(std::move(texture));
	try {
		cache.emplace(key, id);
	} catch (...) {
		textures.pop_back();
		throw;
	}
	return id;
}

SDL_Texture* Textures::get(TextureId id) const {
	if (id.value == 0 || id.value > textures.size()) throw std::out_of_range("Invalid texture ID");
	return textures[id.value - 1].get();
}
}
