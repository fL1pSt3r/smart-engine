#include "lidar.hpp"

#include <cmath>
#include <algorithm>
#include <numbers>

#include "components.hpp"
#include "ecs/world.hpp"
#include "geometry/collision.hpp"



namespace game {
    void Lidar::update(engine::ecs::World &world, const float) {
        auto walls = world.query<engine::ecs::Position, engine::ecs::BoxCollider>();

        for (auto [entity, pos, rot, lid] : world.query<engine::ecs::Position, engine::ecs::Rotation, game::ecs::Lidar>()) {

            lid.distances.assign(lid.rayCount, lid.maxDistance);

            for (std::size_t i = 0; i < lid.rayCount; i++) {

                const float angle = rot.angle + ((2.0f * std::numbers::pi_v<float>) * i) / lid.rayCount;

                engine::ecs::Position end {
                    pos.x + std::cos(angle) * lid.maxDistance,
                    pos.y + std::sin(angle) *  lid.maxDistance
                };


                for (auto [wallEntity, wallPos, box] : walls) {
                    if (wallEntity == entity) {
                        continue;
                    }

                    const auto result = engine::geometry::segmentBoxHit(pos, end, wallPos, box);

                    if (result) {
                        lid.distances[i] = std::min(lid.distances[i], lid.maxDistance * *result);
                    }
                }


            }
        }
    }
}
