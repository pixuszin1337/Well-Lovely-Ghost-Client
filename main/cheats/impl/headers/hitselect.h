#pragma once

#include "impl.h"
#include "../../module.h"

class c_hitselect : public c_module {
	static inline c_hitselect* s_instance = nullptr;

public:
	int m_threshold = 5;

	c_hitselect() : c_module(xorstr_("HitSelect"), e_category::combat)
	{
		s_instance = this;
	}

	void on_tick(std::shared_ptr<c_context> ctx) override;
	void on_render() override;

	void save_config(config_data& d) override {
		d.set_int(xorstr_("hs_threshold"), m_threshold);
	}
	void load_config(const config_data& d) override {
		m_threshold = d.get_int(xorstr_("hs_threshold"), 5);
	}

	[[nodiscard]] static bool should_attack(JNIEnv* env, jobject target);
};
