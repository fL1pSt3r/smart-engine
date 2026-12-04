//
// Created by Петр Буянов on 04.12.2026.
//

#pragma once
#include <vector>

#include "ecs/components.hpp"
#include "ecs/world.hpp"

namespace engine::systems {
class Map {
public:

    struct WallDescription {
        ecs::Position position;
        ecs::BoxCollider collider;
        ecs::BoxVisual visual{collider.halfWidth, collider.halfHeight, {255, 80, 80, 255}};
    };

    struct RobotDescription {
        ecs::Position position;
        float radius = 0.1f;
        ecs::CircleVisual visual{radius, {80, 220, 255, 255}};
    };

    struct GoalDescription {
        ecs::Position position;
        ecs::GoalArea area;
        ecs::CircleVisual visual{area.radius, {80, 220, 100, 255}};
    };

    void addWall(const WallDescription& wall);
    void addRobot(const RobotDescription& robot);
    void addGoal(const GoalDescription& goal);

    std::vector<ecs::Entity> create(ecs::World &world) const;
private:
    std::vector<WallDescription> walls;
    std::vector<RobotDescription> robots;
    std::vector<GoalDescription> goals;
};

} // engine::systems
