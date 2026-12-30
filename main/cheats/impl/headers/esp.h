#pragma once

#include "impl.h"
#include "../../module.h"

class c_esp : public c_module {
public:
	c_esp() : c_module("ESP", e_category::render) {}

	void on_draw(ImDrawList* draw) override;
	void on_render() override;

private:
	setting<bool> m_health{ settings, "health", "Health bar", true };
};
