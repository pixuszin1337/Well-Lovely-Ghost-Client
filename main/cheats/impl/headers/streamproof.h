#pragma once

#include "impl.h"
#include "../../module.h"

class c_streamproof : public c_module {
public:
	c_streamproof() : c_module(xorstr_("StreamProof"), e_category::render) {}

	void on_tick(std::shared_ptr<c_context> ctx) override;
	void on_disable(std::shared_ptr<c_context> ctx) override;
};
