#include "snapshots.hpp"

#include "ecs/components.hpp"
#include "ecs/world.hpp"

namespace engine {

RenderSnapshot buildRenderSnapshot(ecs::World& world) {

    RenderSnapshot snapshot;

    for (auto [entity, pos, box] : world.query<ecs::Position, ecs::BoxVisual>()) {
        snapshot.boxes.push_back(
            RenderBox{
                .x = pos.x,
                .y = pos.y,
                .halfWidth = box.halfWidth,
                .halfHeight = box.halfHeight,
                .color = box.color
            }
        );
    }

    for (auto [entity, visual] : world.query<ecs::LinesVisual>()) {
        for (const auto& line : visual.lines) {
            snapshot.lines.push_back(RenderLine{
                .x1 = line.start.x,
                .y1 = line.start.y,
                .x2 = line.end.x,
                .y2 = line.end.y,
                .color = line.color
            });
        }
    }

    for (auto [entity, pos, point] : world.query<ecs::Position, ecs::PointVisual>()) {
        snapshot.points.push_back(
            RenderPoint{
                .x = pos.x,
                .y = pos.y,
                .color = point.color
            }
        );
    }

    for (auto [entity, pos, circle] : world.query<ecs::Position, ecs::CircleVisual>()) {
        snapshot.circles.push_back(
            RenderCircle{
                .x = pos.x,
                .y = pos.y,
                .radius = circle.radius,
                .color = circle.color
            }
        );
    }

    for (auto [entity, text] : world.query<ecs::TextVisual>()) {
        snapshot.texts.push_back(RenderText{
            .text = text.text,
            .x = text.x,
            .y = text.y,
            .color = text.color,
            .scale = text.scale
        });
    }

    return snapshot;
}

}
