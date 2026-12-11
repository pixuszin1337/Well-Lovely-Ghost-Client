#pragma once

#include "impl.h"
#include "../../module.h"
#include "../../../../sdk/input/input_hook.h"

/// Sprint Reset (FDP: SuperKnockback, modo "Packet") — tira o sprint por um
/// ciclo no instante do ataque pra resetar o combo de knockback (KB extra).
///
/// DLL externa não tem infra de packets pra mandar C0BPacketEntityAction —
/// e não precisa: o EntityPlayerSP.onUpdate sincroniza o servidor com o flag
/// isSprinting() a cada tick (compara com serverSprintState e envia o C0B
/// sozinho). Setando sprinting=false no instante do clique físico:
///   tick N:   ataque processado → sync vê false → envia STOP_SPRINTING
///   tick N+1: onLivingUpdate re-ativa sprint (W segurado) → envia START
/// Exatamente o ciclo STOP→START do modo Packet do FDP.

class c_sprintreset : public c_module {
	bool m_was_clicking = false;

public:
	c_sprintreset() : c_module(xorstr_("Sprint Reset"), e_category::combat) {}

	void on_tick(std::shared_ptr<c_context> ctx) override
	{
		if (!ctx->minecraft || !ctx->local->get_object())
			return;

		/// Borda de subida do clique físico (uma vez por clique, não por hold).
		bool clicking = input_hook::is_lmb_down();
		bool pressed_now = clicking && !m_was_clicking;
		m_was_clicking = clicking;

		if (!pressed_now)
			return;

		if (!ctx->local->is_sprinting())
			return;

		/// Só faz sentido com entidade sob a mira (ataque, não cliques no ar).
		auto target = sdk::instance->get_entity_over(ctx->minecraft);
		if (!target)
			return;

		auto env = welllovely::instance->get_env();
		env->DeleteLocalRef(target);

		ctx->local->set_sprinting(false);
	}
};
