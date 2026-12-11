#pragma once

#include "../includes.h"

namespace sdk {

	/// Snapshot das matrizes de câmera + posição de render, lido do JVM num tick.
	struct s_view {
		float modelview[16];
		float projection[16];
		int   viewport[4];
		vec3d render_pos;   /// RenderManager.renderPos (offset da câmera)
		bool  valid;        /// false se algo não pôde ser lido (mundo não renderizado ainda, mapping errado...)
		int   stage;        /// [DEBUG] até que ponto o capture() chegou (ver render.cpp) — diagnóstico
	};

	class c_render {
	public:
		/// Lê ActiveRenderInfo (modelview/projection/viewport) e RenderManager.renderPos via JNI.
		/// Chamar UMA vez por tick (na thread do cheat). Retorna valid=false em qualquer falha.
		s_view capture();
	};

	/// Caixa 2D (screen-space) de uma entidade já projetada, com âncoras úteis pros visuais.
	/// As âncoras (pés/cabeça) são projetadas SEPARADO da box: assim Tracers e NameTags
	/// funcionam mesmo quando a AABB inteira não projeta (ex: player coladíssimo na câmera).
	struct s_box2d {
		bool  box_valid;                    /// os 8 cantos da AABB projetaram (todos na frente da câmera)
		float min_x, min_y, max_x, max_y;   /// bounding box de tela dos 8 cantos (em pixels, origem top-left)
		bool  feet_valid; float feet_x, feet_y; /// centro da base (pés)
		bool  head_valid; float head_x, head_y; /// centro do topo (cabeça)
	};

	/// Projeta uma entidade — dada a posição interpolada dos PÉS (mundo), a largura e a altura —
	/// para a tela, usando as matrizes já capturadas em `view` (que já traz o render_pos da câmera).
	/// Deduplica a matemática frágil de "8 cantos + subtrai render_pos + world_to_screen" que o
	/// ESP, os Tracers e os NameTags compartilham.
	s_box2d project_box(const s_view& view, const sdk::vec3d& feet, double width, double height);

#ifdef _DEBUG
	void debug_dump_fields(const char* class_name);
	void debug_probe_method(const char* class_name, const char* method_name, const char* sig);
#endif
}
