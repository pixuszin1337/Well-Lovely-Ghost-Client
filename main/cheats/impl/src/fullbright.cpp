#include "../headers/fullbright.h"

void c_fullbright::on_tick(std::shared_ptr<c_context> ctx)
{
	/// Salva o gamma original na 1ª vez (pra restaurar ao desligar)
	if (!m_saved)
	{
		m_original = sdk::instance->get_gamma(ctx->minecraft);
		m_saved = true;
	}

	/// Gamma bem alto = enxerga tudo (cavernas, escuro...)
	sdk::instance->set_gamma(ctx->minecraft, 100.0f);
}

void c_fullbright::on_disable(std::shared_ptr<c_context> ctx)
{
	/// Restaura o brilho original ao desligar
	if (m_saved)
	{
		sdk::instance->set_gamma(ctx->minecraft, m_original);
		m_saved = false;
	}
}
