#include "../headers/clickassist.h"

void c_clickassist::on_tick(std::shared_ptr<c_context> ctx)
{
	(void)ctx;
}

void c_clickassist::on_render()
{
	ImGui::RadioButton(xorstr_("Normal"), &m_mode, 0);
	ImGui::SameLine();
	ImGui::RadioButton(xorstr_("Butterfly"), &m_mode, 1);
	ImGui::SameLine();
	ImGui::RadioButton(xorstr_("Jitter"), &m_mode, 2);
}

long c_clickassist::adjust_delay(long base_delay_ms)
{
	if (!s_instance || !s_instance->enabled || s_instance->m_mode == 0)
		return base_delay_ms;

	if (s_instance->m_mode == 1)
	{
		s_instance->m_butterfly_double = !s_instance->m_butterfly_double;
		if (s_instance->m_butterfly_double)
			return (std::max)(10L, base_delay_ms / 3);
		else
			return base_delay_ms + base_delay_ms / 4;
	}

	if (s_instance->m_mode == 2)
	{
		std::uniform_int_distribution<long> jitter(-base_delay_ms / 3, base_delay_ms / 3);
		long result = base_delay_ms + jitter(s_instance->m_rng);
		return (std::max)(10L, result);
	}

	return base_delay_ms;
}

bool c_clickassist::is_active()
{
	return s_instance && s_instance->enabled;
}
