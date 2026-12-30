#include "../welllovely.h"
#include "veh_hook.h"
#include "overlay_window.h"
#include "game_input.h"

#include "../cheats/module_manager.h"
#include "../cheats/impl/headers/notifications.h"

#include "../menu.h"

std::shared_ptr<wrapper::c_context> welllovely::hooks::gl_context = nullptr;

static void setup_overlay(HWND hwnd, HDC hdc)
{
	static bool created = false;

	if (created)
	{
		ImGui_ImplOpenGL2_Shutdown();
		ImGui_ImplWin32_Shutdown();
	}

	if (!welllovely::hooks::gl_context)
		welllovely::hooks::gl_context = std::make_shared<wrapper::c_context>();
	if (welllovely::hooks::gl_context->m_glrenderctx)
		wglDeleteContext(welllovely::hooks::gl_context->m_glrenderctx);
	welllovely::hooks::gl_context->m_hdc_devicectx = hdc;
	welllovely::hooks::gl_context->m_glrenderctx = wglCreateContext(hdc);

	if (!created)
	{
		ImGui::CreateContext();
		menu::setup_style();
		created = true;
	}

	ImGui_ImplWin32_Init(hwnd);
	ImGui_ImplOpenGL2_Init();

	auto prev = reinterpret_cast<WNDPROC>(
		SetWindowLongPtrA(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(welllovely::hooks::wndproc_hk)));

	if (prev != reinterpret_cast<WNDPROC>(welllovely::hooks::wndproc_hk))
		welllovely::hooks::original_wndproc = prev;

	welllovely::hooks::mc_hwnd = hwnd;

	menu::reset_textures();
}

static int call_original_swap(HDC hdc)
{
	if (!CUSTOM_CLIENT)
		return welllovely::hooks::oswap_buffers(hdc);

	veh::in_original = true;
	const int ret = reinterpret_cast<welllovely::hooks::swap_buffers_fn>(veh::target_addr)(hdc);
	veh::in_original = false;
	return ret;
}

static void draw_modules()
{
	static std::unordered_map<c_module*, bool> previous;

	const auto draw = ImGui::GetBackgroundDrawList();
	for (const auto& m : modules::instance->get())
		if (m->enabled)
			m->on_draw(draw);

	for (const auto& m : modules::instance->get())
	{
		if (!m->show_toggle)
			continue;

		const bool enabled = m->enabled;
		const auto [it, inserted] = previous.try_emplace(m.get(), enabled);
		if (!inserted && it->second != enabled)
			c_notifications::push(m->name, enabled);
		it->second = enabled;
	}
}

int __stdcall welllovely::hooks::swap_buffers_hk(HDC hdc) {
	if (!welllovely::instance || !welllovely::instance->b_running)
		return call_original_swap(hdc);

	HWND cur_window = WindowFromDC(hdc);

	if (!cur_window || IsIconic(cur_window))
		return call_original_swap(hdc);

	if (GetForegroundWindow() != cur_window)
		return call_original_swap(hdc);

	if (cur_window != welllovely::hooks::mc_hwnd)
	{
		setup_overlay(cur_window, hdc);

		if (overlay::g_streamproof.load(std::memory_order_relaxed) && overlay::is_active())
			overlay::destroy();
	}

	if (!gl_context || !gl_context->m_glrenderctx)
		return call_original_swap(hdc);

	HGLRC game_ctx = wglGetCurrentContext();
	if (!game_ctx)
		return call_original_swap(hdc);

	if (!wglMakeCurrent(hdc, gl_context->m_glrenderctx))
		return call_original_swap(hdc);

	bool sp_on = overlay::g_streamproof.load(std::memory_order_relaxed);

	if (sp_on && !overlay::is_active())
	{
		if (!overlay::create(cur_window, gl_context->m_glrenderctx))
			sp_on = false;
	}
	else if (!sp_on && overlay::is_active())
	{
		overlay::destroy();
	}

	if (sp_on && overlay::is_active())
	{
		overlay::sync_position();
		overlay::set_interactive(welllovely::instance->b_open);
	}

	const bool menu_open = welllovely::instance->b_open;
	if (CUSTOM_CLIENT)
		game_input::sync_with_menu(menu_open);

	if (sp_on && overlay::is_active())
	{
		wglMakeCurrent(overlay::get_hdc(), overlay::get_glrc());
		glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
		glClear(GL_COLOR_BUFFER_BIT);
	}

	ImGuiIO& io = ImGui::GetIO();
	io.MouseDrawCursor = menu_open && !CUSTOM_CLIENT;

	ImGui_ImplOpenGL2_NewFrame();
	ImGui_ImplWin32_NewFrame();

	if (CUSTOM_CLIENT)
		game_input::poll(io);

	ImGui::NewFrame();

	if (modules::instance)
	{
		draw_modules();
		if (menu_open)
			menu::render();
	}

	ImGui::Render();
	ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());

	if (sp_on && overlay::is_active())
	{
		SwapBuffers(overlay::get_hdc());
		wglMakeCurrent(hdc, game_ctx);
	}
	else
	{
		wglMakeCurrent(hdc, game_ctx);
	}

	return call_original_swap(hdc);
}
