#include "collision.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace engine::geometry {
    namespace {
        struct BoundingBox {
            float left;
            float right;
            float bottom;
            float top;

            [[nodiscard]] bool contains(const ecs::Position& point) const {
                return point.x >= left && point.x <= right &&
                       point.y >= bottom && point.y <= top;
            }
        };

        BoundingBox getBounds(const ecs::Position& position, const ecs::BoxCollider& box) {
            return {
                .left = position.x - box.halfWidth,
                .right = position.x + box.halfWidth,
                .bottom = position.y - box.halfHeight,
                .top = position.y + box.halfHeight
            };
        }

        std::optional<float> intersectSegment(const ecs::Position& start,
                                             const ecs::Position& end,
                                             const BoundingBox& bounds) {
            float tEnter = 0.0f;
            float tExit = 1.0f;

            // каждая ось сужает допустимый интервал движения.
            auto checkAxis = [&](float origin, float delta, float min, float max) {
                if (delta == 0.0f) {
                    return origin >= min && origin <= max;
                }

                float t1 = (min - origin) / delta;
                float t2 = (max - origin) / delta;
                if (t1 > t2) {
                    std::swap(t1, t2);
                }

                tEnter = std::max(tEnter, t1);
                tExit = std::min(tExit, t2);
                return tEnter <= tExit;
            };

            if (!checkAxis(start.x, end.x - start.x, bounds.left, bounds.right) ||
                !checkAxis(start.y, end.y - start.y, bounds.bottom, bounds.top)) {
                return std::nullopt;
            }

            return tEnter;
        }
    }

    bool containsPoint(const ecs::Position& point,
                       const ecs::Position& boxPosition,
                       const ecs::BoxCollider& box) {
        return getBounds(boxPosition, box).contains(point);
    }

    std::optional<float> segmentBoxHit(const ecs::Position& start,
                                      const ecs::Position& end,
                                      const ecs::Position& boxPosition,
                                      const ecs::BoxCollider& box) {
        return intersectSegment(start, end, getBounds(boxPosition, box));
    }

    std::optional<float> blockingSegmentBoxHit(const ecs::Position& start,
                                              const ecs::Position& end,
                                              const ecs::Position& boxPosition,
                                              const ecs::BoxCollider& box) {
        const auto bounds = getBounds(boxPosition, box);
        const float dx = end.x - start.x;
        const float dy = end.y - start.y;

        // касание в начале не блокирует уход наружу или движение вдоль границы.
        if (bounds.contains(start) &&
            ((start.x == bounds.left && dx <= 0.0f) ||
             (start.x == bounds.right && dx >= 0.0f) ||
             (start.y == bounds.bottom && dy <= 0.0f) ||
             (start.y == bounds.top && dy >= 0.0f))) {
            return std::nullopt;
        }

        return intersectSegment(start, end, bounds);
    }

    std::optional<float> movingCircleBoxHit(
        const ecs::Position& start, const ecs::Position& end, const ecs::CircleCollider& circle,
        const ecs::Position& boxPosition, const ecs::BoxCollider& box) {
        if (!(circle.radius > 0.0f) || !std::isfinite(circle.radius)) {
            throw std::invalid_argument("Circle radius must be finite and positive");
        }

        const auto bounds = getBounds(boxPosition, box);
        const double left = bounds.left;
        const double right = bounds.right;
        const double bottom = bounds.bottom;
        const double top = bounds.top;
        const double dx = static_cast<double>(end.x) - start.x;
        const double dy = static_cast<double>(end.y) - start.y;
        const double radius = circle.radius;
        constexpr double epsilon = 1e-6;

        if (dx == 0.0 && dy == 0.0) return std::nullopt;

        const double nearestX = std::clamp(static_cast<double>(start.x), left, right);
        const double nearestY = std::clamp(static_cast<double>(start.y), bottom, top);
        const double nx = start.x - nearestX;
        const double ny = start.y - nearestY;
        const double distance = std::hypot(nx, ny);

        // Начальное проникновение блокируем; выталкивание корпуса здесь не выполняется.
        if (distance < radius - epsilon || distance == 0.0) return 0.0f;

        // При касании разрешаем движение от стены и по касательной.
        if (distance <= radius + epsilon) {
            if (nx * dx + ny * dy < 0.0) return 0.0f;
            return std::nullopt;
        }

        std::optional<float> closestHit;
        auto saveHit = [&](double t) {
            if (t < 0.0 || t > 1.0) return;
            const float hit = static_cast<float>(t);
            if (!closestHit || hit < *closestHit) closestHit = hit;
        };

        // Плоские стороны: центр круга останавливается за radius до поверхности.
        auto checkVerticalSide = [&](double x) {
            const double t = (x - start.x) / dx;
            const double y = start.y + dy * t;
            if (y >= bottom && y <= top) saveHit(t);
        };
        auto checkHorizontalSide = [&](double y) {
            const double t = (y - start.y) / dy;
            const double x = start.x + dx * t;
            if (x >= left && x <= right) saveHit(t);
        };

        if (dx > 0.0) checkVerticalSide(left - radius);
        if (dx < 0.0) checkVerticalSide(right + radius);
        if (dy > 0.0) checkHorizontalSide(bottom - radius);
        if (dy < 0.0) checkHorizontalSide(top + radius);

        // Углы: решаем уравнение расстояния от движущегося центра до угла.
        auto checkCorner = [&](double cornerX, double cornerY, int sideX, int sideY) {
            const double offsetX = start.x - cornerX;
            const double offsetY = start.y - cornerY;
            const double a = dx * dx + dy * dy;
            const double b = 2.0 * (offsetX * dx + offsetY * dy);
            const double c = offsetX * offsetX + offsetY * offsetY - radius * radius;
            const double discriminant = b * b - 4.0 * a * c;
            if (discriminant <= 0.0) return;

            // Такая запись корней уменьшает потерю точности при вычитании близких чисел.
            const double q = -0.5 * (b + std::copysign(std::sqrt(discriminant), b));
            const double t = std::min(q / a, c / q);
            const double x = start.x + dx * t;
            const double y = start.y + dy * t;
            if ((x - cornerX) * sideX >= 0.0 && (y - cornerY) * sideY >= 0.0) saveHit(t);
        };

        checkCorner(left, bottom, -1, -1);
        checkCorner(left, top, -1, 1);
        checkCorner(right, bottom, 1, -1);
        checkCorner(right, top, 1, 1);
        return closestHit;
    }

    std::optional<float> movingBoxBoxHit(
        const ecs::Position& start, const ecs::Position& end, const ecs::BoxCollider& movingBox,
        const ecs::Position& boxPosition, const ecs::BoxCollider& box) {
        auto validBox = [](const ecs::BoxCollider& shape) {
            return std::isfinite(shape.halfWidth) && std::isfinite(shape.halfHeight)
                && shape.halfWidth > 0.0f && shape.halfHeight > 0.0f;
        };
        if (!validBox(movingBox) || !validBox(box)) {
            throw std::invalid_argument("Box half sizes must be finite and positive");
        }

        const double dx = static_cast<double>(end.x) - start.x;
        const double dy = static_cast<double>(end.y) - start.y;
        if (dx == 0.0 && dy == 0.0) return std::nullopt;

        // Расширяем стену на полуразмеры движущегося тела и проверяем путь его центра.
        const double halfWidth = static_cast<double>(box.halfWidth) + movingBox.halfWidth;
        const double halfHeight = static_cast<double>(box.halfHeight) + movingBox.halfHeight;
        double tEnter = 0.0;
        double tExit = std::numeric_limits<double>::infinity();
        constexpr double epsilon = 1e-6;

        auto checkAxis = [&](double origin, double delta, double center, double halfSize) {
            const double min = center - halfSize;
            const double max = center + halfSize;

            // Не блокируем уход от контакта и движение вдоль поверхности.
            if (std::abs(origin - min) <= epsilon && delta <= 0.0) return false;
            if (std::abs(origin - max) <= epsilon && delta >= 0.0) return false;
            if (delta == 0.0) return origin > min && origin < max;

            double t1 = (min - origin) / delta;
            double t2 = (max - origin) / delta;
            if (t1 > t2) std::swap(t1, t2);
            tEnter = std::max(tEnter, t1);
            tExit = std::min(tExit, t2);
            return tEnter < tExit;
        };

        if (!checkAxis(start.x, dx, boxPosition.x, halfWidth)
            || !checkAxis(start.y, dy, boxPosition.y, halfHeight) || tEnter > 1.0) {
            return std::nullopt;
        }
        return static_cast<float>(tEnter);
    }
}
