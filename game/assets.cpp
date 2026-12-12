#include "assets.hpp"

#include "assets/assets.hpp"

namespace game {
GameAssets loadGameAssets(engine::Assets& assets, const std::filesystem::path& directory) {
	return {
		.robot = assets.loadTexture(directory / "textures/robot.png"),
		.finishFlag = assets.loadTexture(directory / "textures/finish.png")
	};
}
}
