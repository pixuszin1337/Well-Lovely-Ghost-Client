#pragma once

#include "impl.h"
#include "../../module.h"
#include "../../visuals_config.h" /// herda a cor do ESP
#include "../../../../sdk/render/render.h"

/// Tracers: uma linha da base central da tela até os pés de cada player. Roda INTEIRO no on_draw
/// (thread de render), todo frame, reaproveitando a mesma projeção interpolada do ESP
/// (sdk::project_box). Sem UI própria: usa a cor global do ESP (visuals::esp_color).
class c_tracers : public c_module {
public:
	c_tracers() : c_module(xorstr_("Tracers"), e_category::render) {}

	void on_draw(ImDrawList* draw) override;

private:
	sdk::c_render m_render;
};
