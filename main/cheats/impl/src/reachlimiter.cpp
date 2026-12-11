#include "../headers/reachlimiter.h"

void c_reachlimiter::on_tick(std::shared_ptr<c_context> ctx)
{
	(void)ctx;

	if (m_combo_timer.has_passed(2000))
		m_combo_count = 0;
}

void c_reachlimiter::on_render()
{
	ui::slider_int(xorstr_("Max combo"), &m_max_combo, 2, 15);
	ui::slider_int(xorstr_("Cooldown hits"), &m_cooldown_hits, 1, 10);
}

void c_reachlimiter::on_hit()
{
	if (!s_instance || !s_instance->enabled)
		return;

	s_instance->m_combo_count++;
	s_instance->m_combo_timer.reset();
}

bool c_reachlimiter::should_limit_reach()
{
	if (!s_instance || !s_instance->enabled)
		return false;

	if (s_instance->m_combo_count >= s_instance->m_max_combo)
		return true;

	return false;
}

void c_reachlimiter::reset()
{
	if (!s_instance) return;
	s_instance->m_combo_count = 0;
}
