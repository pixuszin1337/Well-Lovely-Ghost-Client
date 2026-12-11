#pragma once

#include "impl.h"
#include "../../module.h"

#include <random>

class c_clickassist : public c_module {
	static inline c_clickassist* s_instance = nullptr;

	std::mt19937 m_rng;
	int m_click_index = 0;
	bool m_butterfly_double = false;

public:
	int m_mode = 0;

	c_clickassist()
		: c_module(xorstr_("ClickAssist"), e_category::combat),
		  m_rng(std::random_device{}())
	{
		s_instance = this;
	}

	void on_tick(std::shared_ptr<c_context> ctx) override;
	void on_render() override;

	void save_config(config_data& d) override {
		d.set_int(xorstr_("ca_mode"), m_mode);
	}
	void load_config(const config_data& d) override {
		m_mode = d.get_int(xorstr_("ca_mode"), 0);
	}

	[[nodiscard]] static long adjust_delay(long base_delay_ms);
	[[nodiscard]] static bool is_active();
};
