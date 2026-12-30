#include "game_input.h"

#include "../../sdk/minecraft/mappings.h"

namespace {
	jclass global_class(JNIEnv* env, const char* name)
	{
		const auto cls = sdk::find_class(env, name);
		return cls ? static_cast<jclass>(env->NewGlobalRef(cls)) : nullptr;
	}

	struct event_queue {
		jclass cls = nullptr;
		jmethodID next = nullptr;

		event_queue(JNIEnv* env, const char* name) : cls(global_class(env, name))
		{
			if (cls)
				next = jni::find_static_method(env, cls, "next", "()Z");
		}

		void drain(JNIEnv* env) const
		{
			if (next)
				while (env->CallStaticBooleanMethod(cls, next)) {}
		}
	};

	struct game_bindings {
		event_queue mouse;
		event_queue keyboard;
		jclass minecraft = nullptr;
		jmethodID set_grabbed = nullptr;
		jfieldID instance = nullptr;
		jfieldID has_focus = nullptr;

		explicit game_bindings(JNIEnv* env)
			: mouse(env, "org.lwjgl.input.Mouse"), keyboard(env, "org.lwjgl.input.Keyboard"),
			  minecraft(global_class(env, "net.minecraft.client.Minecraft"))
		{
			if (mouse.cls)
				set_grabbed = jni::find_static_method(env, mouse.cls, "setGrabbed", "(Z)V");

			if (minecraft)
			{
				instance = jni::find_static_field(env, minecraft, "theMinecraft", "Lnet/minecraft/client/Minecraft;");
				has_focus = jni::find_field(env, minecraft, "inGameHasFocus", "Z");
			}
		}

		void set_focus(JNIEnv* env, bool focused) const
		{
			const jboolean value = focused ? JNI_TRUE : JNI_FALSE;

			if (set_grabbed)
				env->CallStaticVoidMethod(mouse.cls, set_grabbed, value);

			if (!instance || !has_focus)
				return;

			const jni::local_ref<> mc(env, env->GetStaticObjectField(minecraft, instance));
			if (mc)
				env->SetBooleanField(mc, has_focus, value);
		}
	};

	bool is_down(int key)
	{
		return (GetAsyncKeyState(key) & 0x8000) != 0;
	}
}

void game_input::sync_with_menu(bool menu_open)
{
	const auto env = welllovely::instance->get_env();
	if (!env)
		return;

	static const game_bindings game(env);
	static bool was_open = false;

	if (menu_open || was_open)
		game.set_focus(env, !menu_open);
	was_open = menu_open;

	if (menu_open)
	{
		game.keyboard.drain(env);
		game.mouse.drain(env);
	}
}

void game_input::poll(ImGuiIO& io)
{
	constexpr int buttons[] = { VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2 };
	for (int i = 0; i < 5; ++i)
		io.MouseDown[i] = is_down(buttons[i]);

	for (int key = 0; key < 256; ++key)
		io.KeysDown[key] = is_down(key);
}
