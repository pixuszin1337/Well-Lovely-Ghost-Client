#pragma once

#include "impl.h"
#include "../../module.h"
#include "../../visuals_config.h" /// cor compartilhada (ESP edita, Tracers leem)
#include "../../../../sdk/render/render.h"

/// ESP roda INTEIRO na thread de render (on_draw), todo frame, com posições interpoladas.
/// Não há mais snapshot/mutex: como get_env() é ciente da thread, a SDK funciona aqui,
/// e fazer tudo numa thread só (a de render) dá suavidade perfeita (atualiza a cada frame).
class c_esp : public c_module {
public:
	c_esp() : c_module(xorstr_("ESP"), e_category::render) {}

	void on_draw(ImDrawList* draw) override;
	void on_render() override;

	void save_config(config_data& d) override {
		d.set_bool("health", m_health);
	}
	void load_config(const config_data& d) override {
		m_health = d.get_bool("health", true);
	}

	bool  m_health = true; /// mostrar barra de vida (a cor da caixa vive em visuals::esp_color)

private:
	sdk::c_render m_render;
};
