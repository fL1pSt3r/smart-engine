#pragma once

#include <filesystem>

#include "assets/asset_id.hpp"

namespace engine {
class Assets;
}

namespace game {
// TODO: пока ресурсов немного для более легкой отладки храним их явно переменными, потом в хеш-мапу загоним
// здесь хранятся только id, самими ресурсами владеет engine::Assets.
struct GameAssets {
	engine::TextureId robot;
	engine::TextureId finishFlag;
};

GameAssets loadGameAssets(engine::Assets& assets, const std::filesystem::path& directory);
}
