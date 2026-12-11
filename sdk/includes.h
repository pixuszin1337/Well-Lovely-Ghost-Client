#pragma once

/*
	Includes principais do WellLovely — juntos aqui pra não ter que repetir em todo arquivo.
*/

#include <Windows.h>
#include <thread>
#include <memory>
#include <chrono>
#include <thread>
#include <string>

#include <unordered_map>
#include <mutex>
#include <functional>

#include <jni.h>
#include <jvmti.h>

#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/// Quando true, usa nomes Notch (ofuscados) para classes/campos/métodos do MC.
/// Setado automaticamente no attach() quando o cliente é Vanilla (sem Forge).
/// O nome "BADLION" é legado — atua como flag de "usar mapeamentos Notch".
inline auto BADLION_CLIENT = false;
inline auto CUSTOM_CLIENT = false;

/// DEBUG: quando true, pula hook de SwapBuffers + WndProc (sem menu/ESP).
/// O loop JNI (modulos) continua rodando normalmente.
/// Usar pra isolar se o crash no alt-tab vem dos hooks visuais ou do JNI/JVMTI.
inline constexpr auto SKIP_RENDER_HOOKS = false;

#include <gl/GL.h>

#include "hook/MinHook.h"

#include "libraries/imgui/imgui.h"
#include "libraries/imgui/imgui_impl_win32.h"
#include "libraries/imgui/imgui_impl_opengl2.h"
#include "libraries/imgui/imgui_internal.h"

#include "libraries/xorstr.h"
#include "version.h"
#include "wrapper/wrapper.h"
#include "utils/utils.h"
#include "utils/timer/timer.h"