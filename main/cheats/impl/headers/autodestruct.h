#pragma once

#include "impl.h"
#include "../../module.h"

class c_autodestruct : public c_module {
public:
	c_autodestruct() : c_module(xorstr_("AutoDestruct"), e_category::misc) {
		show_toggle = true;
	}

	void on_tick(std::shared_ptr<c_context> ctx) override;
};
