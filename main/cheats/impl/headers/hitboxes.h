#pragma once

#include "impl.h"
#include "../../module.h"

/// HitBoxes: todo tick, EXPANDE a caixa de colisão (AABB) de cada player-alvo por m_size em
/// cada lado, então o servidor aceita hits de "quase acertou". Difere do Reach (que DESLOCA a
/// caixa na tua direção); aqui a gente CRESCE ela. Sem visual — quem quer ver a box usa o ESP.
class c_hitboxes : public c_module {
public:
	float m_size = 0.2f; /// quanto expandir a AABB (em blocos), por lado

	c_hitboxes() : c_module(xorstr_("HitBoxes"), e_category::combat) {}

	void on_tick(std::shared_ptr<c_context> ctx) override;
	void on_render() override;

	void save_config(config_data& d) override {
		d.set_float("size", m_size);
	}
	void load_config(const config_data& d) override {
		m_size = d.get_float("size", 0.2f);
	}

private:
	c_timer m_timer;
};
