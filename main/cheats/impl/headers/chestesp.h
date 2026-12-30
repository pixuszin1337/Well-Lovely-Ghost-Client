#pragma once

#include "box_esp.h"

class c_chestesp : public c_box_esp {
public:
	c_chestesp() : c_box_esp("Chest ESP", { "loadedTileEntityList", "c", "field_147482_g" }, std::chrono::milliseconds(500),
		{ 1.0, 0.0, IM_COL32(255, 170, 40, 235), 1.5f, IM_COL32(0, 0, 0, 180), 3.f }) {}

private:
	bool resolve(JNIEnv* env) override
	{
		const auto chest = sdk::find_class(env, sdk::mapped_class{ "net.minecraft.tileentity.TileEntityChest", "aqk" });
		const auto tile = sdk::find_class(env, sdk::mapped_class{ "net.minecraft.tileentity.TileEntity", "aqi" });
		const auto block_pos = sdk::find_class(env, sdk::mapped_class{ "net.minecraft.util.BlockPos", "dt" });
		if (!chest || !tile || !block_pos)
			return false;

		m_chest = static_cast<jclass>(env->NewGlobalRef(chest));
		m_pos = jni::find_field(env, tile, sdk::mapped_name{ "pos", "b", "field_174879_c" },
			sdk::mapped_class{ "Lnet/minecraft/util/BlockPos;", "Ldt;" });
		m_get_x = jni::find_method(env, block_pos, sdk::mapped_name{ "getX", "d", "func_177958_n" }, "()I");
		m_get_y = jni::find_method(env, block_pos, sdk::mapped_name{ "getY", "e", "func_177956_o" }, "()I");
		m_get_z = jni::find_method(env, block_pos, sdk::mapped_name{ "getZ", "f", "func_177952_p" }, "()I");
		return m_pos && m_get_x && m_get_y && m_get_z;
	}

	std::optional<sdk::vec3d> locate(JNIEnv* env, jobject tile) override
	{
		if (!env->IsInstanceOf(tile, m_chest))
			return std::nullopt;

		const auto pos = jni::get_object(env, tile, m_pos);
		if (!pos)
			return std::nullopt;

		return sdk::vec3d{
			static_cast<double>(env->CallIntMethod(pos, m_get_x)),
			static_cast<double>(env->CallIntMethod(pos, m_get_y)),
			static_cast<double>(env->CallIntMethod(pos, m_get_z)) };
	}

	jclass m_chest = nullptr;
	jfieldID m_pos = nullptr;
	jmethodID m_get_x = nullptr;
	jmethodID m_get_y = nullptr;
	jmethodID m_get_z = nullptr;
};
