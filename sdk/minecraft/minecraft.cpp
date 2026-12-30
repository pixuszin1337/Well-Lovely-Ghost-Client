#include "minecraft.h"
#include "mappings.h"
#include "../utils/wl_log.h"

std::unique_ptr<sdk::c_minecraft> sdk::instance;

namespace {
	using sdk::mapped_class;
	using sdk::mapped_name;

	constexpr mapped_class minecraft_class{ "net.minecraft.client.Minecraft", "ave" };
	constexpr mapped_name gamma_field{ "gammaSetting", "aJ", "field_74333_Y" };

	JNIEnv* env()
	{
		return welllovely::instance->get_env();
	}

	jni::local_ref<> mouse_over(jobject mc)
	{
		return jni::get_object(env(), mc, mapped_name{ "objectMouseOver", "s", "field_71476_x" },
			mapped_class{ "Lnet/minecraft/util/MovingObjectPosition;", "Lauh;" });
	}

	jni::local_ref<> game_settings(jobject mc)
	{
		return jni::get_object(env(), mc, mapped_name{ "gameSettings", "t", "field_71474_y" },
			mapped_class{ "Lnet/minecraft/client/settings/GameSettings;", "Lavh;" });
	}
}

void sdk::detect_version()
{
	if (sdk::version == e_version::unknown)
		sdk::version = sdk::find_class(env(), "net.minecraft.block.state.IBlockState") ? e_version::v1_8_9 : e_version::v1_7_10;
}

jobject sdk::c_minecraft::get_minecraft()
{
	const auto cls = sdk::find_class(env(), minecraft_class);
	if (!cls)
		return nullptr;

	const auto id = jni::find_static_field(env(), cls, mapped_name{ "theMinecraft", "S", "field_71432_P" },
		mapped_class{ "Lnet/minecraft/client/Minecraft;", "Lave;" });
	return id ? env()->GetStaticObjectField(cls, id) : nullptr;
}

jobject sdk::c_minecraft::get_player(jobject mc)
{
	const auto type = sdk::pick("Lnet/minecraft/client/entity/EntityClientPlayerMP;", "Lnet/minecraft/client/entity/EntityPlayerSP;");
	return jni::get_object(env(), mc, mapped_name{ "thePlayer", "h", "field_71439_g" }, mapped_class{ type, "Lbew;" }).release();
}

jobject sdk::c_minecraft::get_world(jobject mc)
{
	return jni::get_object(env(), mc, mapped_name{ "theWorld", "f", "field_71441_e" },
		mapped_class{ "Lnet/minecraft/client/multiplayer/WorldClient;", "Lbdb;" }).release();
}

jobject sdk::c_minecraft::get_current_screen(jobject mc)
{
	return jni::get_object(env(), mc, mapped_name{ "currentScreen", "m", "field_71462_r" },
		mapped_class{ "Lnet/minecraft/client/gui/GuiScreen;", "Laxu;" }).release();
}

jobject sdk::c_minecraft::get_entity_over(jobject mc)
{
	return jni::get_object(env(), mouse_over(mc), mapped_name{ "entityHit", "d", "field_72308_g" },
		mapped_class{ "Lnet/minecraft/entity/Entity;", "Lpk;" }).release();
}

bool sdk::c_minecraft::is_looking_at_block(jobject mc)
{
	constexpr int block = 1;
	const auto type = jni::get_object(env(), mouse_over(mc), mapped_name{ "typeOfHit", "a", "field_72313_a" },
		mapped_class{ "Lnet/minecraft/util/MovingObjectPosition$MovingObjectType;", "Lauh$a;" });
	return jni::call<int>(env(), type, "ordinal") == block;
}

float sdk::c_minecraft::get_partial_ticks(jobject mc)
{
	const auto timer = jni::get_object(env(), mc, mapped_name{ "timer", "Y", "field_71428_T" },
		mapped_class{ "Lnet/minecraft/util/Timer;", "Lavl;" });
	return jni::get<float>(env(), timer, mapped_name{ "renderPartialTicks", "c", "field_74281_c" }, 1.0f);
}

float sdk::c_minecraft::get_gamma(jobject mc)
{
	return jni::get<float>(env(), game_settings(mc), gamma_field, 1.0f);
}

void sdk::c_minecraft::set_gamma(jobject mc, float value)
{
	jni::set(env(), game_settings(mc), gamma_field, value);
}

std::string sdk::c_minecraft::get_server_ip(jobject mc)
{
	const auto server = jni::call_object(env(), mc, mapped_name{ "getCurrentServerData", "C", "func_147104_D" },
		mapped_class{ "()Lnet/minecraft/client/multiplayer/ServerData;", "()Lbhy;" });
	const auto ip = jni::get_object(env(), server, mapped_name{ "serverIP", "a", "field_78845_b" }, "Ljava/lang/String;");
	return jni::to_string(env(), ip);
}

extern jvmtiEnv* jvmti_env;

void sdk::c_minecraft::click_mouse(jobject mc)
{
	if (!mc)
		return;

	auto env = welllovely::instance->get_env();
	auto cls = env->GetObjectClass(mc);

	auto lcc_fid = env->GetFieldID(cls, CUSTOM_CLIENT ? xorstr_("leftClickCounter") : BADLION_CLIENT ? xorstr_("ag") : xorstr_("field_71429_W"), xorstr_("I"));

	if (lcc_fid)
		env->SetIntField(mc, lcc_fid, 0);
	else
		env->ExceptionClear();

	if (CUSTOM_CLIENT)
	{
		env->DeleteLocalRef(cls);
		HWND hwnd = welllovely::hooks::mc_hwnd;
		if (hwnd)
		{
			RECT rc;
			GetClientRect(hwnd, &rc);
			LPARAM lp = MAKELPARAM(rc.right / 2, rc.bottom / 2);
			PostMessageA(hwnd, WM_LBUTTONDOWN, MK_LBUTTON, lp);
			PostMessageA(hwnd, WM_LBUTTONUP, 0, lp);
		}
	}
	else
	{
		auto click_mid = env->GetMethodID(cls,
			BADLION_CLIENT ? xorstr_("aw") : xorstr_("func_147116_af"), xorstr_("()V"));

		env->DeleteLocalRef(cls);

		if (!click_mid)
		{
			env->ExceptionClear();
			return;
		}

		env->CallVoidMethod(mc, click_mid);
	}
}

static jfieldID s_move_fids[4] = { nullptr, nullptr, nullptr, nullptr };
static jfieldID s_move_pressed_fid = nullptr;
static bool     s_move_resolved = false;

bool sdk::c_minecraft::get_move_input(jobject mc, float& forward, float& strafe)
{
	forward = 0.0f;
	strafe = 0.0f;
	if (!mc) return false;
	auto env = welllovely::instance->get_env();

	if (!s_move_resolved)
	{
		s_move_resolved = true;

		jclass kb_cls = nullptr;
		if (BADLION_CLIENT)
			kb_cls = welllovely::instance->find_class_quiet(xorstr_("avf"));
		else
			kb_cls = welllovely::instance->find_class_quiet(xorstr_("net.minecraft.client.settings.KeyBinding"));

		if (!kb_cls) return false;

		char* kb_sig = nullptr;
		jvmti_env->GetClassSignature(kb_cls, &kb_sig, nullptr);
		if (!kb_sig) { env->DeleteLocalRef(kb_cls); return false; }

		auto gs = game_settings(mc).release();
		if (!gs) { jvmti_env->Deallocate((unsigned char*)kb_sig); env->DeleteLocalRef(kb_cls); return false; }

		auto gs_cls = env->GetObjectClass(gs);

		if (!BADLION_CLIENT)
		{
			s_move_fids[0] = env->GetFieldID(gs_cls, CUSTOM_CLIENT ? xorstr_("keyBindForward") : xorstr_("field_74351_w"), kb_sig);
			if (!s_move_fids[0] && env->ExceptionCheck()) env->ExceptionClear();

			s_move_fids[1] = env->GetFieldID(gs_cls, CUSTOM_CLIENT ? xorstr_("keyBindBack") : xorstr_("field_74368_aC"), kb_sig);
			if (!s_move_fids[1] && env->ExceptionCheck()) env->ExceptionClear();

			s_move_fids[2] = env->GetFieldID(gs_cls, CUSTOM_CLIENT ? xorstr_("keyBindLeft") : xorstr_("field_74370_x"), kb_sig);
			if (!s_move_fids[2] && env->ExceptionCheck()) env->ExceptionClear();

			s_move_fids[3] = env->GetFieldID(gs_cls, CUSTOM_CLIENT ? xorstr_("keyBindRight") : xorstr_("field_74366_y"), kb_sig);
			if (!s_move_fids[3] && env->ExceptionCheck()) env->ExceptionClear();
		}

		if (s_move_fids[0] || s_move_fids[1] || s_move_fids[2] || s_move_fids[3])
		{
			s_move_pressed_fid = env->GetFieldID(kb_cls,
				CUSTOM_CLIENT ? xorstr_("pressed") : BADLION_CLIENT ? xorstr_("h") : xorstr_("field_74513_e"),
				xorstr_("Z"));

			if (!s_move_pressed_fid && env->ExceptionCheck())
				env->ExceptionClear();
		}

		jvmti_env->Deallocate((unsigned char*)kb_sig);
		env->DeleteLocalRef(kb_cls);
		env->DeleteLocalRef(gs_cls);
		env->DeleteLocalRef(gs);
	}

	if (!s_move_pressed_fid) return false;

	auto gs = game_settings(mc).release();
	if (!gs) return false;

	bool ok = true;
	bool pressed[4] = { false, false, false, false };
	for (int i = 0; i < 4; i++)
	{
		if (!s_move_fids[i])
		{
			ok = false;
			continue;
		}

		auto kb = env->GetObjectField(gs, s_move_fids[i]);
		if (!kb) { ok = false; if (env->ExceptionCheck()) env->ExceptionClear(); continue; }

		pressed[i] = env->GetBooleanField(kb, s_move_pressed_fid) != JNI_FALSE;
		env->DeleteLocalRef(kb);
	}
	env->DeleteLocalRef(gs);

	if (!ok) return false;

	forward = (pressed[0] ? 1.0f : 0.0f) - (pressed[1] ? 1.0f : 0.0f);
	strafe  = (pressed[2] ? 1.0f : 0.0f) - (pressed[3] ? 1.0f : 0.0f);
	return true;
}

static jfieldID s_use_fid       = nullptr;
static jfieldID s_use_pressed_fid = nullptr;
static bool     s_use_resolved  = false;

void sdk::c_minecraft::set_use_key_pressed(jobject mc, bool value)
{
	if (!mc) return;
	auto env = welllovely::instance->get_env();

	if (!s_use_resolved)
	{
		s_use_resolved = true;

		jclass kb_cls = nullptr;
		if (BADLION_CLIENT)
			kb_cls = welllovely::instance->find_class_quiet(xorstr_("avf"));
		else
			kb_cls = welllovely::instance->find_class_quiet(xorstr_("net.minecraft.client.settings.KeyBinding"));

		if (!kb_cls) return;

		char* kb_sig = nullptr;
		jvmti_env->GetClassSignature(kb_cls, &kb_sig, nullptr);
		if (!kb_sig) { env->DeleteLocalRef(kb_cls); return; }

		auto gs = game_settings(mc).release();
		if (!gs) { jvmti_env->Deallocate((unsigned char*)kb_sig); env->DeleteLocalRef(kb_cls); return; }

		auto gs_cls = env->GetObjectClass(gs);

		s_use_fid = env->GetFieldID(gs_cls,
			CUSTOM_CLIENT ? xorstr_("keyBindUse") : BADLION_CLIENT ? xorstr_("r") : xorstr_("field_74324_g"),
			kb_sig);

		if (!s_use_fid && env->ExceptionCheck()) env->ExceptionClear();

		if (s_use_fid)
		{
			s_use_pressed_fid = env->GetFieldID(kb_cls,
				CUSTOM_CLIENT ? xorstr_("pressed") : BADLION_CLIENT ? xorstr_("h") : xorstr_("field_74513_e"),
				xorstr_("Z"));

			if (!s_use_pressed_fid && env->ExceptionCheck()) env->ExceptionClear();
		}

		jvmti_env->Deallocate((unsigned char*)kb_sig);
		env->DeleteLocalRef(kb_cls);
		env->DeleteLocalRef(gs_cls);
		env->DeleteLocalRef(gs);
	}

	if (!s_use_fid || !s_use_pressed_fid) return;

	auto gs = game_settings(mc).release();
	if (!gs) return;

	auto kb = env->GetObjectField(gs, s_use_fid);
	env->DeleteLocalRef(gs);
	if (!kb) return;

	env->SetBooleanField(kb, s_use_pressed_fid, value ? JNI_TRUE : JNI_FALSE);
	env->DeleteLocalRef(kb);
}

void sdk::c_minecraft::right_click_mouse(jobject mc)
{
	if (!mc)
		return;

	if (CUSTOM_CLIENT)
	{
		HWND hwnd = welllovely::hooks::mc_hwnd;
		if (hwnd)
		{
			RECT rc;
			GetClientRect(hwnd, &rc);
			LPARAM lp = MAKELPARAM(rc.right / 2, rc.bottom / 2);
			PostMessageA(hwnd, WM_RBUTTONDOWN, MK_RBUTTON, lp);
		}
		return;
	}

	auto env = welllovely::instance->get_env();
	auto cls = env->GetObjectClass(mc);

	auto mid = env->GetMethodID(cls,
		BADLION_CLIENT ? xorstr_("ak") : xorstr_("func_147121_ag"), xorstr_("()V"));

	env->DeleteLocalRef(cls);

	if (!mid)
	{
		env->ExceptionClear();
		return;
	}

	env->CallVoidMethod(mc, mid);
	if (env->ExceptionCheck())
		env->ExceptionClear();
}

void sdk::c_minecraft::right_click_release(jobject mc)
{
	if (!mc)
		return;

	if (CUSTOM_CLIENT)
	{
		HWND hwnd = welllovely::hooks::mc_hwnd;
		if (hwnd)
		{
			RECT rc;
			GetClientRect(hwnd, &rc);
			LPARAM lp = MAKELPARAM(rc.right / 2, rc.bottom / 2);
			PostMessageA(hwnd, WM_RBUTTONUP, 0, lp);
		}
	}
}

void sdk::c_minecraft::window_click(jobject mc, int slot, int mouse_btn, int mode)
{
	if (!mc)
		return;

	auto env = welllovely::instance->get_env();
	if (!env)
		return;

	send_open_inventory_packet(mc);

	auto player = get_player(mc);
	if (!player)
		return;

	auto mc_cls = env->GetObjectClass(mc);
	auto pc_fid = env->GetFieldID(mc_cls,
		CUSTOM_CLIENT ? xorstr_("playerController") : BADLION_CLIENT ? xorstr_("c") : xorstr_("field_71442_b"),
		!BADLION_CLIENT ? xorstr_("Lnet/minecraft/client/multiplayer/PlayerControllerMP;") : xorstr_("Lbje;"));
	env->DeleteLocalRef(mc_cls);

	if (!pc_fid)
	{
		env->ExceptionClear();
		env->DeleteLocalRef(player);
		wl::log("WC: playerController fid FALHOU");
		return;
	}

	auto pc = env->GetObjectField(mc, pc_fid);
	if (!pc)
	{
		env->DeleteLocalRef(player);
		wl::log("WC: playerController obj nulo");
		return;
	}

	auto pc_cls = env->GetObjectClass(pc);
	auto mid = env->GetMethodID(pc_cls,
		CUSTOM_CLIENT ? xorstr_("windowClick") : BADLION_CLIENT ? xorstr_("a") : xorstr_("func_78764_a"),
		xorstr_("(IIIILnet/minecraft/entity/player/EntityPlayer;)Lnet/minecraft/item/ItemStack;"));
	env->DeleteLocalRef(pc_cls);

	if (!mid)
	{
		env->ExceptionClear();
		env->DeleteLocalRef(pc);
		env->DeleteLocalRef(player);
		wl::log("WC: windowClick mid FALHOU");
		return;
	}

	wl::log("WC: click slot=%d btn=%d mode=%d", slot, mouse_btn, mode);
	auto res = env->CallObjectMethod(pc, mid, (jint)0, (jint)slot, (jint)mouse_btn, (jint)mode, player);
	if (env->ExceptionCheck())
		env->ExceptionClear();

	if (res)
		env->DeleteLocalRef(res);

	env->DeleteLocalRef(pc);
	env->DeleteLocalRef(player);
}

void sdk::c_minecraft::send_open_inventory_packet(jobject mc)
{
	if (!mc)
		return;

	auto env = welllovely::instance->get_env();
	if (!env)
		return;

	auto player = get_player(mc);
	if (!player)
		return;

	auto enum_cls = welllovely::instance->find_class_quiet(
		!BADLION_CLIENT ? xorstr_("net.minecraft.network.play.client.C16PacketClientStatus$EnumState") : xorstr_("gi$a"));
	if (!enum_cls)
	{
		env->DeleteLocalRef(player);
		wl::log("C16: classe do enum NAO achada");
		return;
	}

	auto state_fid = env->GetStaticFieldID(enum_cls, xorstr_("OPEN_INVENTORY_ACHIEVEMENT"),
		xorstr_("Lnet/minecraft/network/play/client/C16PacketClientStatus$EnumState;"));
	if (!state_fid)
	{
		env->ExceptionClear();
		env->DeleteLocalRef(enum_cls);
		env->DeleteLocalRef(player);
		wl::log("C16: campo do enum NAO achado");
		return;
	}

	auto state = env->GetStaticObjectField(enum_cls, state_fid);
	env->DeleteLocalRef(enum_cls);

	if (!state)
	{
		env->DeleteLocalRef(player);
		return;
	}

	auto pkt_cls = welllovely::instance->find_class_quiet(
		!BADLION_CLIENT ? xorstr_("net.minecraft.network.play.client.C16PacketClientStatus") : xorstr_("gi"));
	if (!pkt_cls)
	{
		env->DeleteLocalRef(state);
		env->DeleteLocalRef(player);
		return;
	}

	auto ctor = env->GetMethodID(pkt_cls, xorstr_("<init>"),
		xorstr_("(Lnet/minecraft/network/play/client/C16PacketClientStatus$EnumState;)V"));
	if (!ctor)
	{
		env->ExceptionClear();
		env->DeleteLocalRef(pkt_cls);
		env->DeleteLocalRef(state);
		env->DeleteLocalRef(player);
		wl::log("C16: ctor NAO achado");
		return;
	}

	auto pkt = env->NewObject(pkt_cls, ctor, state);
	env->DeleteLocalRef(pkt_cls);

	if (!pkt)
	{
		if (env->ExceptionCheck()) env->ExceptionClear();
		env->DeleteLocalRef(state);
		env->DeleteLocalRef(player);
		wl::log("C16: NewObject falhou");
		return;
	}

	auto p_cls = env->GetObjectClass(player);
	auto sq_fid = env->GetFieldID(p_cls,
		CUSTOM_CLIENT ? xorstr_("sendQueue") : BADLION_CLIENT ? xorstr_("g") : xorstr_("field_71174_a"),
		xorstr_("Lnet/minecraft/client/network/NetHandlerPlayClient;"));
	env->DeleteLocalRef(p_cls);

	if (!sq_fid)
	{
		env->ExceptionClear();
		env->DeleteLocalRef(pkt);
		env->DeleteLocalRef(state);
		env->DeleteLocalRef(player);
		wl::log("C16: sendQueue fid NAO achado");
		return;
	}

	auto sendqueue = env->GetObjectField(player, sq_fid);
	if (sendqueue)
	{
		auto sq_cls = env->GetObjectClass(sendqueue);
		auto send_mid = env->GetMethodID(sq_cls,
			CUSTOM_CLIENT ? xorstr_("addToSendQueue") : BADLION_CLIENT ? xorstr_("a") : xorstr_("func_147297_a"),
			xorstr_("(Lnet/minecraft/network/Packet;)V"));
		env->DeleteLocalRef(sq_cls);

		if (send_mid)
		{
			env->CallVoidMethod(sendqueue, send_mid, pkt);
			wl::log("C16: enviado OK");
		}
		else
			env->ExceptionClear();

		env->DeleteLocalRef(sendqueue);
	}

	env->DeleteLocalRef(pkt);
	env->DeleteLocalRef(state);
	env->DeleteLocalRef(player);
}
