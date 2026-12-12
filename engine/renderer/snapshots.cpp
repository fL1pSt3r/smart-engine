#include "snapshots.hpp"

#include "ecs/components.hpp"
#include "ecs/world.hpp"

namespace engine {
RenderSnapshot buildRenderSnapshot(ecs::World& world) {
	RenderSnapshot snapshot;

	// Примитивы: точка, линия, прямоугольник, круг
	for (auto [entity, pos, point]: world.query<ecs::Position, ecs::PointVisual>()) {
		snapshot.points.push_back(RenderPoint{.x = pos.x, .y = pos.y, .color = point.color});
	}

	for (auto [entity, visual]: world.query<ecs::LinesVisual>()) {
		for (const auto& line: visual.lines) {
			snapshot.lines.push_back(RenderLine{
				.x1 = line.start.x, .y1 = line.start.y, .x2 = line.end.x, .y2 = line.end.y, .color = line.color
			});
		}
	}

	for (auto [entity, pos, box]: world.query<ecs::Position, ecs::BoxVisual>()) {
		snapshot.boxes.push_back(RenderBox{
			.x = pos.x, .y = pos.y, .halfWidth = box.halfWidth, .halfHeight = box.halfHeight, .color = box.color
		});
	}

	for (auto [entity, pos, circle]: world.query<ecs::Position, ecs::CircleVisual>()) {
		if (world.hasComponent<ecs::SpriteVisual>(entity)) continue;
		snapshot.circles.push_back(RenderCircle{
			.x = pos.x, .y = pos.y, .radius = circle.radius, .color = circle.color
		});
	}

	// Текстуры
	for (auto [entity, pos, sprite]: world.query<ecs::Position, ecs::SpriteVisual>()) {
		const float angle = world.hasComponent<ecs::Rotation>(entity)
			                    ? world.getComponent<ecs::Rotation>(entity).angle
			                    : 0.0f;
		snapshot.sprites.push_back({sprite.texture, pos.x, pos.y, angle, sprite.width, sprite.height, sprite.color});
	}

	// Текст: относительно экрана и относительно мира
	for (auto [entity, pos, text]: world.query<ecs::ScreenPosition, ecs::TextVisual>()) {
		snapshot.texts.push_back({text.text, pos.x, pos.y, text.color, text.scale, true});
	}

	for (auto [entity, pos, text]: world.query<ecs::Position, ecs::TextVisual>()) {
		if (world.hasComponent<ecs::ScreenPosition>(entity)) continue;
		snapshot.texts.push_back({text.text, pos.x, pos.y, text.color, text.scale, false});
	}

	return snapshot;
}
}
