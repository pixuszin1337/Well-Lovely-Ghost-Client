#pragma once

#include "impl.h"
#include "../../module.h"
#include "../../../../sdk/minecraft/mappings.h"
#include "../../../../sdk/render/render.h"

#include <chrono>
#include <optional>
#include <vector>

struct box_style {
	double size;
	double y_offset;
	ImU32 color;
	float thickness;
	ImU32 outline_color;
	float outline_thickness;
};

class c_box_esp : public c_module {
public:
	void on_draw(ImDrawList* draw) override
	{
		const auto env = welllovely::instance->get_env();
		if (!env)
			return;

		const jni::local_ref<> mc(env, sdk::instance->get_minecraft());
		if (!mc)
			return;

		const auto now = std::chrono::steady_clock::now();
		if (now - m_last_scan >= m_scan_interval)
		{
			m_last_scan = now;
			scan(env, mc);
		}

		draw_boxes(draw);
	}

protected:
	c_box_esp(std::string name, sdk::mapped_name list_field, std::chrono::milliseconds scan_interval, box_style style)
		: c_module(std::move(name), e_category::render),
		  m_list_field(list_field), m_scan_interval(scan_interval), m_style(style) {}

	virtual bool resolve(JNIEnv* env) = 0;
	virtual std::optional<sdk::vec3d> locate(JNIEnv* env, jobject object) = 0;

private:
	void scan(JNIEnv* env, jobject mc)
	{
		m_positions.clear();

		const jni::local_ref<> world(env, sdk::instance->get_world(mc));
		if (!world)
			return;

		if (!m_resolved)
		{
			m_resolved = true;
			m_list = jni::find_field(env, jni::class_of(env, world), m_list_field, "Ljava/util/List;");
			m_ready = m_list && resolve(env);
		}
		if (!m_ready)
			return;

		const auto list = jni::get_object(env, world, m_list);
		if (!list)
			return;

		const auto objects = jni::list_to_array(env, list);
		if (!objects)
			return;

		jni::for_each(env, objects, [&](jobject object) {
			if (const auto position = locate(env, object))
				m_positions.push_back(*position);
		});
	}

	void draw_boxes(ImDrawList* draw) const
	{
		if (m_positions.empty())
			return;

		const auto view = sdk::c_render().capture();
		if (!view.valid)
			return;

		for (const auto& p : m_positions)
		{
			const auto box = sdk::project_box(view, { p.x, p.y + m_style.y_offset, p.z }, m_style.size, m_style.size);
			if (!box.box_valid)
				continue;

			draw->AddRect({ box.min_x - 1.f, box.min_y - 1.f }, { box.max_x + 1.f, box.max_y + 1.f },
				m_style.outline_color, 0.f, 0, m_style.outline_thickness);
			draw->AddRect({ box.min_x, box.min_y }, { box.max_x, box.max_y },
				m_style.color, 0.f, 0, m_style.thickness);
		}
	}

	const sdk::mapped_name m_list_field;
	const std::chrono::milliseconds m_scan_interval;
	const box_style m_style;

	std::chrono::steady_clock::time_point m_last_scan{};
	std::vector<sdk::vec3d> m_positions;
	jfieldID m_list = nullptr;
	bool m_resolved = false;
	bool m_ready = false;
};
