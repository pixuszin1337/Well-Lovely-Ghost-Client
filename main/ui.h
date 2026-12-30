#pragma once

#include "../sdk/includes.h"

namespace ui {
	constexpr int accent_r = 243, accent_g = 139, accent_b = 170;

	inline bool slider_float(const char* label, float* v, float mn, float mx, const char* fmt = "%.1f")
	{
		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted(label);
		ImGui::SameLine();
		ImGui::PushItemWidth(-1.0f);
		const std::string id = std::string("##") + label;
		const bool changed = ImGui::SliderFloat(id.c_str(), v, mn, mx, fmt);
		ImGui::PopItemWidth();
		return changed;
	}

	inline bool slider_int(const char* label, int* v, int mn, int mx, const char* fmt = "%d")
	{
		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted(label);
		ImGui::SameLine();
		ImGui::PushItemWidth(-1.0f);
		const std::string id = std::string("##") + label;
		const bool changed = ImGui::SliderInt(id.c_str(), v, mn, mx, fmt);
		ImGui::PopItemWidth();
		return changed;
	}

	inline ImVec2 switch_size(float line_height)
	{
		const float height = line_height * 0.72f;
		return { height * 1.85f, height };
	}

	inline void draw_switch(ImVec2 min, ImVec2 size, bool on, bool hovered)
	{
		const float radius = size.y * 0.5f;
		const int gray = hovered ? 74 : 60;
		const ImU32 color = on ? IM_COL32(accent_r, accent_g, accent_b, 255) : IM_COL32(gray, gray, gray + 12, 255);
		const float knob_x = on ? min.x + size.x - radius : min.x + radius;

		const auto draw = ImGui::GetWindowDrawList();
		draw->AddRectFilled(min, { min.x + size.x, min.y + size.y }, color, radius);
		draw->AddCircleFilled({ knob_x, min.y + radius }, radius - 2.0f, IM_COL32(255, 255, 255, 255));
	}

	inline bool toggle(const char* label, bool* v)
	{
		const float line = ImGui::GetFrameHeight();
		const ImVec2 size = switch_size(line);

		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted(label);

		ImGui::SameLine();
		const float avail = ImGui::GetContentRegionAvail().x;
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail > size.x ? avail - size.x : 0.f));

		const ImVec2 p = ImGui::GetCursorScreenPos();
		ImGui::InvisibleButton(label, ImVec2(size.x, line));
		const bool clicked = ImGui::IsItemClicked();
		if (clicked)
			*v = !*v;

		draw_switch({ p.x, p.y + (line - size.y) * 0.5f }, size, *v, ImGui::IsItemHovered());
		return clicked;
	}
}
