#pragma once

#include <memory>
#include <vector>

class c_player;
class c_context;

namespace sdk {
	struct vec3d;
}

namespace target_manager {

	void update(std::shared_ptr<c_context> ctx);

	const std::vector<std::shared_ptr<c_player>>& get_targets();

	std::shared_ptr<c_player> get_closest(sdk::vec3d from);

	std::shared_ptr<c_player> get_best(sdk::vec3d from, float yaw, float max_angle);
}
