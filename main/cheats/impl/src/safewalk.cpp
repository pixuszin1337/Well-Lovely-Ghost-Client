#include "../headers/safewalk.h"
#include "../../../../sdk/minecraft/axisaligned/axisalignedbb.h"
#include <cmath>

/// SafeWalk "de verdade" (estilo mixin do LiquidBounce/FDP), adaptado pra DLL externa.
///
/// O vanilla, dentro de Entity.moveEntity, faz: se (isSneaking && onGround), reduz
/// o movimento X/Z em passos de 0.05 enquanto a bbox deslocada por (x, -1, z) não
/// tiver colisão com bloco nenhum — é isso que "cola" o sneak na beirada.
///
/// De fora do processo não dá pra rodar código no meio do tick. O truque:
/// 1. Prever o motion TOTAL do próximo tick = motion atual (carryover pós-atrito)
///    + componente "fresca" que o jogo vai somar (input/yaw/speed — fórmula
///    determinística de EntityLivingBase.moveRelative + getAIMoveSpeed).
/// 2. Rodar o clamp vanilla (passos de 0.05) sobre o total previsto.
/// 3. Escrever de volta motion = total_aparado - componente_fresca. Quando o tick
///    somar a componente fresca em cima, o resultado cai exatamente na borda.
///
/// A JANELA CEGA E O "MODO MARGEM":
/// O MC drena o teclado/mouse UMA VEZ POR TICK (Keyboard.next()/Mouse.next() no
/// runTick). Ou seja, KeyBinding.pressed, moveForward/moveStrafing e o rotationYaw
/// só mudam na fronteira do tick — a predição SEMPRE olha input com até 50ms de
/// atraso. Apertar uma segunda tecla (S+D) nesse intervalo faz o tick real usar
/// uma direção que a predição nunca viu → erro até ~speed blocos → queda.
/// Não dá pra eliminar a janela; dá pra torná-la inofensiva:
///   - o DLL lê o teclado FÍSICO (GetAsyncKeyState, instantâneo, nível OS) e
///     compara com o que o jogo já consumiu; diferença = mudança pendente;
///   - mudança pendente (ou tecla/yaw mudou há <60ms) ativa o MODO MARGEM: o
///     teste de suporte usa a bbox inflada por `speed` (+0.21 no pulo, pelo
///     boost horizontal de sprint-jump). O tick surpresa pode apontar pra
///     qualquer direção que ainda existe chão embaixo.
/// Em regime estável a margem é 0 e o clamp é exato na borda.

namespace
{
	/// Existe chão (bloco não-ar) sob a pegada da bbox deslocada por (dx, -1, dz)?
	/// Teste de sobreposição de intervalos (igual ao vanilla p/ blocos cheios):
	/// um bloco b suporta se [x0,x1]×[z0,z1] intersecta [b,b+1] de fato (estrito).
	/// Amostragem de pontos foi descartada: com movimento DIAGONAL ela "acerta" a
	/// quina do bloco com sobreposição de área zero e deixa escorregar pelo canto.
	bool has_support_any(std::shared_ptr<c_context> ctx, const s_axisalignedbb& bb, double dx, double dz, int max_drop)
	{
		int y_top = (int)std::ceil(bb.minY) - 1;
		if (y_top < 0)
			return true;

		int y_bottom = y_top - max_drop;
		if (y_bottom < 0)
			y_bottom = 0;

		double x0 = bb.minX + dx, x1 = bb.maxX + dx;
		double z0 = bb.minZ + dz, z1 = bb.maxZ + dz;

		int bx0 = (int)std::floor(x0), bx1 = (int)std::floor(x1);
		int bz0 = (int)std::floor(z0), bz1 = (int)std::floor(z1);

		for (int y = y_top; y >= y_bottom; y--)
		{
			for (int bx = bx0; bx <= bx1; bx++)
			{
				if (!(x0 < (double)bx + 1.0 && x1 > (double)bx))
					continue;
				for (int bz = bz0; bz <= bz1; bz++)
				{
					if (!(z0 < (double)bz + 1.0 && z1 > (double)bz))
						continue;
					if (!ctx->world->is_air_block(bx, y, bz))
						return true;
				}
			}
		}

		return false;
	}

	/// Versão com margem: o tick surpresa pode somar um erro de até `margin` em
	/// QUALQUER direção — então exigimos suporte não só no ponto previsto, mas nos
	/// 4 cantos da caixa de erro (±margin em X e Z). ATENÇÃO: inflar a bbox e usar
	/// "qualquer bloco" seria o INVERSO (achar suporte fica MAIS fácil e o clamp
	/// deixa andar mais longe) — já foi bug assim.
	bool has_support(std::shared_ptr<c_context> ctx, const s_axisalignedbb& bb, double dx, double dz, double margin, int max_drop)
	{
		if (!has_support_any(ctx, bb, dx, dz, max_drop))
			return false;

		if (margin <= 0.0)
			return true;

		return has_support_any(ctx, bb, dx + margin, dz + margin, max_drop)
			&& has_support_any(ctx, bb, dx + margin, dz - margin, max_drop)
			&& has_support_any(ctx, bb, dx - margin, dz + margin, max_drop)
			&& has_support_any(ctx, bb, dx - margin, dz - margin, max_drop);
	}

	/// Passo do clamp vanilla: encolhe o eixo em 0.05 até cruzar zero.
	double shrink_step(double v)
	{
		if (v > -0.05 && v < 0.05)
			return 0.0;
		return v > 0.0 ? v - 0.05 : v + 0.05;
	}
}

void c_safewalk::on_tick(std::shared_ptr<c_context> ctx)
{
	if (!ctx->minecraft || !ctx->local->get_object() || !ctx->ingame || !ctx->world)
		return;

	if (!ctx->local->is_on_ground())
	{
		m_did_write = false;
		return;
	}

	auto motion = ctx->local->get_motion_vector();

	if (m_did_write
		&& std::abs(motion.x - m_written_x) < 1.0e-9
		&& std::abs(motion.z - m_written_z) < 1.0e-9)
		return;

	m_did_write = false;

	auto bb = ctx->local->get_bounding_box()->get_native_boundingbox();
	auto yaw = ctx->local->get_yaw();

	/// Input CONSUMIDO pelo jogo (drenado na fronteira do tick — é o mais próximo
	/// do que o próximo tick vai usar que dá pra ler do lado de dentro).
	float forward = 0.0f, strafe = 0.0f;
	if (!sdk::instance->get_move_input(ctx->minecraft, forward, strafe))
	{
		forward = ctx->local->get_moveforward();
		strafe = ctx->local->get_movestrafe();
	}

	/// Componente fresca do próximo tick (Entity.moveRelative com fricção de chão):
	/// no chão com slipperiness 0.6, o argumento de fricção vira getAIMoveSpeed().
	/// getAIMoveSpeed() é o valor EXATO (sprint x1.3, poção de Speed); fallback estimado.
	double speed = ctx->local->get_ai_move_speed();
	if (speed <= 0.0)
		speed = ctx->local->is_sprinting() ? 0.13 : 0.1;

	/// ---- modo margem: detecta o que a predição não pode ver ----
	/// Teclado físico (assume binds padrão WASD — se o user rebindar, fica só o
	/// gatilho por mudança de estado, que já cobre). Bits: W S A D SPACE SHIFT.
	auto now = std::chrono::steady_clock::now();
	unsigned phys =
		((GetAsyncKeyState('W') & 0x8000) ? 1u : 0u) |
		((GetAsyncKeyState('S') & 0x8000) ? 2u : 0u) |
		((GetAsyncKeyState('A') & 0x8000) ? 4u : 0u) |
		((GetAsyncKeyState('D') & 0x8000) ? 8u : 0u) |
		((GetAsyncKeyState(VK_SPACE) & 0x8000) ? 16u : 0u) |
		((GetAsyncKeyState(VK_SHIFT) & 0x8000) ? 32u : 0u);

	if (phys != m_last_keys)
	{
		m_last_keys = phys;
		m_last_change = now;
	}

	/// Yaw também muda no drain do tick — girar a câmera tem a mesma cegueira.
	if (std::abs(yaw - m_last_yaw) > 0.01f)
		m_last_change = now;
	m_last_yaw = yaw;

	/// Mudança pendente: física difere da consumida (o próximo drain vai absorver).
	bool pending =
		((phys & 1u) != 0u) != (forward > 0.5f) ||
		((phys & 2u) != 0u) != (forward < -0.5f) ||
		((phys & 4u) != 0u) != (strafe > 0.5f) ||
		((phys & 8u) != 0u) != (strafe < -0.5f);

	bool hot = pending || (now - m_last_change) < std::chrono::milliseconds(60);

	/// Em regime permanente na borda, o erro de um tick surpresa é limitado por
	/// `speed`; pulo sprintado adiciona até 0.2 horizontal.
	double margin = hot ? speed + ((phys & 16u) ? 0.21 : 0.0) : 0.0;

	/// ---- predição + clamp vanilla ----
	double fx = 0.0, fz = 0.0;
	double mag = (double)strafe * strafe + (double)forward * forward;
	if (mag >= 1.0e-4)
	{
		double r = std::sqrt(mag);
		if (r < 1.0)
			r = 1.0;
		double scale = speed / r;

		double s = strafe * scale;
		double fw = forward * scale;

		double rad = yaw * 3.14159265358979323846 / 180.0;
		double sy = std::sin(rad), cy = std::cos(rad);

		fx = s * cy - fw * sy;
		fz = fw * cy + s * sy;
	}

	/// Total previsto do próximo tick e clamp vanilla (mesma ordem do moveEntity:
	/// X sozinho, Z com X aparado, X de novo com os dois).
	double tx = motion.x + fx;
	double tz = motion.z + fz;

	double cx = tx, cz = tz;
	while (cx != 0.0 && !has_support(ctx, bb, cx, 0.0, margin, m_safe_drop))
		cx = shrink_step(cx);
	while (cz != 0.0 && !has_support(ctx, bb, cx, cz, margin, m_safe_drop))
		cz = shrink_step(cz);
	while (cx != 0.0 && !has_support(ctx, bb, cx, cz, margin, m_safe_drop))
		cx = shrink_step(cx);

	/// Escreve o carryover tal que carryover + fresca = total aparado.
	double nx = cx - fx;
	double nz = cz - fz;

	if (std::abs(nx - motion.x) > 1.0e-9 || std::abs(nz - motion.z) > 1.0e-9)
	{
		ctx->local->get_motion_vector(sdk::vec3d{ nx, motion.y, nz });
		m_written_x = nx;
		m_written_z = nz;
		m_did_write = true;
	}
}
