#pragma once

#include "impl.h"
#include "../../module.h"

#include <deque>
#include <unordered_map>

struct backtrack_record {
	sdk::vec3d position;
	int64_t timestamp_ms;
};

class c_backtrack : public c_module {
	static inline c_backtrack* s_instance = nullptr;
	static inline jfieldID s_id_fid = nullptr;
	static inline bool s_resolved = false;

	static void resolve_fields(JNIEnv* env, jobject entity)
	{
		if (s_resolved) return;
		s_resolved = true;
		auto cls = env->GetObjectClass(entity);
		s_id_fid = env->GetFieldID(cls,
			CUSTOM_CLIENT ? xorstr_("entityId") : BADLION_CLIENT ? xorstr_("a") : xorstr_("field_145783_c"),
			xorstr_("I"));
		if (!s_id_fid && env->ExceptionCheck()) env->ExceptionClear();
		env->DeleteLocalRef(cls);
	}

	std::unordered_map<int, std::deque<backtrack_record>> m_records;

public:
	int m_max_ticks = 5;

	c_backtrack() : c_module(xorstr_("BackTrack"), e_category::combat)
	{
		s_instance = this;
	}

	void on_tick(std::shared_ptr<c_context> ctx) override;
	void on_render() override;

	void save_config(config_data& d) override {
		d.set_int(xorstr_("bt_ticks"), m_max_ticks);
	}
	void load_config(const config_data& d) override {
		m_max_ticks = d.get_int(xorstr_("bt_ticks"), 5);
	}

	[[nodiscard]] static int get_entity_id(JNIEnv* env, jobject entity)
	{
		if (!s_id_fid) return -1;
		return env->GetIntField(entity, s_id_fid);
	}

	[[nodiscard]] static double closest_distance(const sdk::vec3d& from, int entity_id);
	[[nodiscard]] static sdk::vec3d closest_position(const sdk::vec3d& from, int entity_id);
	[[nodiscard]] static bool is_active();
};
