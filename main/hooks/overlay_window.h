#pragma once

#include <windows.h>
#include <dwmapi.h>
#include <atomic>

#pragma comment(lib, "dwmapi.lib")

namespace overlay {

	bool create(HWND game_hwnd, HGLRC game_glrc);
	void destroy();

	void sync_position();
	void set_interactive(bool interactive);

	HWND  get_hwnd();
	HDC   get_hdc();
	HGLRC get_glrc();
	bool  is_active();

	inline std::atomic<bool> g_streamproof{ false };
}
