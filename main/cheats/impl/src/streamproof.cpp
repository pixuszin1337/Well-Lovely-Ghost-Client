#include "../headers/streamproof.h"
#include "../../../hooks/overlay_window.h"

void c_streamproof::on_tick(std::shared_ptr<c_context> ctx)
{
	overlay::g_streamproof.store(true, std::memory_order_relaxed);
}

void c_streamproof::on_disable(std::shared_ptr<c_context> ctx)
{
	overlay::g_streamproof.store(false, std::memory_order_relaxed);
}
