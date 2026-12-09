//
// Created by Петр Буянов on 09.12.2026.
//

#pragma once
#include <vector>

namespace game::ecs {
    struct GoalArea {
        float radius = 0.2f;
    };

    struct GoalProgress {
        bool reached = false;
    };

    struct Lidar {
        std::size_t rayCount = 32;
        float maxDistance = 1.5f;
        std::vector<float> distances;
    };
}
