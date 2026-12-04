#include "differential_drive.hpp"

#include "ecs/components.hpp"

#include <cmath>
#include <numbers>

namespace engine::systems {

void DifferentialDrive::update(ecs::World& world, const float dt) {
    for (auto [entity, rotation, drive, velocity]
        : world.query<ecs::Rotation, ecs::DifferentialDrive, ecs::Velocity>()) {

        // находим скорость
        const float speed = (drive.leftSpeed + drive.rightSpeed) / 2.0f;

        // находим скорость поворота
        const float angularSpeed = (drive.rightSpeed - drive.leftSpeed) / drive.wheelDistance;

        rotation.angle += angularSpeed * dt;

        // сохраняем угол в пределах одного оборота
        rotation.angle = std::remainder(
            rotation.angle,
            2.0f * std::numbers::pi_v<float>
        );

        // проецируем скорости на оси
        velocity.x = speed * std::cos(rotation.angle);
        velocity.y = speed * std::sin(rotation.angle);
    }
}

}