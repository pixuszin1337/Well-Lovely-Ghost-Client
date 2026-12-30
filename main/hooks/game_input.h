#pragma once

#include "../welllovely.h"

namespace game_input {
	void sync_with_menu(bool menu_open);
	void poll(ImGuiIO& io);
}
