#pragma once

/// Estado visual compartilhado entre os módulos de render.
/// O color picker do ESP edita `esp_color`; os Tracers leem a MESMA cor, pra o conjunto
/// (box + linha) ficar coeso sem duplicar UI. Um `inline` num header basta: uma única
/// instância no binário inteiro, sem precisar de .cpp.
namespace visuals {
	/// Cor RGBA em [0,1] do ESP, reaproveitada pelos Tracers. Rosa #FFAEC9 por padrão.
	inline float esp_color[4] = { 1.0f, 0.68f, 0.79f, 1.0f };
}
