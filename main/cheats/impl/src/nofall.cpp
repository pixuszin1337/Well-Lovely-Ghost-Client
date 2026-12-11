#include "../headers/nofall.h"

void c_nofall::on_tick(std::shared_ptr<c_context> ctx)
{
	/// Mantém fallDistance zerado -> sem dano de queda. Client-side (em alguns servidores
	/// pode exigir packet pra 100%, mas funciona em singleplayer e em vários servers).
	if (ctx->local->get_object())
		ctx->local->set_fall_distance(0.0f);
}
