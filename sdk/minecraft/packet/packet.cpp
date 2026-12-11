#include "packet.h"
#include "../../../main/welllovely.h"
#include "../jni_cache.h"

static jfieldID  s_sq_fid  = nullptr;
static jmethodID s_send_mid = nullptr;
static bool      s_resolved = false;

static jclass s_c03_cls = nullptr;
static jclass s_c04_cls = nullptr;
static jclass s_c0a_cls = nullptr;
static jclass s_c02_cls = nullptr;

static jmethodID s_c03_ctor = nullptr;
static jmethodID s_c04_ctor = nullptr;
static jmethodID s_c0a_ctor = nullptr;
static jmethodID s_c02_ctor = nullptr;

static jclass make_global(JNIEnv* env, const char* name)
{
	auto local = welllovely::instance->find_class_quiet(name);
	if (!local) return nullptr;
	auto global = (jclass)env->NewGlobalRef(local);
	env->DeleteLocalRef(local);
	return global;
}

void packet::init(JNIEnv* env)
{
	if (s_resolved) return;
	s_resolved = true;

	s_c03_cls = make_global(env,
		!BADLION_CLIENT ? xorstr_("net.minecraft.network.play.client.C03PacketPlayer") : xorstr_("mh"));
	if (s_c03_cls)
		s_c03_ctor = env->GetMethodID(s_c03_cls, xorstr_("<init>"), xorstr_("(Z)V"));

	s_c04_cls = make_global(env,
		!BADLION_CLIENT ? xorstr_("net.minecraft.network.play.client.C03PacketPlayer$C04PacketPlayerPosition") : xorstr_("mh$a"));
	if (s_c04_cls)
		s_c04_ctor = env->GetMethodID(s_c04_cls, xorstr_("<init>"), xorstr_("(DDDZ)V"));

	s_c0a_cls = make_global(env,
		!BADLION_CLIENT ? xorstr_("net.minecraft.network.play.client.C0APacketAnimation") : xorstr_("gg"));
	if (s_c0a_cls)
		s_c0a_ctor = env->GetMethodID(s_c0a_cls, xorstr_("<init>"), xorstr_("()V"));

	s_c02_cls = make_global(env,
		!BADLION_CLIENT ? xorstr_("net.minecraft.network.play.client.C02PacketUseEntity") : xorstr_("ge"));
	if (s_c02_cls)
		s_c02_ctor = env->GetMethodID(s_c02_cls, xorstr_("<init>"), xorstr_("()V"));

	if (env->ExceptionCheck()) env->ExceptionClear();
}

void packet::send(JNIEnv* env, jobject player, jobject pkt)
{
	if (!player || !pkt) return;

	auto p_cls = env->GetObjectClass(player);
	auto sq_fid = jni_cache::field(env, p_cls,
		CUSTOM_CLIENT ? xorstr_("sendQueue") : BADLION_CLIENT ? xorstr_("g") : xorstr_("field_71174_a"),
		xorstr_("Lnet/minecraft/client/network/NetHandlerPlayClient;"));
	env->DeleteLocalRef(p_cls);

	if (!sq_fid) { env->ExceptionClear(); return; }

	auto sendqueue = env->GetObjectField(player, sq_fid);
	if (!sendqueue) return;

	auto sq_cls = env->GetObjectClass(sendqueue);
	auto send_mid = jni_cache::method(env, sq_cls,
		CUSTOM_CLIENT ? xorstr_("addToSendQueue") : BADLION_CLIENT ? xorstr_("a") : xorstr_("func_147297_a"),
		xorstr_("(Lnet/minecraft/network/Packet;)V"));
	env->DeleteLocalRef(sq_cls);

	if (send_mid)
		env->CallVoidMethod(sendqueue, send_mid, pkt);
	else
		env->ExceptionClear();

	env->DeleteLocalRef(sendqueue);
}

jobject packet::build_c03_player(JNIEnv* env, bool on_ground)
{
	if (!s_c03_cls || !s_c03_ctor) return nullptr;
	auto pkt = env->NewObject(s_c03_cls, s_c03_ctor, (jboolean)on_ground);
	if (env->ExceptionCheck()) { env->ExceptionClear(); return nullptr; }
	return pkt;
}

jobject packet::build_c04_position(JNIEnv* env, double x, double y, double z, bool on_ground)
{
	if (!s_c04_cls || !s_c04_ctor) return nullptr;
	auto pkt = env->NewObject(s_c04_cls, s_c04_ctor, x, y, z, (jboolean)on_ground);
	if (env->ExceptionCheck()) { env->ExceptionClear(); return nullptr; }
	return pkt;
}

jobject packet::build_c0a_animation(JNIEnv* env)
{
	if (!s_c0a_cls || !s_c0a_ctor) return nullptr;
	auto pkt = env->NewObject(s_c0a_cls, s_c0a_ctor);
	if (env->ExceptionCheck()) { env->ExceptionClear(); return nullptr; }
	return pkt;
}

jobject packet::build_c02_use_entity(JNIEnv* env, int entity_id, int action)
{
	if (!s_c02_cls || !s_c02_ctor) return nullptr;
	auto pkt = env->NewObject(s_c02_cls, s_c02_ctor);
	if (!pkt) { if (env->ExceptionCheck()) env->ExceptionClear(); return nullptr; }

	auto cls = env->GetObjectClass(pkt);
	auto eid_fid = jni_cache::field(env, cls,
		CUSTOM_CLIENT ? xorstr_("entityId") : BADLION_CLIENT ? xorstr_("a") : xorstr_("field_149567_a"),
		xorstr_("I"));
	env->DeleteLocalRef(cls);

	if (eid_fid)
		env->SetIntField(pkt, eid_fid, entity_id);

	// action field is C02PacketUseEntity$Action enum — resolve and set
	auto action_enum_cls = welllovely::instance->find_class_quiet(
		!BADLION_CLIENT ? xorstr_("net.minecraft.network.play.client.C02PacketUseEntity$Action") : xorstr_("ge$a"));
	if (action_enum_cls)
	{
		const char* action_name = (action == 1) ? xorstr_("ATTACK") : xorstr_("INTERACT");
		auto action_sig = !BADLION_CLIENT
			? xorstr_("Lnet/minecraft/network/play/client/C02PacketUseEntity$Action;")
			: xorstr_("Lge$a;");
		auto action_sfid = env->GetStaticFieldID(action_enum_cls, action_name, action_sig);
		if (action_sfid)
		{
			auto action_obj = env->GetStaticObjectField(action_enum_cls, action_sfid);
			if (action_obj)
			{
				auto pkt_cls2 = env->GetObjectClass(pkt);
				auto act_fid = jni_cache::field(env, pkt_cls2,
					CUSTOM_CLIENT ? xorstr_("action") : BADLION_CLIENT ? xorstr_("b") : xorstr_("field_149566_b"),
					action_sig);
				env->DeleteLocalRef(pkt_cls2);
				if (act_fid)
					env->SetObjectField(pkt, act_fid, action_obj);
				env->DeleteLocalRef(action_obj);
			}
		}
		else if (env->ExceptionCheck())
			env->ExceptionClear();

		env->DeleteLocalRef(action_enum_cls);
	}

	return pkt;
}
