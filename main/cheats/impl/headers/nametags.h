#pragma once

#include "impl.h"
#include "../../module.h"
#include "../../../../sdk/render/render.h"

/// NameTags: desenha o nome de cada player centralizado acima da cabeça, branco com sombra preta.
/// Roda no on_draw (thread de render), reaproveitando a âncora "cabeça" da mesma projeção do ESP
/// (sdk::project_box). Puxa o nome via c_player::get_name() (SRG func_70005_c_).
class c_nametags : public c_module {
public:
	c_nametags() : c_module(xorstr_("NameTags"), e_category::render) {}

	void on_draw(ImDrawList* draw) override;

private:
	sdk::c_render m_render;
};
