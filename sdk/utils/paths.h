#pragma once

#include <Windows.h>

#include <filesystem>

namespace paths {
	inline std::filesystem::path data_dir()
	{
		char appdata[MAX_PATH]{};
		if (GetEnvironmentVariableA("APPDATA", appdata, MAX_PATH) == 0)
			return {};
		return std::filesystem::path(appdata) / "WellLovely";
	}
}
