#ifndef SMART_ENGINE_COMPONENTS_HPP
#define SMART_ENGINE_COMPONENTS_HPP

#include <string>
#include <vector>

namespace engine::ecs {
    struct Position {
        float x = 0.0f;
        float y = 0.0f;
    };

    struct Velocity {
        float x = 0.0f;
        float y = 0.0f;
    };

    struct Rotation {
        float angle = 0.0f;
    };

    struct DifferentialDrive {
        float leftSpeed = 0.0f;
        float rightSpeed = 0.0f;
        float wheelDistance = 0.2f;
    };

    struct PointCollider {};

    struct CircleCollider {
        float radius = 0.1f;
    };

    // половины размеров прямоугольника, чтобы было легче считать его границы (центр + половины)
    struct BoxCollider {
        float halfWidth = 0.f;
        float halfHeight = 0.f;
    };

    struct Color {
        unsigned char r = 255;
        unsigned char g = 255;
        unsigned char b = 255;
        unsigned char a = 255;
    };

    struct Line {
        Position start;
        Position end;
        Color color;
    };

    struct LinesVisual {
        std::vector<Line> lines;
    };

    struct TextVisual {
        std::string text;
        float x = 0.0f;
        float y = 0.0f;
        Color color = {};
        float scale = 1.0f;
    };

    struct PointVisual {
        Color color = {};
    };

    struct CircleVisual {
        float radius = 0.f;
        Color color = {};
    };

    struct BoxVisual {
        float halfWidth = 0.f;
        float halfHeight = 0.f;
        Color color = {};
    };

};


#endif //SMART_ENGINE_COMPONENTS_HPP
