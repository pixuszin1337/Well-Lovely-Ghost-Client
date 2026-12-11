#include "../headers/backtrack.h"

#include <chrono>

void c_backtrack::on_tick(std::shared_ptr<c_context> ctx)
{
	if (!ctx->local->get_object() || !ctx->world->get_object())
		return;

	auto env = welllovely::instance->get_env();
	auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now().time_since_epoch()).count();

	auto players = ctx->world->get_players();

	std::unordered_map<int, bool> alive_ids;

	for (const auto& entity : players)
	{
		if (env->IsSameObject(ctx->local->get_object(), entity->get_object()))
			continue;

		if (entity->get_health() <= 0.0f)
			continue;

		resolve_fields(env, entity->get_object());
		int eid = get_entity_id(env, entity->get_object());
		if (eid < 0) continue;

		alive_ids[eid] = true;

		auto pos = entity->get_position();
		m_records[eid].push_back({ pos, now_ms });

		auto max_age_ms = static_cast<int64_t>(m_max_ticks) * 50;
		while (!m_records[eid].empty() &&
			   (now_ms - m_records[eid].front().timestamp_ms) > max_age_ms)
		{
			m_records[eid].pop_front();
		}
	}

	for (auto it = m_records.begin(); it != m_records.end(); )
	{
		if (alive_ids.find(it->first) == alive_ids.end())
			it = m_records.erase(it);
		else
			++it;
	}
}

void c_backtrack::on_render()
{
	ui::slider_int(xorstr_("Ticks"), &m_max_ticks, 1, 10);
}

double c_backtrack::closest_distance(const sdk::vec3d& from, int entity_id)
{
	if (!s_instance || !s_instance->enabled)
		return 999.0;

	auto it = s_instance->m_records.find(entity_id);
	if (it == s_instance->m_records.end() || it->second.empty())
		return 999.0;

	double best = 999.0;
	for (const auto& rec : it->second)
	{
		double dx = from.x - rec.position.x;
		double dy = from.y - rec.position.y;
		double dz = from.z - rec.position.z;
		double d = std::sqrt(dx * dx + dy * dy + dz * dz);
		if (d < best) best = d;
	}
	return best;
}

sdk::vec3d c_backtrack::closest_position(const sdk::vec3d& from, int entity_id)
{
	if (!s_instance || !s_instance->enabled)
		return from;

	auto it = s_instance->m_records.find(entity_id);
	if (it == s_instance->m_records.end() || it->second.empty())
		return from;

	double best = 999.0;
	sdk::vec3d best_pos = from;
	for (const auto& rec : it->second)
	{
		double dx = from.x - rec.position.x;
		double dy = from.y - rec.position.y;
		double dz = from.z - rec.position.z;
		double d = std::sqrt(dx * dx + dy * dy + dz * dz);
		if (d < best)
		{
			best = d;
			best_pos = rec.position;
		}
	}
	return best_pos;
}

bool c_backtrack::is_active()
{
	return s_instance && s_instance->enabled;
}
