//
// Created by Петр Буянов on 04.12.2026.
//

#pragma once
#include <vector>

#include "ecs/components.hpp"
#include "components.hpp"
#include "ecs/world.hpp"

namespace game {
class Map {
public:

    struct WallDescription {
        engine::ecs::Position position;
        engine::ecs::BoxCollider collider;
        engine::ecs::BoxVisual visual{collider.halfWidth, collider.halfHeight, {255, 80, 80, 255}};
    };

    struct RobotDescription {
        engine::ecs::Position position;
        float radius = 0.1f;
        engine::ecs::CircleVisual visual{radius, {80, 220, 255, 255}};
    };

    struct GoalDescription {
        engine::ecs::Position position;
        ecs::GoalArea area;
        engine::ecs::CircleVisual visual{area.radius, {80, 220, 100, 255}};
    };

    void addWall(const WallDescription& wall);
    void addRobot(const RobotDescription& robot);
    void addGoal(const GoalDescription& goal);

    std::vector<engine::ecs::Entity> create(engine::ecs::World &world) const;
private:
    std::vector<WallDescription> walls;
    std::vector<RobotDescription> robots;
    std::vector<GoalDescription> goals;
};

} // game
