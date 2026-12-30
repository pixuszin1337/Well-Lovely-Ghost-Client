#include "../headers/esp.h"
#include "../headers/antibot.h"
#include "../headers/friends.h"
#include "../headers/teams.h"
#include "../../visuals_config.h"
#include "../../../../sdk/minecraft/jni_ref.h"
#include "../../../../sdk/render/render.h"

#include <algorithm>

namespace {
	constexpr ImU32 shadow = IM_COL32(0, 0, 0, 180);

	sdk::vec3d interpolate(const sdk::vec3d& from, const sdk::vec3d& to, float t)
	{
		return { from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t, from.z + (to.z - from.z) * t };
	}

	ImU32 box_color(c_player& player)
	{
		if (c_friends::is_friend(player.get_name()))
			return IM_COL32(100, 255, 100, 255);
		if (c_teams::is_teammate(player.get_object()))
			return IM_COL32(90, 170, 255, 255);

		const auto channel = [](int i) { return static_cast<int>(visuals::esp_color[i] * 255.f); };
		return IM_COL32(channel(0), channel(1), channel(2), channel(3));
	}

	void draw_health(ImDrawList* draw, const sdk::s_box2d& box, float health)
	{
		const float fraction = std::clamp(health / 20.0f, 0.0f, 1.0f);
		const float left = box.min_x - 5.0f;
		const float right = left + 3.0f;
		const float top = box.max_y - (box.max_y - box.min_y) * fraction;
		const ImU32 color = IM_COL32(static_cast<int>((1.0f - fraction) * 255.f), static_cast<int>(fraction * 235.f), 45, 255);

		draw->AddRectFilled({ left - 1.f, box.min_y - 1.f }, { right + 1.f, box.max_y + 1.f }, shadow);
		draw->AddRectFilled({ left, top }, { right, box.max_y }, color);
	}
}

void c_esp::on_draw(ImDrawList* draw)
{
	const auto env = welllovely::instance->get_env();
	if (!env)
		return;

	const jni::local_ref<> mc(env, sdk::instance->get_minecraft());
	if (!mc)
		return;

	const auto view = sdk::c_render().capture();
	if (!view.valid)
		return;

	c_player local(sdk::instance->get_player(mc));
	c_world world(sdk::instance->get_world(mc));
	if (!local.get_object() || !world.get_object())
		return;

	const float partial = sdk::instance->get_partial_ticks(mc);

	for (const auto& player : world.get_players())
	{
		if (env->IsSameObject(local.get_object(), player->get_object()))
			continue;

		const float health = player->get_health();
		if (health <= 0 || c_antibot::is_bot(player.get()))
			continue;

		const auto feet = interpolate(player->get_last_tick_pos(), player->get_position(), partial);
		const auto box = sdk::project_box(view, feet, 0.6, 1.8);
		if (!box.box_valid)
			continue;

		draw->AddRect({ box.min_x - 1.f, box.min_y - 1.f }, { box.max_x + 1.f, box.max_y + 1.f }, shadow, 0.f, 0, 3.f);
		draw->AddRect({ box.min_x, box.min_y }, { box.max_x, box.max_y }, box_color(*player), 0.f, 0, 1.5f);

		if (m_health)
			draw_health(draw, box, health);
	}
}

void c_esp::on_render()
{
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted("Box color");
	ImGui::SameLine();
	ImGui::ColorEdit4("##espcolor", visuals::esp_color,
		ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreview);
}
