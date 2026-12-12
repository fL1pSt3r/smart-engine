#pragma once
#include <vector>

namespace game::ecs {
struct Robot {
};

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
