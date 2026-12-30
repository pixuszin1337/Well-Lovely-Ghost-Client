#pragma once

#include "box_esp.h"

class c_itemesp : public c_box_esp {
public:
	c_itemesp() : c_box_esp("Item ESP", { "loadedEntityList", "n", "field_72996_f" }, std::chrono::milliseconds(300),
		{ 0.25, -0.125, IM_COL32(255, 215, 90, 225), 1.f, IM_COL32(0, 0, 0, 160), 2.f }) {}

private:
	bool resolve(JNIEnv* env) override
	{
		const auto item = sdk::find_class(env, sdk::mapped_class{ "net.minecraft.entity.item.EntityItem", "abt" });
		if (!item)
			return false;

		m_item = static_cast<jclass>(env->NewGlobalRef(item));
		m_x = jni::find_field(env, item, sdk::mapped_name{ "posX", "s", "field_70165_t" }, "D");
		m_y = jni::find_field(env, item, sdk::mapped_name{ "posY", "t", "field_70163_u" }, "D");
		m_z = jni::find_field(env, item, sdk::mapped_name{ "posZ", "u", "field_70161_v" }, "D");
		return m_x && m_y && m_z;
	}

	std::optional<sdk::vec3d> locate(JNIEnv* env, jobject entity) override
	{
		if (!env->IsInstanceOf(entity, m_item))
			return std::nullopt;

		return sdk::vec3d{ env->GetDoubleField(entity, m_x), env->GetDoubleField(entity, m_y), env->GetDoubleField(entity, m_z) };
	}

	jclass m_item = nullptr;
	jfieldID m_x = nullptr;
	jfieldID m_y = nullptr;
	jfieldID m_z = nullptr;
};
