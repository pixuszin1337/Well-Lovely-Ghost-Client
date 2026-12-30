#pragma once

#include "cheat.h"
#include "config.h"
#include "../ui.h" /// ui::toggle e outros widgets custom do menu

#include <atomic>

/// Categorias que viram abas no menu (a ordem de iteração é definida no menu)
enum class e_category { combat, movement, player, render, utils, block, misc };

/// Nome de exibição da categoria.
/// IMPORTANTE: retorna string LITERAL (armazenamento estático). NÃO usar xorstr_ aqui —
/// xorstr_ devolve um temporário e retornar o ponteiro dele daria dangling.
inline const char* category_name(e_category c)
{
	switch (c)
	{
	case e_category::combat:   return "Combat";
	case e_category::movement: return "Movement";
	case e_category::player:   return "Player";
	case e_category::render:   return "Render";
	case e_category::utils:    return "Utils";
	case e_category::block:    return "Block";
	default:                   return "Config";
	}
}

/// Classe base de todo módulo (feature). Subclasses sobrescrevem on_tick/on_render.
class c_module {
public:
	std::string name;
	e_category  category;
	/// Lidos por qualquer thread; escritos só pela thread de tick (via c_manager::post).
	std::atomic<bool> enabled{ false };
	bool        was_enabled = false; /// estado no tick anterior (pra detectar quando desliga)
	std::atomic<int>  keybind{ 0 }; /// VK code (A-Z = 0x41..0x5A), 0 = sem bind
	bool        show_toggle = true; /// false = sem toggle/keybind no menu (ex: Configs)

	c_module(std::string n, e_category c, int key = 0)
		: name(std::move(n)), category(c), keybind(key) {}

	virtual ~c_module() = default;

	/// Lógica por tick — chamada pelo manager APENAS quando enabled == true
	virtual void on_tick(std::shared_ptr<c_context> ctx) {}

	/// Controles próprios do módulo no menu (sliders, radios...) — desenhado abaixo do checkbox
	virtual void on_render() {}

	/// Desenho na tela (ESP etc). Chamado TODO FRAME no hook de render, na thread de render.
	/// NÃO use JNI aqui (env é de outra thread) — só desenhe dados já calculados no on_tick.
	virtual void on_draw(ImDrawList* draw) {}

	/// Chamado 1x quando o módulo é DESLIGADO (pra desfazer efeitos persistentes, ex: gamma).
	virtual void on_disable(std::shared_ptr<c_context> ctx) {}

	/// Salva parametros custom do modulo no config_data.
	virtual void save_config(config_data& data) {}

	/// Carrega parametros custom do modulo a partir do config_data.
	virtual void load_config(const config_data& data) {}
};

/// Converte um VK code (código de tecla do Windows) em texto legível pro menu.
inline std::string vk_to_string(int vk)
{
	if (vk == 0)
		return "None";
	if (vk >= 'A' && vk <= 'Z')            /// letras: o VK code É o ASCII maiúsculo
		return std::string(1, static_cast<char>(vk));
	if (vk >= '0' && vk <= '9')            /// dígitos do topo do teclado
		return std::string(1, static_cast<char>(vk));
	if (vk >= VK_F1 && vk <= VK_F12)
		return "F" + std::to_string(vk - VK_F1 + 1);

	switch (vk)
	{
	case VK_SPACE:   return "Space";
	case VK_TAB:     return "Tab";
	case VK_SHIFT:   return "Shift";
	case VK_CONTROL: return "Ctrl";
	case VK_MENU:    return "Alt";
	case VK_RETURN:  return "Enter";
	case VK_ESCAPE:  return "Esc";
	case VK_UP:      return "Up";
	case VK_DOWN:    return "Down";
	case VK_LEFT:    return "Left";
	case VK_RIGHT:   return "Right";
	case VK_LBUTTON:  return "M1";
	case VK_RBUTTON:  return "M2";
	case VK_MBUTTON:  return "M3";
	case VK_XBUTTON1: return "M4";
	case VK_XBUTTON2: return "M5";
	}

	/// Fallback: mostra o número da tecla
	return "K" + std::to_string(vk);
}
