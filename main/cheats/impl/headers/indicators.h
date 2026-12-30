#pragma once

#include "impl.h"
#include "../../module.h"
#include "../../../../sdk/minecraft/mappings.h"

#include <algorithm>

class c_indicators : public c_module {
public:
	c_indicators() : c_module("Indicators", e_category::render) {}

	void on_draw(ImDrawList* draw) override
	{
		const auto env = welllovely::instance->get_env();
		if (!env)
			return;

		const jni::local_ref<> mc(env, sdk::instance->get_minecraft());
		if (!mc)
			return;

		const jni::local_ref<> player(env, sdk::instance->get_player(mc));
		if (!player || !resolve_inventory(env, player))
			return;

		const auto inventory = jni::get_object(env, player, m_inventory);
		if (!inventory || !resolve_armor(env, inventory))
			return;

		const jni::local_ref<jobjectArray> armor(env, env->GetObjectField(inventory, m_armor));
		if (armor)
			draw_armor(draw, env, armor);
	}

private:
	static constexpr float bar_width = 70.f;
	static constexpr float bar_height = 7.f;
	static constexpr float bar_step = bar_height + 10.f;

	bool resolve_inventory(JNIEnv* env, jobject player)
	{
		if (!m_inventory)
			m_inventory = jni::find_field(env, jni::class_of(env, player),
				sdk::mapped_name{ "inventory", "bo", "field_71071_by" },
				sdk::mapped_class{ "Lnet/minecraft/entity/player/InventoryPlayer;", "Ladz;" });
		return m_inventory;
	}

	bool resolve_armor(JNIEnv* env, jobject inventory)
	{
		if (m_armor && m_damage && m_max_damage)
			return true;

		const auto stack = sdk::find_class(env, sdk::mapped_class{ "net.minecraft.item.ItemStack", "add" });
		if (!stack)
			return false;

		m_armor = jni::find_field(env, jni::class_of(env, inventory),
			sdk::mapped_name{ "armorInventory", "c", "field_70460_c" },
			sdk::mapped_class{ "[Lnet/minecraft/item/ItemStack;", "[Ladd;" });
		m_damage = jni::find_field(env, stack, sdk::mapped_name{ "itemDamage", "i", "field_77991_d" }, "I");
		m_max_damage = jni::find_method(env, stack, sdk::mapped_name{ "getMaxDamage", "d", "func_77958_k" }, "()I");
		return m_armor && m_damage && m_max_damage;
	}

	float durability(JNIEnv* env, jobject stack) const
	{
		jint max_damage = env->CallIntMethod(stack, m_max_damage);
		if (env->ExceptionCheck())
		{
			env->ExceptionClear();
			max_damage = 0;
		}

		if (max_damage == 0)
			return 1.f;
		if (max_damage < 0)
			return -1.f;

		const jint damage = env->GetIntField(stack, m_damage);
		return (std::min)(1.f - static_cast<float>(damage) / static_cast<float>(max_damage), 1.f);
	}

	void draw_armor(ImDrawList* draw, JNIEnv* env, jobjectArray armor) const
	{
		const jsize count = (std::min)(env->GetArrayLength(armor), jsize{ 4 });
		const ImVec2 display = ImGui::GetIO().DisplaySize;
		const float right = display.x - 20.f;
		const float left = right - bar_width;
		float y = (display.y - (count * bar_step - 10.f)) * 0.5f;

		for (jsize i = 0; i < count; ++i, y += bar_step)
		{
			const jni::local_ref<> stack(env, env->GetObjectArrayElement(armor, i));
			if (!stack)
			{
				jni::clear_exception(env);
				continue;
			}

			const float fraction = durability(env, stack);
			if (fraction < 0.f)
				continue;

			const ImU32 color = IM_COL32((int)((1.f - fraction) * 255.f), (int)(fraction * 220.f + 35.f), 60, 255);
			draw->AddRectFilled({ left - 1.f, y - 1.f }, { right + 1.f, y + bar_height + 1.f }, IM_COL32(0, 0, 0, 180));
			draw->AddRectFilled({ left, y }, { left + bar_width * fraction, y + bar_height }, color);
		}
	}

	jfieldID m_inventory = nullptr;
	jfieldID m_armor = nullptr;
	jfieldID m_damage = nullptr;
	jmethodID m_max_damage = nullptr;
};
