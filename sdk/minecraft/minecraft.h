#pragma once

#include "../includes.h"

namespace sdk {
	class c_minecraft {
	private:
	public:
	
		jobject get_minecraft();

		jobject get_player(jobject);

		jobject get_world(jobject mc);

		jobject get_current_screen(jobject mc);

		jobject get_entity_over(jobject mc);

		/// Chama Minecraft.clickMouse() via JNI (processa o clique esquerdo: atacar/quebrar)
		void click_mouse(jobject mc);

		/// Dispara o uso do item (botão direito). IMPORTANTE: só o DOWN — o UP
		/// desligaria o keyBindUseItem.pressed forçado e cancelaria o "usar".
		/// O par (release) vem no right_click_release().
		void right_click_mouse(jobject mc);

		/// Solta o botão direito sintético do right_click_mouse.
		void right_click_release(jobject mc);

		/// PlayerControllerMP.windowClick(0, slot, mouse, mode, player) — mover itens
		/// do inventário. windowId 0 = inventário do player; FUNCIONA SEM GUI ABERTA,
		/// mas o server só aceita cliques na janela 0 depois do C16 OPEN_INVENTORY
		/// (o packet que a tecla E manda) — o window_click já manda antes de clicar.
		/// mode 1 = shift-click (storage <-> hotbar), mode 4 + mouse 1 = drop stack.
		void window_click(jobject mc, int slot, int mouse_btn, int mode);

		/// Manda C16PacketClientStatus(OPEN_INVENTORY_ACHIEVEMENT) — "abre" a
		/// janela 0 no server (o packet da tecla E). O window_click chama sozinho.
		void send_open_inventory_packet(jobject mc);

		/// Minecraft.timer.renderPartialTicks — fração [0,1] do tick atual, usada p/ interpolar
		/// posições de render. Retorna 1.0f se não conseguir ler (fallback = sem interpolação).
		float get_partial_ticks(jobject mc);

		/// true se a mira (objectMouseOver) está apontando pra um BLOCO. Pra "block check".
		bool is_looking_at_block(jobject mc);

		/// GameSettings.gammaSetting (brilho). Pra Fullbright.
		float get_gamma(jobject mc);
		void  set_gamma(jobject mc, float value);

		void set_sneak_key_pressed(jobject mc, bool value);

		/// Força o estado de keyBindUseItem.pressed (botão direito) — pro AutoSoup
		/// segurar o "usar item" sem o player segurar o mouse.
		void set_use_key_pressed(jobject mc, bool value);

		/// Lê o estado REAL (tempo real) das teclas WASD via KeyBinding.pressed.
		/// Os campos moveForward/moveStrafing do player só atualizam NO tick — pra
		/// prever o motion do próximo tick isso é informação velha (até 50ms de atraso).
		/// O KeyBinding.pressed muda no EVENTO da tecla, antes do tick. Convenção do
		/// vanilla: forward = W(+1)/S(-1), strafe = A(+1)/D(-1).
		/// Retorna false se não resolver os campos (caller usa fallback).
		bool get_move_input(jobject mc, float& forward, float& strafe);

		std::string get_server_ip(jobject mc);
	};

	extern std::unique_ptr<c_minecraft> instance;
}