#include "player.h"

#include "../axisaligned/axisalignedbb.h"
#include "../mappings.h"

#include <optional>

namespace {
	using sdk::mapped_name;

	struct mapped_vec {
		mapped_name x, y, z;
	};

	constexpr mapped_vec position{ { "posX", "s", "field_70165_t" }, { "posY", "t", "field_70163_u" }, { "posZ", "u", "field_70161_v" } };
	constexpr mapped_vec last_tick_position{ { "lastTickPosX", "P", "field_70142_S" }, { "lastTickPosY", "Q", "field_70137_T" }, { "lastTickPosZ", "R", "field_70136_U" } };
	constexpr mapped_vec motion{ { "motionX", "v", "field_70159_w" }, { "motionY", "w", "field_70181_x" }, { "motionZ", "x", "field_70179_y" } };

	constexpr mapped_name yaw_field{ "rotationYaw", "y", "field_70177_z" };
	constexpr mapped_name prev_yaw_field{ "prevRotationYaw", "A", "field_70126_B" };
	constexpr mapped_name pitch_field{ "rotationPitch", "z", "field_70125_A" };
	constexpr mapped_name hurt_time_field{ "hurtTime", "au", "field_70737_aN" };
	constexpr mapped_name move_forward_field{ "moveForward", "ba", "field_70701_bs" };
	constexpr mapped_name move_strafe_field{ "moveStrafing", "aZ", "field_70702_br" };
	constexpr mapped_name on_ground_field{ "onGround", "C", "field_70122_E" };
	constexpr mapped_name fall_distance_field{ "fallDistance", "S", "field_70143_R" };

	JNIEnv* env()
	{
		return welllovely::instance->get_env();
	}

	std::optional<sdk::vec3d> read_vec(jobject object, const mapped_vec& names)
	{
		const auto cls = jni::class_of(env(), object);
		const auto x = jni::find_field(env(), cls, names.x, "D");
		const auto y = jni::find_field(env(), cls, names.y, "D");
		const auto z = jni::find_field(env(), cls, names.z, "D");
		if (!x || !y || !z)
			return std::nullopt;

		return sdk::vec3d{ env()->GetDoubleField(object, x), env()->GetDoubleField(object, y), env()->GetDoubleField(object, z) };
	}
}

c_player::c_player(jobject obj) : player_obj(obj) {}

c_player::~c_player()
{
	env()->DeleteLocalRef(player_obj);
}

bool c_player::is_invisible()
{
	return jni::call<bool>(env(), player_obj, mapped_name{ "isInvisible", "ax", "func_82150_aj" });
}

bool c_player::is_sprinting()
{
	return jni::call<bool>(env(), player_obj, mapped_name{ "isSprinting", "bE", "func_70051_ag" });
}

float c_player::get_ai_move_speed()
{
	return jni::call<float>(env(), player_obj, mapped_name{ "getAIMoveSpeed", "bK", "func_110611_ar" }, -1.0f);
}

float c_player::get_health()
{
	return jni::call<float>(env(), player_obj, mapped_name{ "getHealth", "bn", "func_110143_aJ" }, 1337.f);
}

float c_player::get_hurt_time()
{
	return static_cast<float>(jni::get<int>(env(), player_obj, hurt_time_field));
}

void c_player::set_hurt_time(int v)
{
	jni::set(env(), player_obj, hurt_time_field, v);
}

float c_player::get_moveforward()
{
	return jni::get<float>(env(), player_obj, move_forward_field);
}

void c_player::set_move_forward(float v)
{
	jni::set(env(), player_obj, move_forward_field, v);
}

float c_player::get_movestrafe()
{
	return jni::get<float>(env(), player_obj, move_strafe_field);
}

void c_player::set_move_strafe(float v)
{
	jni::set(env(), player_obj, move_strafe_field, v);
}

bool c_player::is_on_ground()
{
	return jni::get<bool>(env(), player_obj, on_ground_field);
}

void c_player::set_on_ground(bool v)
{
	jni::set(env(), player_obj, on_ground_field, v);
}

float c_player::get_fall_distance()
{
	return jni::get<float>(env(), player_obj, fall_distance_field);
}

void c_player::set_fall_distance(float v)
{
	jni::set(env(), player_obj, fall_distance_field, v);
}

float c_player::get_yaw()
{
	return jni::get<float>(env(), player_obj, yaw_field);
}

void c_player::set_yaw(float yaw)
{
	jni::set(env(), player_obj, yaw_field, yaw);
}

void c_player::add_yaw(float delta)
{
	for (const auto& name : { yaw_field, prev_yaw_field })
		jni::set(env(), player_obj, name, jni::get<float>(env(), player_obj, name) + delta);
}

float c_player::get_pitch()
{
	return jni::get<float>(env(), player_obj, pitch_field);
}

void c_player::set_pitch(float pitch)
{
	jni::set(env(), player_obj, pitch_field, pitch);
}

sdk::vec3d c_player::get_motion_vector()
{
	return read_vec(player_obj, motion).value_or(sdk::vec3d{});
}

void c_player::get_motion_vector(sdk::vec3d vec)
{
	jni::set(env(), player_obj, motion.x, vec.x);
	jni::set(env(), player_obj, motion.y, vec.y);
	jni::set(env(), player_obj, motion.z, vec.z);
}

sdk::vec3d c_player::get_position()
{
	return read_vec(player_obj, position).value_or(sdk::vec3d{});
}

sdk::vec3d c_player::get_last_tick_pos()
{
	const auto last = read_vec(player_obj, last_tick_position);
	return last ? *last : get_position();
}

double c_player::get_distance_to(std::shared_ptr<c_player> other)
{
	const auto from = get_position();
	const auto to = other->get_position();
	return sdk::util::distance(from.x, from.y, from.z, to.x, to.y, to.z);
}

std::string c_player::get_name()
{
	const auto name = jni::call_object(env(), player_obj, mapped_name{ "getName", "e_", "func_70005_c_" }, "()Ljava/lang/String;");
	return jni::to_string(env(), name);
}

void c_player::set_sprinting(bool value)
{
	const auto cls = jni::class_of(env(), player_obj);
	if (const auto id = jni::find_method(env(), cls, mapped_name{ "setSprinting", "d", "func_70031_b" }, "(Z)V"))
		env()->CallVoidMethod(player_obj, id, static_cast<jboolean>(value));
}

std::shared_ptr<c_axisalignedbb> c_player::get_bounding_box()
{
	auto box = jni::get_object(env(), player_obj, mapped_name{ "boundingBox", "f", "field_70121_D" },
		sdk::mapped_class{ "Lnet/minecraft/util/AxisAlignedBB;", "Laug;" });
	return std::make_shared<c_axisalignedbb>(box.release());
}

void c_player::set_bounding_box(s_axisalignedbb bb)
{
	const auto env = ::env();

	auto aabb_cls = welllovely::instance->find_class_quiet(
		!BADLION_CLIENT ? xorstr_("net.minecraft.util.AxisAlignedBB") : xorstr_("aug"));
	if (!aabb_cls)
		return;

	auto ctor = env->GetMethodID(aabb_cls, xorstr_("<init>"), xorstr_("(DDDDDD)V"));
	if (!ctor)
	{
		env->ExceptionClear();
		env->DeleteLocalRef(aabb_cls);
		return;
	}

	auto new_bb = env->NewObject(aabb_cls, ctor,
		static_cast<jdouble>(bb.minX), static_cast<jdouble>(bb.minY), static_cast<jdouble>(bb.minZ),
		static_cast<jdouble>(bb.maxX), static_cast<jdouble>(bb.maxY), static_cast<jdouble>(bb.maxZ));
	env->DeleteLocalRef(aabb_cls);

	if (!new_bb)
	{
		env->ExceptionClear();
		return;
	}

	auto ent_cls = env->GetObjectClass(player_obj);

	if (CUSTOM_CLIENT)
	{
		auto set_bb_mid = env->GetMethodID(ent_cls, xorstr_("setEntityBoundingBox"),
			xorstr_("(Lnet/minecraft/util/AxisAlignedBB;)V"));
		env->DeleteLocalRef(ent_cls);

		if (set_bb_mid)
			env->CallVoidMethod(player_obj, set_bb_mid, new_bb);
		else
			env->ExceptionClear();
	}
	else
	{
		auto bb_fid = env->GetFieldID(ent_cls,
			BADLION_CLIENT ? xorstr_("f") : xorstr_("field_70121_D"),
			!BADLION_CLIENT ? xorstr_("Lnet/minecraft/util/AxisAlignedBB;") : xorstr_("Laug;"));
		env->DeleteLocalRef(ent_cls);

		if (bb_fid)
			env->SetObjectField(player_obj, bb_fid, new_bb);
		else
			env->ExceptionClear();
	}

	env->DeleteLocalRef(new_bb);
}
