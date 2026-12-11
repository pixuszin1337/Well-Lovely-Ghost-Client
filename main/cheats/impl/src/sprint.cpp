#include "../headers/sprint.h"

/// Sprint (auto-sprint): força setSprinting(true) enquanto o jogador anda pra frente.
/// O manager só chama on_tick se o módulo estiver habilitado.
void c_sprint::on_tick(std::shared_ptr<c_context> ctx)
{
	if (!ctx->local->get_object() || !ctx->ingame)
		return;

	/// Só faz sentido esprintar indo pra frente (moveforward > 0).
	/// Quando você para/anda pra trás, não forçamos, e o jogo limpa o sprint sozinho.
	if (ctx->local->get_moveforward() > 0.0f)
		ctx->local->set_sprinting(true);
}
