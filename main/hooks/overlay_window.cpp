#include "overlay_window.h"
#include <gl/GL.h>

static HWND  s_hwnd      = nullptr;
static HDC   s_hdc       = nullptr;
static HGLRC s_glrc      = nullptr;
static HWND  s_game_hwnd = nullptr;
static RECT  s_last_rect = {};
static bool  s_clickthrough = true;
static ATOM  s_wndclass  = 0;

static LRESULT CALLBACK overlay_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg)
	{
	case WM_CLOSE:
		return 0;
	case WM_NCHITTEST:
		if (s_clickthrough)
			return HTTRANSPARENT;
		break;
	}
	return DefWindowProcW(hwnd, msg, wp, lp);
}

bool overlay::create(HWND game_hwnd, HGLRC game_glrc)
{
	if (s_hwnd)
		return true;

	WNDCLASSW wc = {};
	wc.lpfnWndProc   = overlay_wndproc;
	wc.hInstance      = GetModuleHandleW(nullptr);
	wc.lpszClassName  = L"WL_Overlay";
	wc.hCursor        = LoadCursorW(nullptr, IDC_ARROW);

	s_wndclass = RegisterClassW(&wc);
	if (!s_wndclass)
		return false;

	RECT rect;
	GetWindowRect(game_hwnd, &rect);

	DWORD ex_style = WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE
	               | WS_EX_TRANSPARENT | WS_EX_LAYERED;

	s_hwnd = CreateWindowExW(
		ex_style,
		L"WL_Overlay",
		L"",
		WS_POPUP,
		rect.left, rect.top,
		rect.right - rect.left, rect.bottom - rect.top,
		nullptr, nullptr,
		GetModuleHandleW(nullptr),
		nullptr
	);

	if (!s_hwnd)
	{
		UnregisterClassW(L"WL_Overlay", GetModuleHandleW(nullptr));
		s_wndclass = 0;
		return false;
	}

	SetLayeredWindowAttributes(s_hwnd, 0, 255, LWA_ALPHA);

	MARGINS margins = { -1, -1, -1, -1 };
	HRESULT hr = DwmExtendFrameIntoClientArea(s_hwnd, &margins);
	if (FAILED(hr))
	{
		DestroyWindow(s_hwnd);
		UnregisterClassW(L"WL_Overlay", GetModuleHandleW(nullptr));
		s_hwnd = nullptr;
		s_wndclass = 0;
		return false;
	}

	s_hdc = GetDC(s_hwnd);

	PIXELFORMATDESCRIPTOR pfd = {};
	pfd.nSize        = sizeof(pfd);
	pfd.nVersion     = 1;
	pfd.dwFlags      = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL
	                 | PFD_DOUBLEBUFFER    | PFD_SUPPORT_COMPOSITION;
	pfd.iPixelType   = PFD_TYPE_RGBA;
	pfd.cColorBits   = 32;
	pfd.cAlphaBits   = 8;
	pfd.cDepthBits   = 0;
	pfd.iLayerType   = PFD_MAIN_PLANE;

	int pf = ChoosePixelFormat(s_hdc, &pfd);
	if (!pf || !SetPixelFormat(s_hdc, pf, &pfd))
	{
		ReleaseDC(s_hwnd, s_hdc);
		DestroyWindow(s_hwnd);
		UnregisterClassW(L"WL_Overlay", GetModuleHandleW(nullptr));
		s_hwnd = nullptr;
		s_hdc  = nullptr;
		s_wndclass = 0;
		return false;
	}

	s_glrc = wglCreateContext(s_hdc);
	if (!s_glrc)
	{
		ReleaseDC(s_hwnd, s_hdc);
		DestroyWindow(s_hwnd);
		UnregisterClassW(L"WL_Overlay", GetModuleHandleW(nullptr));
		s_hwnd = nullptr;
		s_hdc  = nullptr;
		s_wndclass = 0;
		return false;
	}

	if (game_glrc)
	{
		HDC prev_hdc   = wglGetCurrentDC();
		HGLRC prev_ctx = wglGetCurrentContext();
		wglMakeCurrent(nullptr, nullptr);
		wglShareLists(game_glrc, s_glrc);
		if (prev_ctx)
			wglMakeCurrent(prev_hdc, prev_ctx);
	}

	SetWindowDisplayAffinity(s_hwnd, 0x11);

	ShowWindow(s_hwnd, SW_SHOWNOACTIVATE);

	s_game_hwnd  = game_hwnd;
	s_last_rect  = rect;
	s_clickthrough = true;

	return true;
}

void overlay::destroy()
{
	if (!s_hwnd)
		return;

	if (s_glrc)
	{
		if (wglGetCurrentContext() == s_glrc)
			wglMakeCurrent(nullptr, nullptr);
		wglDeleteContext(s_glrc);
		s_glrc = nullptr;
	}

	if (s_hdc)
	{
		ReleaseDC(s_hwnd, s_hdc);
		s_hdc = nullptr;
	}

	DestroyWindow(s_hwnd);
	s_hwnd = nullptr;

	if (s_wndclass)
	{
		UnregisterClassW(L"WL_Overlay", GetModuleHandleW(nullptr));
		s_wndclass = 0;
	}

	s_game_hwnd = nullptr;
	s_last_rect = {};
}

void overlay::sync_position()
{
	if (!s_hwnd || !s_game_hwnd)
		return;

	RECT rect;
	GetWindowRect(s_game_hwnd, &rect);

	if (rect.left == s_last_rect.left && rect.top == s_last_rect.top
		&& rect.right == s_last_rect.right && rect.bottom == s_last_rect.bottom)
		return;

	SetWindowPos(s_hwnd, HWND_TOPMOST,
		rect.left, rect.top,
		rect.right - rect.left, rect.bottom - rect.top,
		SWP_NOACTIVATE);

	s_last_rect = rect;
}

void overlay::set_interactive(bool interactive)
{
	if (!s_hwnd)
		return;

	bool want_clickthrough = !interactive;
	if (want_clickthrough == s_clickthrough)
		return;

	LONG ex = GetWindowLongW(s_hwnd, GWL_EXSTYLE);

	if (want_clickthrough)
		ex |= WS_EX_TRANSPARENT;
	else
		ex &= ~WS_EX_TRANSPARENT;

	SetWindowLongW(s_hwnd, GWL_EXSTYLE, ex);
	SetWindowPos(s_hwnd, nullptr, 0, 0, 0, 0,
		SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);

	s_clickthrough = want_clickthrough;
}

HWND  overlay::get_hwnd()  { return s_hwnd; }
HDC   overlay::get_hdc()   { return s_hdc; }
HGLRC overlay::get_glrc()  { return s_glrc; }
bool  overlay::is_active() { return s_hwnd != nullptr; }
