#include "robot_visuals.hpp"

#include <cmath>
#include <numbers>

#include "components.hpp"
#include "ecs/components.hpp"

namespace game {

void RobotVisuals::update(engine::ecs::World& world, float) {
    for (auto [entity, pos, rotation, circle, lidar, visual] :
         world.query<engine::ecs::Position, engine::ecs::Rotation,
                     engine::ecs::CircleVisual, ecs::Lidar, engine::ecs::LinesVisual>()) {
        visual.lines.clear();
        for (std::size_t i = 0; i < lidar.distances.size(); ++i) {
            const float angle = rotation.angle
                + 2.0f * std::numbers::pi_v<float> * i / lidar.rayCount;
            visual.lines.push_back({pos,
                {pos.x + std::cos(angle) * lidar.distances[i],
                 pos.y + std::sin(angle) * lidar.distances[i]},
                {80, 220, 100, 255}});
        }

        // направление корпуса выступает за края
        const float length = circle.radius * 1.5f;
        visual.lines.push_back({pos,

    {pos.x + std::cos(rotation.angle) * length,
             pos.y + std::sin(rotation.angle) * length},
            {255, 255, 255, 255}
        }
            );
    }
}

}
