#include "geometry/collision.hpp"
#include "systems/movement.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace engine;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

bool near(float actual, float expected) {
    return std::abs(actual - expected) < 1e-5f;
}

int main() {
    try {
        const ecs::Position origin{};
        const ecs::BoxCollider box{1.0f, 1.0f};
        const ecs::CircleCollider circle{0.5f};
        auto hit = [&](ecs::Position start, ecs::Position end) {
            return geometry::movingCircleBoxHit(start, end, circle, origin, box);
        };

        for (float sign : {-1.0f, 1.0f}) {
            const auto horizontal = hit({sign * 3.0f, 0.0f}, {0.0f, 0.0f});
            const auto vertical = hit({0.0f, sign * 3.0f}, {0.0f, 0.0f});
            check(horizontal && near(*horizontal, 0.5f), "Horizontal face");
            check(vertical && near(*vertical, 0.5f), "Vertical face");
            check(!hit({sign * 1.5f, 0.0f}, {sign * 3.0f, 0.0f}), "Leave face");
            check(!hit({sign * 1.5f, 0.0f}, {sign * 1.5f, 3.0f}), "Along face");
            const auto inward = hit({sign * 1.5f, 0.0f}, {0.0f, 0.0f});
            check(inward && near(*inward, 0.0f), "Move into touching face");
        }

        for (float x : {-1.0f, 1.0f}) {
            for (float y : {-1.0f, 1.0f}) {
                const auto corner = hit({x * 3.0f, y * 3.0f}, origin);
                const float expected = (2.0f - 0.5f / std::sqrt(2.0f)) / 3.0f;
                check(corner && near(*corner, expected), "Rounded corner contact");
                check(!hit({x * 1.49f, y * 1.49f}, {x * 1.4f, y * 1.4f}), "Corner clearance");
                const ecs::Position touching{x * 1.3f, y * 1.4f};
                check(!hit(touching, {x * 2.0f, y * 2.0f}), "Leave touching corner");
                const auto inward = hit(touching, origin);
                check(inward && near(*inward, 0.0f), "Move into touching corner");
            }
        }

        check(!hit({-3.0f, 1.5f}, {3.0f, 1.5f}), "Tangent path");
        check(!hit({-3.0f, 2.0f}, {3.0f, 2.0f}), "Miss wall");
        check(!hit({-3.0f, 0.0f}, {-3.0f, 0.0f}), "Stationary circle");
        const auto endpoint = hit({-3.0f, 0.0f}, {-1.5f, 0.0f});
        check(endpoint && near(*endpoint, 1.0f), "Contact at end of path");
        const auto fast = hit({-100.0f, 0.0f}, {100.0f, 0.0f});
        check(fast && near(*fast, 98.5f / 200.0f), "No tunneling at high speed");
        const auto overlap = hit(origin, {3.0f, 0.0f});
        check(overlap && near(*overlap, 0.0f), "Initial overlap blocks movement");

        const ecs::BoxCollider movingBox{0.5f, 0.25f};
        auto boxHit = [&](ecs::Position start, ecs::Position end) {
            return geometry::movingBoxBoxHit(start, end, movingBox, origin, box);
        };
        for (float sign : {-1.0f, 1.0f}) {
            const auto horizontal = boxHit({sign * 3.0f, 0.0f}, origin);
            const auto vertical = boxHit({0.0f, sign * 3.0f}, origin);
            check(horizontal && near(*horizontal, 0.5f), "Box horizontal face");
            check(vertical && near(*vertical, 1.75f / 3.0f), "Box vertical face");
            check(!boxHit({sign * 1.5f, 0.0f}, {sign * 2.0f, 0.0f}), "Box leaves face");
            check(!boxHit({sign * 1.5f, 0.0f}, {sign * 1.5f, 3.0f}), "Box slides along face");
            const auto inward = boxHit({sign * 1.5f, 0.0f}, origin);
            check(inward && near(*inward, 0.0f), "Box moves into touching face");
            for (float ySign : {-1.0f, 1.0f}) {
                const auto corner = boxHit({sign * 3.0f, ySign * 2.5f}, origin);
                check(corner && near(*corner, 0.5f), "Box corner approach");
                const ecs::Position touch{sign * 1.5f, ySign * 1.25f};
                check(!boxHit(touch, {sign * 2.0f, ySign * 2.0f}), "Box leaves corner");
                check(!boxHit(touch, {sign * 1.5f, 0.0f}), "Box corner edge sliding");
                const auto cornerInward = boxHit(touch, origin);
                check(cornerInward && near(*cornerInward, 0.0f), "Box enters corner");
            }
        }
        check(!boxHit({-3.0f, 1.25f}, {3.0f, 1.25f}), "Box tangent sweep");
        check(!boxHit({-2.0f, 0.75f}, {-1.0f, 1.75f}), "Box isolated corner grazing");
        check(!boxHit({-3.0f, 2.0f}, {3.0f, 2.0f}), "Box misses wall");
        check(!boxHit({-3.0f, 0.0f}, {-3.0f, 0.0f}), "Stationary box");
        const auto boxEnd = boxHit({-3.0f, 0.0f}, {-1.5f, 0.0f});
        check(boxEnd && near(*boxEnd, 1.0f), "Box contact at path end");
        const auto boxFast = boxHit({-100.0f, 0.0f}, {100.0f, 0.0f});
        check(boxFast && near(*boxFast, 98.5f / 200.0f), "Box high speed sweep");
        const auto boxOverlap = boxHit(origin, {3.0f, 0.0f});
        check(boxOverlap && near(*boxOverlap, 0.0f), "Box initial overlap");
        const auto translated = geometry::movingBoxBoxHit({7.0f, 5.0f}, {10.0f, 5.0f},
                                                          movingBox, {10.0f, 5.0f}, box);
        check(translated && near(*translated, 0.5f), "Translated boxes");

        ecs::World boxWorld;
        const auto movingEntity = boxWorld.createEntity();
        boxWorld.addComponent(movingEntity, ecs::Position{-3.0f, 0.0f});
        boxWorld.addComponent(movingEntity, ecs::Velocity{100.0f, 0.0f});
        boxWorld.addComponent(movingEntity, movingBox);
        for (float wallX : {5.0f, 0.0f}) {
            const auto wall = boxWorld.createEntity();
            boxWorld.addComponent(wall, ecs::Position{wallX, 0.0f});
            boxWorld.addComponent(wall, box);
        }
        systems::Movement::update(boxWorld, 1.0f);
        auto& boxPosition = boxWorld.getComponent<ecs::Position>(movingEntity);
        auto& boxVelocity = boxWorld.getComponent<ecs::Velocity>(movingEntity);
        check(near(boxPosition.x, -1.5f) && near(boxVelocity.x, 0.0f), "Moving box nearest wall");
        boxVelocity = {-1.0f, 0.0f};
        systems::Movement::update(boxWorld, 0.1f);
        check(near(boxPosition.x, -1.6f), "Moving box leaves collision");

        ecs::World world;
        auto addWall = [&](float x) {
            const auto wall = world.createEntity();
            world.addComponent(wall, ecs::Position{x, 0.0f});
            world.addComponent(wall, box);
        };
        addWall(5.0f); // Дальняя стена намеренно добавлена первой.
        addWall(0.0f);
        const auto robot = world.createEntity();
        world.addComponent(robot, ecs::Position{-3.0f, 0.0f});
        world.addComponent(robot, ecs::Velocity{100.0f, 0.0f});
        world.addComponent(robot, circle);
        systems::Movement::update(world, 1.0f);
        auto& position = world.getComponent<ecs::Position>(robot);
        auto& velocity = world.getComponent<ecs::Velocity>(robot);
        check(near(position.x, -1.5f) && near(velocity.x, 0.0f), "Nearest wall and stop");
        velocity = {-1.0f, 0.0f};
        systems::Movement::update(world, 0.1f);
        check(near(position.x, -1.6f), "Movement away after collision");

        const auto point = world.createEntity();
        world.addComponent(point, ecs::Position{-3.0f, 0.0f});
        world.addComponent(point, ecs::Velocity{100.0f, 0.0f});
        world.addComponent(point, ecs::PointCollider{});
        systems::Movement::update(world, 1.0f);
        check(near(world.getComponent<ecs::Position>(point).x, -1.0f), "Point collider regression");

        std::cout << "All collision tests passed (faces, corners, contact, high speed, Movement)\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
