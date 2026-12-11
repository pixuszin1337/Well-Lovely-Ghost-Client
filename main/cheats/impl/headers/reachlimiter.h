#pragma once

#include "impl.h"
#include "../../module.h"

class c_reachlimiter : public c_module {
	static inline c_reachlimiter* s_instance = nullptr;

	int m_combo_count = 0;
	c_timer m_combo_timer;

public:
	int m_max_combo = 5;
	int m_cooldown_hits = 3;

	c_reachlimiter() : c_module(xorstr_("ReachLimiter"), e_category::combat)
	{
		s_instance = this;
	}

	void on_tick(std::shared_ptr<c_context> ctx) override;
	void on_render() override;

	void save_config(config_data& d) override {
		d.set_int(xorstr_("rl_combo"), m_max_combo);
		d.set_int(xorstr_("rl_cooldown"), m_cooldown_hits);
	}
	void load_config(const config_data& d) override {
		m_max_combo = d.get_int(xorstr_("rl_combo"), 5);
		m_cooldown_hits = d.get_int(xorstr_("rl_cooldown"), 3);
	}

	static void on_hit();
	[[nodiscard]] static bool should_limit_reach();
	static void reset();
};
