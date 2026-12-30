#include "menu.h"

#include "cheats/settings_menu.h"
#include "icons.h"
#include "inter_font.h"
#include "welllovely.h"
#include "welllovely_logo.h"

#include <algorithm>
#include <iterator>

namespace {
	constexpr float sidebar_width = 248.f;

	constexpr ImU32 accent = IM_COL32(ui::accent_r, ui::accent_g, ui::accent_b, 255);
	constexpr ImU32 divider = IM_COL32(41, 38, 48, 255);
	constexpr ImU32 text = IM_COL32(240, 240, 245, 255);
	constexpr ImU32 text_on_accent = IM_COL32(30, 30, 38, 255);

	const ImVec4 title_color(0.953f, 0.941f, 0.953f, 1.0f);
	const ImVec4 accent_color(0.953f, 0.545f, 0.667f, 1.0f);
	const ImVec4 muted_color(0.575f, 0.553f, 0.616f, 1.0f);

	constexpr e_category categories[] = {
		e_category::combat, e_category::movement, e_category::player,
		e_category::render, e_category::utils, e_category::block, e_category::misc
	};

	GLuint logo_texture = 0;
	GLuint icon_textures[std::size(categories)] = {};

	void ensure_texture(GLuint& id, int width, int height, const unsigned char* pixels)
	{
		if (id || !pixels)
			return;

		glGenTextures(1, &id);
		glBindTexture(GL_TEXTURE_2D, id);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
	}

	ImTextureID texture_id(GLuint id)
	{
		return reinterpret_cast<ImTextureID>(static_cast<intptr_t>(id));
	}

	const unsigned char* icon_pixels(e_category category)
	{
		switch (category)
		{
		case e_category::combat:   return icon_combat;
		case e_category::movement: return icon_movement;
		case e_category::render:   return icon_render;
		case e_category::utils:    return icon_misc;
		case e_category::block:    return icon_block;
		default:                   return nullptr;
		}
	}

	GLuint icon_texture(e_category category)
	{
		auto& id = icon_textures[static_cast<int>(category)];
		ensure_texture(id, icon_w, icon_h, icon_pixels(category));
		return id;
	}

	void draw_divider(float left, float right, ImU32 color = divider)
	{
		const ImVec2 p = ImGui::GetCursorScreenPos();
		ImGui::GetWindowDrawList()->AddLine({ p.x + left, p.y }, { p.x + right, p.y }, color, 1.0f);
	}

	void draw_shadow()
	{
		const ImVec2 min = ImGui::GetWindowPos();
		const ImVec2 size = ImGui::GetWindowSize();
		const ImVec2 max{ min.x + size.x, min.y + size.y };

		for (int i = 1; i <= 10; ++i)
			ImGui::GetBackgroundDrawList()->AddRect({ min.x - i, min.y - i }, { max.x + i, max.y + i },
				IM_COL32(0, 0, 0, (10 - i) * 8), 14.f + i, 0, 1.0f);
	}

	bool has_modules(e_category category)
	{
		const auto& all = modules::instance->get();
		return category == e_category::misc
			|| std::any_of(all.begin(), all.end(), [&](const auto& m) { return m->category == category; });
	}

	bool category_button(e_category category, bool active)
	{
		constexpr float height = 40.f;
		constexpr float margin = 16.f;
		constexpr float icon_size = 18.f;
		const float width = ImGui::GetContentRegionAvail().x - margin * 2;

		ImGui::PushID(static_cast<int>(category));
		ImGui::SetCursorPosX(margin);
		const ImVec2 min = ImGui::GetCursorScreenPos();
		const ImVec2 max{ min.x + width, min.y + height };
		const bool clicked = ImGui::InvisibleButton("##cat", { width, height });

		const auto draw = ImGui::GetWindowDrawList();
		if (active)
			draw->AddRectFilled(min, max, accent, 8.f);
		else if (ImGui::IsItemHovered())
			draw->AddRectFilled(min, max, IM_COL32(36, 34, 46, 255), 8.f);

		float text_x = min.x + 14.f;
		if (const GLuint icon = icon_texture(category))
		{
			const ImVec2 icon_min(text_x, min.y + (height - icon_size) * 0.5f);
			const ImVec2 icon_max(icon_min.x + icon_size, icon_min.y + icon_size);
			draw->AddImage(texture_id(icon), icon_min, icon_max, { 0, 0 }, { 1, 1 },
				active ? text_on_accent : IM_COL32(210, 210, 220, 255));
			text_x = icon_max.x + 10.f;
		}

		const ImU32 color = active ? text_on_accent : text;
		const float text_y = min.y + (height - ImGui::GetFontSize()) * 0.5f;
		draw->AddText({ text_x, text_y }, color, category_name(category));
		draw->AddText({ max.x - 20.f, text_y }, color, ">");

		ImGui::PopID();
		ImGui::Dummy({ 1, 4 });
		return clicked;
	}

	void draw_sidebar(e_category& selected)
	{
		ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(16, 16, 20, 255));
		ImGui::BeginChild("##sidebar", { sidebar_width, 0.f }, false);

		const float width = ImGui::GetContentRegionAvail().x;

		ImGui::Dummy({ 1, 16 });
		ensure_texture(logo_texture, welllovely_w, welllovely_h, welllovely_rgba);
		ImGui::SetCursorPosX((width - sidebar_width) * 0.5f);
		ImGui::Image(texture_id(logo_texture), { sidebar_width, sidebar_width * welllovely_h / welllovely_w });

		constexpr const char* subtitle = "Best Legit Client";
		ImGui::SetCursorPosX((width - ImGui::CalcTextSize(subtitle).x) * 0.5f);
		ImGui::TextColored(muted_color, "%s", subtitle);

		ImGui::Dummy({ 1, 8 });
		draw_divider(16.f, width - 16.f);
		ImGui::Dummy({ 1, 16 });

		for (const auto category : categories)
			if (has_modules(category) && category_button(category, category == selected))
				selected = category;

		ImGui::SetCursorPos({ 24, ImGui::GetWindowHeight() - 36 });
		ImGui::TextColored(muted_color, "Well Lovely");
		ImGui::SameLine(width - 50);
		ImGui::TextColored(accent_color, "v1.0");

		ImGui::EndChild();
		ImGui::PopStyleColor();
	}

	void draw_bind_button(c_module& module)
	{
		auto& manager = *modules::instance;
		const std::string key = manager.binding() == &module ? "..." : vk_to_string(module.keybind);

		if (ImGui::SmallButton(("Bind: " + key + "##bind").c_str()))
			manager.begin_bind(&module);
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("Clique e aperte uma tecla (Esc = remover)");
	}

	void draw_module_header(c_module& module, c_module*& expanded)
	{
		const float height = ImGui::GetFrameHeight();
		const float width = ImGui::GetContentRegionAvail().x;
		const ImVec2 min = ImGui::GetCursorScreenPos();
		const ImVec2 toggle = ui::switch_size(height);
		const bool is_expanded = expanded == &module;

		if (ImGui::InvisibleButton("##row", { module.show_toggle ? width - toggle.x - 8 : width, height }))
			expanded = is_expanded ? nullptr : &module;
		const bool row_hovered = ImGui::IsItemHovered();

		bool toggle_hovered = false;
		if (module.show_toggle)
		{
			ImGui::SameLine(0, 0);
			ImGui::InvisibleButton("##tog", { toggle.x + 8, height });
			if (ImGui::IsItemClicked())
				modules::instance->toggle(&module);
			toggle_hovered = ImGui::IsItemHovered();
		}

		const auto draw = ImGui::GetWindowDrawList();
		if (row_hovered || toggle_hovered)
			draw->AddRectFilled(min, { min.x + width, min.y + height }, IM_COL32(36, 34, 46, 128), 4.f);

		const float text_y = min.y + (height - ImGui::GetFontSize()) * 0.5f;
		draw->AddText({ min.x + 4, text_y }, accent, is_expanded ? "v" : ">");
		draw->AddText({ min.x + 24, text_y }, is_expanded ? accent : text, module.name.c_str());

		if (module.show_toggle)
			ui::draw_switch({ min.x + width - toggle.x - 4, min.y + (height - toggle.y) * 0.5f },
				toggle, module.enabled, toggle_hovered);
	}

	void draw_module(c_module& module, c_module*& expanded)
	{
		ImGui::PushID(&module);
		const bool was_expanded = expanded == &module;
		draw_module_header(module, expanded);

		if (was_expanded)
		{
			ImGui::Indent(24.f);
			ImGui::PushItemWidth(-64.f);

			if (module.show_toggle)
				draw_bind_button(module);
			draw_settings(module, *modules::instance);
			module.on_render();

			ImGui::PopItemWidth();
			ImGui::Unindent(24.f);
		}

		ImGui::Spacing();
		draw_divider(0.f, ImGui::GetContentRegionAvail().x - 8, IM_COL32(41, 38, 48, 180));
		ImGui::Dummy({ 1, 4 });
		ImGui::PopID();
	}

	void draw_content(e_category selected)
	{
		ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(24, 24, 30, 255));
		ImGui::BeginChild("##content", { 0.f, 0.f }, false);

		ImGui::Dummy({ 1, 14 });
		ImGui::SetCursorPosX(28);
		ImGui::TextColored(muted_color, "%s  >", category_name(selected));
		ImGui::SameLine();
		ImGui::TextColored(title_color, "Modules");

		ImGui::Dummy({ 1, 6 });
		draw_divider(28.f, ImGui::GetContentRegionAvail().x - 16.f);
		ImGui::Dummy({ 1, 14 });

		ImGui::SetCursorPosX(28);
		ImGui::TextColored(accent_color, "Configuration");
		ImGui::Dummy({ 1, 8 });

		ImGui::SetCursorPosX(28);
		ImGui::BeginChild("##modlist", { ImGui::GetContentRegionAvail().x - 28, 0 }, false);

		static c_module* expanded = nullptr;
		for (const auto& module : modules::instance->get())
			if (module->category == selected)
				draw_module(*module, expanded);

		ImGui::EndChild();
		ImGui::EndChild();
		ImGui::PopStyleColor();
	}
}

void menu::render()
{
	const ImVec2 display = ImGui::GetIO().DisplaySize;
	ImGui::SetNextWindowPos({ display.x * 0.5f - 440.f, display.y * 0.5f - 270.f }, ImGuiCond_Once);
	ImGui::SetNextWindowSize({ 880.f, 540.f }, ImGuiCond_Once);
	ImGui::SetNextWindowSizeConstraints({ 880.f, 640.f }, { 1280.f, 800.f });

	ImGui::Begin("##well_lovely", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse);
	draw_shadow();

	static e_category selected = e_category::combat;
	draw_sidebar(selected);

	const ImVec2 min = ImGui::GetWindowPos();
	ImGui::GetWindowDrawList()->AddLine({ min.x + sidebar_width, min.y },
		{ min.x + sidebar_width, min.y + ImGui::GetWindowHeight() }, divider, 1.0f);

	ImGui::SameLine(0, 0);
	draw_content(selected);
	ImGui::End();
}

void menu::reset_textures()
{
	logo_texture = 0;
	std::fill(std::begin(icon_textures), std::end(icon_textures), 0);
}

void menu::setup_style()
{
	ImGuiIO& io = ImGui::GetIO();
	ImFontConfig font;
	font.FontDataOwnedByAtlas = false;
	if (const auto inter = io.Fonts->AddFontFromMemoryTTF((void*)inter_ttf, (int)inter_ttf_len, 16.0f, &font))
		io.FontDefault = inter;
	else
		io.Fonts->AddFontDefault();

	const ImVec4 pink      = ImVec4(0.953f, 0.545f, 0.667f, 1.0f);
	const ImVec4 pink_dark = ImVec4(0.725f, 0.255f, 0.439f, 1.0f);
	const ImVec4 bg_main   = ImVec4(0.047f, 0.047f, 0.059f, 1.0f);
	const ImVec4 panel     = ImVec4(0.090f, 0.090f, 0.110f, 1.0f);
	const ImVec4 panel2    = ImVec4(0.118f, 0.110f, 0.137f, 1.0f);
	const ImVec4 text_main = ImVec4(0.953f, 0.941f, 0.953f, 1.0f);
	const ImVec4 text_dim  = ImVec4(0.575f, 0.553f, 0.616f, 1.0f);
	const ImVec4 border_c  = ImVec4(0.161f, 0.149f, 0.188f, 1.0f);

	ImGuiStyle& style = ImGui::GetStyle();

	style.Alpha             = 1.0f;
	style.WindowPadding     = ImVec2(0, 0);
	style.WindowMinSize     = ImVec2(32, 32);
	style.WindowRounding    = 14.0f;
	style.WindowBorderSize  = 1.0f;
	style.WindowTitleAlign  = ImVec2(0.5f, 0.5f);
	style.ChildRounding     = 10.0f;
	style.PopupRounding     = 8.0f;
	style.FramePadding      = ImVec2(12, 9);
	style.FrameRounding     = 8.0f;
	style.FrameBorderSize   = 0.0f;
	style.ItemSpacing       = ImVec2(10, 12);
	style.ItemInnerSpacing  = ImVec2(8, 6);
	style.IndentSpacing     = 20.0f;
	style.ScrollbarSize     = 11.0f;
	style.ScrollbarRounding = 8.0f;
	style.GrabMinSize       = 8.0f;
	style.GrabRounding      = 8.0f;
	style.TabRounding       = 8.0f;
	style.ButtonTextAlign   = ImVec2(0.5f, 0.5f);
	style.AntiAliasedLines  = true;

	ImVec4* c = style.Colors;
	c[ImGuiCol_Text]                 = text_main;
	c[ImGuiCol_TextDisabled]         = text_dim;
	c[ImGuiCol_WindowBg]             = bg_main;
	c[ImGuiCol_ChildBg]              = ImVec4(0, 0, 0, 0);
	c[ImGuiCol_PopupBg]              = panel2;
	c[ImGuiCol_Border]               = border_c;
	c[ImGuiCol_BorderShadow]         = ImVec4(0, 0, 0, 0);
	c[ImGuiCol_FrameBg]              = panel2;
	c[ImGuiCol_FrameBgHovered]       = ImVec4(0.161f, 0.149f, 0.188f, 1.0f);
	c[ImGuiCol_FrameBgActive]        = ImVec4(0.200f, 0.165f, 0.200f, 1.0f);
	c[ImGuiCol_TitleBg]              = bg_main;
	c[ImGuiCol_TitleBgActive]        = pink_dark;
	c[ImGuiCol_TitleBgCollapsed]     = bg_main;
	c[ImGuiCol_MenuBarBg]            = bg_main;
	c[ImGuiCol_ScrollbarBg]          = ImVec4(0, 0, 0, 0);
	c[ImGuiCol_ScrollbarGrab]        = border_c;
	c[ImGuiCol_ScrollbarGrabHovered] = pink_dark;
	c[ImGuiCol_ScrollbarGrabActive]  = pink;
	c[ImGuiCol_CheckMark]            = pink;
	c[ImGuiCol_SliderGrab]           = pink;
	c[ImGuiCol_SliderGrabActive]     = pink_dark;
	c[ImGuiCol_Button]               = panel2;
	c[ImGuiCol_ButtonHovered]        = ImVec4(0.220f, 0.165f, 0.200f, 1.0f);
	c[ImGuiCol_ButtonActive]         = pink_dark;
	c[ImGuiCol_Header]               = panel2;
	c[ImGuiCol_HeaderHovered]        = ImVec4(0.220f, 0.165f, 0.200f, 1.0f);
	c[ImGuiCol_HeaderActive]         = pink;
	c[ImGuiCol_Separator]            = border_c;
	c[ImGuiCol_SeparatorHovered]     = pink_dark;
	c[ImGuiCol_SeparatorActive]      = pink;
	c[ImGuiCol_ResizeGrip]           = border_c;
	c[ImGuiCol_ResizeGripHovered]    = pink_dark;
	c[ImGuiCol_ResizeGripActive]     = pink;
	c[ImGuiCol_Tab]                  = panel;
	c[ImGuiCol_TabHovered]           = pink_dark;
	c[ImGuiCol_TabActive]            = pink_dark;
	c[ImGuiCol_TabUnfocused]         = panel;
	c[ImGuiCol_TabUnfocusedActive]   = pink_dark;
	c[ImGuiCol_PlotLines]            = pink;
	c[ImGuiCol_PlotHistogram]        = pink;
	c[ImGuiCol_TextSelectedBg]       = ImVec4(pink.x, pink.y, pink.z, 0.35f);
	c[ImGuiCol_ModalWindowDarkening] = ImVec4(0, 0, 0, 0.55f);
}
