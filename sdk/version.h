#pragma once

/// Suporte multi-versão. Ver ANOTAÇÕES/multi-versao.txt.
namespace sdk {

	enum class e_version { unknown, v1_7_10, v1_8_9 };

	/// Versão detectada (setada 1x no attach por detect_version()).
	inline e_version version = e_version::unknown;

	/// Detecta a versão por presença de classe (roda no attach). Implementado em minecraft.cpp.
	void detect_version();

	/// Escolhe o nome/valor certo pela versão detectada.
	/// Uso: GetFieldID(cls, pick("field_1710", "field_189"), "D")
	inline const char* pick(const char* v1_7_10, const char* v1_8_9)
	{
		return version == e_version::v1_8_9 ? v1_8_9 : v1_7_10;
	}

	/// Texto pra UI/log
	inline const char* version_string()
	{
		switch (version)
		{
		case e_version::v1_7_10: return "1.7.10";
		case e_version::v1_8_9:  return "1.8.9";
		default:                 return "?";
		}
	}
}
