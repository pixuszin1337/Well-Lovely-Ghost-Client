#include "welllovely.h"
#include "class_dump.h"
#include "hooks/veh_hook.h"
#include "hooks/overlay_window.h"

#include "../sdk/minecraft/jvmti_util.h"
#include "../sdk/minecraft/minecraft.h"
#include "../sdk/minecraft/player/player.h"
#include "../sdk/minecraft/world/world.h"
#include "../sdk/input/input_hook.h"

#include "cheats/cheat.h"
#include "cheats/module_manager.h"
#include "cheats/config.h"

#include "cheats/impl/headers/aimbot.h"
#include "cheats/impl/headers/reach.h"
#include "cheats/impl/headers/strafe.h"
#include "cheats/impl/headers/autoclicker.h"
#include "cheats/impl/headers/sprint.h"
#include "cheats/impl/headers/esp.h"
#include "cheats/impl/headers/tracers.h"
#include "cheats/impl/headers/nametags.h"
#include "cheats/impl/headers/velocity.h"
#include "cheats/impl/headers/fullbright.h"
#include "cheats/impl/headers/nofall.h"
#include "cheats/impl/headers/hitboxes.h"
#include "cheats/impl/headers/configs.h"
#include "cheats/impl/headers/fastplace.h"
#include "cheats/impl/headers/nohurtcam.h"
#include "cheats/impl/headers/step.h"
#include "cheats/impl/headers/triggerbot.h"
#include "cheats/impl/headers/safewalk.h"
#include "cheats/impl/headers/noslowdown.h"
#include "cheats/impl/headers/criticals.h"
#include "cheats/impl/headers/wtap.h"
#include "cheats/impl/headers/invwalk.h"
#include "cheats/impl/headers/friends.h"
#include "cheats/impl/headers/notifications.h"
#include "cheats/impl/headers/nohitdelay.h"
#include "cheats/impl/headers/keepsprint.h"
#include "cheats/impl/headers/nojumpdelay.h"
#include "cheats/impl/headers/nousedelay.h"
#include "cheats/impl/headers/instantstop.h"
#include "cheats/impl/headers/timer.h"
#include "cheats/impl/headers/fastaccel.h"
#include "cheats/impl/headers/antidebuff.h"
#include "cheats/impl/headers/nullmove.h"
#include "cheats/impl/headers/sprintreset.h"
#include "cheats/impl/headers/fastmine.h"
#include "cheats/impl/headers/autoweapon.h"
#include "cheats/impl/headers/modoverlay.h"
#include "cheats/impl/headers/indicators.h"
#include "cheats/impl/headers/pointers.h"
#include "cheats/impl/headers/teams.h"
#include "cheats/impl/headers/antibot.h"
#include "cheats/impl/headers/autotool.h"
#include "cheats/impl/headers/autosoup.h"
#include "cheats/impl/headers/refill.h"
#include "cheats/impl/headers/autopot.h"
#include "cheats/impl/headers/chestesp.h"
#include "cheats/impl/headers/itemesp.h"
#include "cheats/impl/headers/trajectories.h"
#include "cheats/impl/headers/clutch.h"
#include "cheats/impl/headers/bridgeassist.h"
#include "cheats/impl/headers/blockin.h"
#include "cheats/impl/headers/nickhider.h"
#include "cheats/impl/headers/backtrack.h"
#include "cheats/impl/headers/hitselect.h"
#include "cheats/impl/headers/reachlimiter.h"
#include "cheats/impl/headers/clickassist.h"
#include "cheats/impl/headers/streamproof.h"
#include "cheats/impl/headers/autodestruct.h"
#include "../sdk/minecraft/packet/packet.h"

jvmtiEnv* jvmti_env;

bool welllovely::c_welllovely::attach()
{
	auto jvm_dll = wrapper::get_module_handle(xorstr_("jvm.dll"));

	auto created_java_vms = reinterpret_cast<sdk::t_createdvms>(wrapper::get_proc_address(xorstr_("JNI_GetCreatedJavaVMs"), jvm_dll));

	auto ret = created_java_vms(&vm, 1, nullptr);

	if (ret != JNI_OK)
		return false;

	ret = get_vm()->AttachCurrentThread(reinterpret_cast<void**>(&env), nullptr);

	if (ret != JNI_OK)
		return false;

	get_vm()->GetEnv(reinterpret_cast<void**>(&jvmti_env), JVMTI_VERSION_1_1);

	if (!jvmti_env)
		return false;

	CUSTOM_CLIENT = jvmti::find_loaded_class(env, [](const std::string& signature) {
		return signature.find("com/moonsworth/") != std::string::npos;
	});

	get_launchwrapper();

	sdk::detect_version();

	hook();

	input_hook::start();

	b_running = true;

	return true;
}

void welllovely::c_welllovely::run()
{
	sdk::instance = std::make_unique<sdk::c_minecraft>();

	auto manager = std::make_unique<modules::c_manager>();

	manager->add<c_reach>();
	manager->add<c_aimbot>();
	manager->add<c_autoclicker>();
	manager->add<c_backtrack>();
	manager->add<c_hitselect>();
	manager->add<c_reachlimiter>();
	manager->add<c_clickassist>();
	manager->add<c_strafe>();
	manager->add<c_sprint>();
	manager->add<c_esp>();
	manager->add<c_tracers>();
	manager->add<c_nametags>();
	manager->add<c_nickhider>();
	manager->add<c_velocity>();
	manager->add<c_hitboxes>();
	manager->add<c_fullbright>();
	manager->add<c_streamproof>();
	manager->add<c_nofall>();
	manager->add<c_triggerbot>();
	manager->add<c_fastplace>();
	manager->add<c_nohurtcam>();
	manager->add<c_step>();
	manager->add<c_safewalk>();
	manager->add<c_noslowdown>();
	manager->add<c_criticals>();
	manager->add<c_nohitdelay>();
	manager->add<c_keepsprint>();
	manager->add<c_wtap>();
	manager->add<c_invwalk>();
	manager->add<c_nojumpdelay>();
	manager->add<c_instantstop>();
	manager->add<c_nousedelay>();
	manager->add<c_gamespeed>();
	manager->add<c_fastaccel>();
	manager->add<c_friends>();
	manager->add<c_notifications>();
	manager->add<c_antidebuff>();
	manager->add<c_nullmove>();
	manager->add<c_sprintreset>();
	manager->add<c_fastmine>();
	manager->add<c_autoweapon>();
	manager->add<c_modoverlay>();
	manager->add<c_indicators>();
	manager->add<c_pointers>();
	manager->add<c_teams>();
	manager->add<c_antibot>();
	manager->add<c_autotool>();
	manager->add<c_autosoup>();
	manager->add<c_refill>();
	manager->add<c_autopot>();
	manager->add<c_chestesp>();
	manager->add<c_itemesp>();
	manager->add<c_trajectories>();
	manager->add<c_clutch>();
	manager->add<c_bridgeassist>();
	manager->add<c_blockin>();
	manager->add<c_autodestruct>();
	manager->add<c_configs>();

	modules::instance = std::move(manager);

	config::load_last();

	packet::init(get_env());

	while (b_running)
	{
		if (wrapper::get_async_keystate(VK_HOME))
			b_running = false;

		auto tick_env = get_env();
		if (!tick_env || tick_env->PushLocalFrame(512) < 0)
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
			continue;
		}

		if (tick_env->ExceptionCheck())
			tick_env->ExceptionClear();

		modules::instance->process_commands();

		{
			auto minecraft_inst = sdk::instance->get_minecraft();

			if (minecraft_inst)
			{
				auto local = std::make_shared<c_player>(sdk::instance->get_player(minecraft_inst));
				auto world = std::make_shared<c_world>(sdk::instance->get_world(minecraft_inst));

				auto screen = sdk::instance->get_current_screen(minecraft_inst);
				bool ingame = !screen;
				if (screen) tick_env->DeleteLocalRef(screen);

				modules::instance->on_tick(std::make_shared<c_context>(local, world, ingame, false, minecraft_inst));

				tick_env->DeleteLocalRef(minecraft_inst);
			}
		}

		tick_env->PopLocalFrame(nullptr);
		std::this_thread::sleep_for(std::chrono::milliseconds(5));
	}
}

void welllovely::c_welllovely::dispose()
{
	input_hook::stop();

	if (!SKIP_RENDER_HOOKS)
	{
		if (hooks::mc_hwnd && hooks::original_wndproc)
			SetWindowLongPtrA(hooks::mc_hwnd, GWLP_WNDPROC, (LONG_PTR)hooks::original_wndproc);

		if (CUSTOM_CLIENT)
		{
			veh::remove();
		}
		else
		{
			MH_DisableHook(MH_ALL_HOOKS);
			MH_Uninitialize();
		}

		std::this_thread::sleep_for(std::chrono::milliseconds(250));

		overlay::destroy();

		ImGui_ImplOpenGL2_Shutdown();
		if (hooks::gl_context && hooks::gl_context->m_glrenderctx)
			wglDeleteContext(hooks::gl_context->m_glrenderctx);
		ImGui::DestroyContext();
		ImGui_ImplWin32_Shutdown();
	}

	get_env()->DeleteGlobalRef(classloader_obj);
	get_vm()->DetachCurrentThread();

	env = nullptr;
	hooks::gl_context = nullptr;
	vm = nullptr;
}

void welllovely::c_welllovely::use_class_loader_of(const char* signature, const char* missing_message)
{
	const auto env = get_env();

	const auto owner = jvmti::find_loaded_class(env, [&](const std::string& s) { return s == signature; });
	if (!owner)
	{
		wrapper::dbg_log(missing_message);
		std::exit(0);
	}

	const jni::local_ref<jclass> class_cls(env, env->FindClass("java/lang/Class"));
	const auto get_class_loader = env->GetMethodID(class_cls, "getClassLoader", "()Ljava/lang/ClassLoader;");
	const jni::local_ref<> loader(env, env->CallObjectMethod(owner, get_class_loader));
	if (!loader)
	{
		wrapper::dbg_log("ClassLoader is null");
		std::exit(0);
	}

	const jni::local_ref<jclass> loader_cls(env, env->FindClass("java/lang/ClassLoader"));
	findclass_md = env->GetMethodID(loader_cls, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
	classloader_obj = env->NewGlobalRef(loader);
}

bool welllovely::c_welllovely::use_forge_class_loader()
{
	const auto env = get_env();

	const jni::local_ref<jclass> loader_cls(env, env->FindClass("net/minecraft/launchwrapper/LaunchClassLoader"));
	jni::clear_exception(env);
	if (!loader_cls)
		return false;

	const jni::local_ref<jclass> launch_cls(env, env->FindClass("net/minecraft/launchwrapper/Launch"));
	if (!launch_cls)
	{
		env->ExceptionClear();
		std::exit(0);
	}

	const auto loader_fid = env->GetStaticFieldID(launch_cls, "classLoader", "Lnet/minecraft/launchwrapper/LaunchClassLoader;");
	const jni::local_ref<> loader(env, env->GetStaticObjectField(launch_cls, loader_fid));
	findclass_md = env->GetMethodID(loader_cls, "findClass", "(Ljava/lang/String;)Ljava/lang/Class;");
	classloader_obj = env->NewGlobalRef(loader);
	return true;
}

void welllovely::c_welllovely::get_launchwrapper()
{
	if (CUSTOM_CLIENT)
	{
		use_class_loader_of("Lnet/minecraft/client/Minecraft;", "Minecraft class not found via JVMTI");
		class_dump::write_custom();
		return;
	}

	if (use_forge_class_loader())
		return;

	BADLION_CLIENT = true;
	wrapper::dbg_log("Vanilla MC detected, using Notch mappings");

	use_class_loader_of("Lave;", "Vanilla: Minecraft class (Lave;) not found, only 1.8.9 supported");
	sdk::version = sdk::e_version::v1_8_9;
	class_dump::write_vanilla();
}

void welllovely::c_welllovely::hook()
{
	if (SKIP_RENDER_HOOKS)
		return;

	auto swap_buffers_ptr = wrapper::get_proc_address(xorstr_("SwapBuffers"), wrapper::get_module_handle(xorstr_("Gdi32.dll")));

	if (CUSTOM_CLIENT)
	{
		veh::install(swap_buffers_ptr, hooks::swap_buffers_hk);
	}
	else
	{
		MH_Initialize();
		MH_CreateHook(swap_buffers_ptr, hooks::swap_buffers_hk, reinterpret_cast<void**>(&hooks::oswap_buffers));
		MH_EnableHook(MH_ALL_HOOKS);
	}
}

std::unique_ptr<welllovely::c_welllovely> welllovely::instance;
