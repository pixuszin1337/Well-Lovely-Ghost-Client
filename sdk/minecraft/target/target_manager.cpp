#include "target_manager.h"

#include "../player/player.h"
#include "../world/world.h"
#include "../../utils/utils.h"
#include "../../../main/cheats/cheat.h"
#include "../../../main/welllovely.h"
#include <cmath>
#include <algorithm>

static std::vector<std::shared_ptr<c_player>> s_targets;

void target_manager::update(std::shared_ptr<c_context> ctx)
{
	s_targets.clear();

	if (!ctx || !ctx->world || !ctx->local || !ctx->ingame)
		return;

	auto all = ctx->world->get_players();
	auto local_pos = ctx->local->get_position();

	for (auto& p : all)
	{
		auto env = welllovely::instance->get_env();
		if (env->IsSameObject(p->get_object(), ctx->local->get_object()))
			continue;

		if (p->get_health() <= 0.f)
			continue;

		s_targets.push_back(p);
	}
}

const std::vector<std::shared_ptr<c_player>>& target_manager::get_targets()
{
	return s_targets;
}

std::shared_ptr<c_player> target_manager::get_closest(sdk::vec3d from)
{
	std::shared_ptr<c_player> best = nullptr;
	double best_dist = 1e30;

	for (auto& t : s_targets)
	{
		auto pos = t->get_position();
		double d = sdk::util::distance(from.x, from.y, from.z, pos.x, pos.y, pos.z);
		if (d < best_dist)
		{
			best_dist = d;
			best = t;
		}
	}

	return best;
}

std::shared_ptr<c_player> target_manager::get_best(sdk::vec3d from, float yaw, float max_angle)
{
	std::shared_ptr<c_player> best = nullptr;
	double best_dist = 1e30;

	float yaw_rad = yaw * 3.14159265f / 180.f;
	float look_x = -sinf(yaw_rad);
	float look_z = cosf(yaw_rad);

	for (auto& t : s_targets)
	{
		auto pos = t->get_position();
		float dx = (float)(pos.x - from.x);
		float dz = (float)(pos.z - from.z);
		float len = sqrtf(dx * dx + dz * dz);
		if (len < 0.001f) continue;

		dx /= len; dz /= len;

		float dot = look_x * dx + look_z * dz;
		float angle = acosf(std::clamp(dot, -1.f, 1.f)) * 180.f / 3.14159265f;

		if (angle > max_angle)
			continue;

		double d = sdk::util::distance(from.x, from.y, from.z, pos.x, pos.y, pos.z);
		if (d < best_dist)
		{
			best_dist = d;
			best = t;
		}
	}

	return best;
}
