//
// Created by Петр Буянов on 04.12.2026.
//

#include "map.hpp"

#include "ecs/world.hpp"
#include "components.hpp"


namespace game {

    void Map::addWall(const WallDescription& wall) {
        walls.push_back(wall);
    }

    void Map::addRobot(const RobotDescription& robot) {
        robots.push_back(robot);
    }

    void Map::addGoal(const GoalDescription& goal) {
        goals.push_back(goal);
    }

    std::vector<engine::ecs::Entity> Map::create(engine::ecs::World& world) const {
        for (const auto& wall : walls) {
            const auto entity = world.createEntity();
            world.addComponent(entity, wall.position);
            world.addComponent(entity, wall.collider);
            world.addComponent(entity, wall.visual);
        }

        for (const auto& goal : goals) {
            const auto entity = world.createEntity();
            world.addComponent(entity, goal.position);
            world.addComponent(entity, goal.area);
            world.addComponent(entity, goal.visual);
        }

        std::vector<engine::ecs::Entity> createdRobots;
        createdRobots.reserve(robots.size());

        for (const auto& robot : robots) {
            const auto entity = world.createEntity();
            world.addComponent(entity, robot.position);
            world.addComponent(entity, engine::ecs::Velocity{});
            world.addComponent(entity, game::ecs::GoalProgress{});
            world.addComponent(entity, game::ecs::Lidar{});
            world.addComponent(entity, engine::ecs::Rotation{});
            world.addComponent(entity, engine::ecs::LinesVisual{});
            world.addComponent(entity, engine::ecs::DifferentialDrive{});
            world.addComponent(entity, engine::ecs::CircleCollider{.radius = robot.radius});
            world.addComponent(entity, robot.visual);

            createdRobots.push_back(entity);
        }

        return createdRobots;
    }

}
