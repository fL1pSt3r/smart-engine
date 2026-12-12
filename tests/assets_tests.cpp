#include "assets/assets.hpp"
#include "ecs/world.hpp"
#include "platform/platform.hpp"
#include "renderer/renderer.hpp"
#include "renderer/snapshots.hpp"
#include "../game/map.hpp"
#include "../game/environment.hpp"

#include <SDL3/SDL.h>
#include <array>
#include <chrono>
#include <fstream>
#include <iostream>
#include <numbers>
#include <stdexcept>

using namespace engine;

void check(bool condition, const char* message) {
	if (!condition) throw std::runtime_error(message);
}

std::array<Uint8, 4> pixel(SDL_Renderer* renderer, int x, int y) {
	const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer, nullptr),
		SDL_DestroySurface);
	check(image != nullptr, "Read rendered pixels");
	std::array<Uint8, 4> color{};
	check(SDL_ReadSurfacePixel(image.get(), x, y, &color[0], &color[1], &color[2], &color[3]), "Read pixel");
	return color;
}

int main() {
	try {
		Platform platform("Asset tests", 200, 200);
		Renderer renderer(platform);
		Assets assets(renderer);
		const auto path = std::filesystem::path(SDL_GetBasePath()) / "assets/textures/robot.png";
		const auto texture = assets.loadTexture(path);
		check(texture.value != 0, "PNG loaded");
		check(assets.loadTexture(path.parent_path() / "." / path.filename()) == texture, "Normalized path cache");
		auto* native = assets.getTexture(texture);
		float width = 0, height = 0;
		check(SDL_GetTextureSize(native, &width, &height) && width == 96 && height == 96, "PNG dimensions");

		bool missingRejected = false;
		try {
			assets.loadTexture(path.parent_path() / "missing.png");
		} catch (const std::runtime_error& error) {
			missingRejected = std::string(error.what()).find("missing.png") != std::string::npos;
		}
		check(missingRejected, "Missing file error includes path");

		const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
		const auto broken = std::filesystem::temp_directory_path() / ("smart-engine-broken-" +
			std::to_string(stamp) + ".png");
		{ std::ofstream file(broken); file << "not a PNG"; }
		bool brokenRejected = false;
		try {
			assets.loadTexture(broken);
		} catch (const std::runtime_error& error) {
			brokenRejected = std::string(error.what()).find(broken.string()) != std::string::npos;
		}
		std::filesystem::copy_file(path, broken, std::filesystem::copy_options::overwrite_existing);
		const auto repaired = assets.loadTexture(broken);
		std::filesystem::remove(broken);
		check(brokenRejected && repaired != texture, "Broken PNG rejected; same path loads after repair");
		check(assets.getTexture(texture) == native, "Existing texture survives new loads");

		bool invalidRejected = false;
		try { assets.getTexture({}); }
		catch (const std::out_of_range&) { invalidRejected = true; }
		check(invalidRejected, "Invalid ID rejected");

		ecs::World world;
		const auto entity = world.createEntity();
		world.addComponent(entity, ecs::Position{});
		world.addComponent(entity, ecs::CircleVisual{0.25f});
		world.addComponent(entity, ecs::SpriteVisual{texture, 0.5f, 0.5f});
		const auto snapshot = buildRenderSnapshot(world);
		check(snapshot.sprites.size() == 1 && snapshot.circles.empty(), "Sprite replaces circular fallback");
		check(snapshot.sprites[0].angle == 0, "Rotation optional");
		world.addComponent(entity, ecs::Rotation{std::numbers::pi_v<float> / 2});
		const auto rotated = buildRenderSnapshot(world);
		world.getComponent<ecs::Position>(entity).x = 5;
		check(rotated.sprites[0].x == 0 && snapshot.sprites[0].angle == 0, "Snapshots own sprite data");

		auto* nativeRenderer = SDL_GetRendererFromTexture(native);
		renderer.clear();
		renderer.drawSnapshot(snapshot, assets);
		const auto right = pixel(nativeRenderer, 120, 100);
		check(right[0] > 230 && right[1] > 230, "Sprite points right at zero angle");
		check(pixel(nativeRenderer, 51, 51)[0] == 20, "Transparent corner preserves background");
		renderer.clear();
		renderer.drawSnapshot(rotated, assets);
		const auto up = pixel(nativeRenderer, 100, 80);
		check(up[0] > 230 && up[1] > 230, "Positive world rotation turns sprite up");

		const auto label = world.createEntity();
		world.addComponent(label, ecs::Position{1, 2});
		world.addComponent(label, ecs::TextVisual{"World label"});
		check(!buildRenderSnapshot(world).texts[0].screenSpace, "World text uses Position");
		world.addComponent(label, ecs::ScreenPosition{10, 20});
		check(buildRenderSnapshot(world).texts.size() == 1 && buildRenderSnapshot(world).texts[0].screenSpace,
			"ScreenPosition takes priority without duplicate text");

		game::RobotEnvironment environment(game::createDemoMap({.robot = texture}));
		environment.reset();
		check(buildRenderSnapshot(environment.getSimulation().getWorld()).sprites[0].texture == texture,
			"Reset preserves texture ID");
		const auto gameAssets = game::loadGameAssets(assets, path.parent_path().parent_path());
		check(gameAssets.robot == texture, "Game resource loader reuses cached textures");
		const auto finishTexture = gameAssets.finishFlag;
		game::RobotEnvironment withFlag(game::createDemoMap(gameAssets));
		for (int i = 0; i < 2; ++i) {
			withFlag.reset();
			const auto scene = buildRenderSnapshot(withFlag.getSimulation().getWorld());
			check(scene.circles.size() == 1 && scene.circles[0].radius == 0.2f, "Finish circle stays visible");
			check(scene.sprites.size() == 2, "Robot and finish flag survive reset without duplicates");
			bool flagFound = false;
			for (const auto& sprite: scene.sprites) {
				if (sprite.texture == finishTexture) {
					flagFound = sprite.x == 1.3f && sprite.y > 0.8f;
				}
			}
			check(flagFound, "Finish flag placed above goal center");
		}
		std::cout << "Asset and sprite tests passed\n";
	} catch (const std::exception& error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
