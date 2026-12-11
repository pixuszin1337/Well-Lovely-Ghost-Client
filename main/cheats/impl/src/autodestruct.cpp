#include "../headers/autodestruct.h"
#include "../../../hooks/overlay_window.h"
#include "../../../welllovely.h"

#include <filesystem>
#include <ShlObj.h>

static void delete_configs()
{
	wchar_t* appdata = nullptr;
	if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &appdata)))
	{
		std::filesystem::path dir = std::filesystem::path(appdata) / L"WellLovely";
		CoTaskMemFree(appdata);

		std::error_code ec;
		std::filesystem::remove_all(dir, ec);
	}
}

static void delete_prefetch()
{
	wchar_t sysroot[MAX_PATH];
	if (!GetWindowsDirectoryW(sysroot, MAX_PATH))
		return;

	std::filesystem::path prefetch_dir = std::filesystem::path(sysroot) / L"Prefetch";

	try
	{
		for (const auto& entry : std::filesystem::directory_iterator(prefetch_dir))
		{
			auto fname = entry.path().filename().wstring();
			for (auto& ch : fname) ch = towupper(ch);

			if (fname.find(L"WELLLOVELY") != std::wstring::npos)
			{
				std::error_code ec;
				std::filesystem::remove(entry.path(), ec);
			}
		}
	}
	catch (...) {}
}

static void clean_registry()
{
	HKEY hkey = nullptr;
	if (RegOpenKeyExW(HKEY_CURRENT_USER,
		L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\RecentDocs",
		0, KEY_ALL_ACCESS, &hkey) == ERROR_SUCCESS)
	{
		wchar_t name[512];
		DWORD name_len, type, data_len;
		BYTE data[4096];

		for (DWORD i = 0; ; )
		{
			name_len = 512;
			data_len = sizeof(data);
			LONG r = RegEnumValueW(hkey, i, name, &name_len, nullptr, &type, data, &data_len);
			if (r != ERROR_SUCCESS)
				break;

			bool match = false;
			if (type == REG_BINARY && data_len > 4)
			{
				std::wstring val(reinterpret_cast<wchar_t*>(data), data_len / sizeof(wchar_t));
				for (auto& ch : val) ch = towupper(ch);
				if (val.find(L"WELLLOVELY") != std::wstring::npos)
					match = true;
			}

			if (match)
				RegDeleteValueW(hkey, name);
			else
				i++;
		}
		RegCloseKey(hkey);
	}
}

static void zero_dll_memory()
{
	HMODULE self = nullptr;
	GetModuleHandleExW(
		GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		reinterpret_cast<LPCWSTR>(&zero_dll_memory),
		&self);

	if (!self)
		return;

	MEMORY_BASIC_INFORMATION mbi;
	auto addr = reinterpret_cast<BYTE*>(self);

	while (VirtualQuery(addr, &mbi, sizeof(mbi)) == sizeof(mbi))
	{
		if (mbi.AllocationBase != self)
			break;

		if (mbi.State == MEM_COMMIT && mbi.RegionSize > 0)
		{
			DWORD old_protect;
			if (VirtualProtect(addr, mbi.RegionSize, PAGE_READWRITE, &old_protect))
			{
				SecureZeroMemory(addr, mbi.RegionSize);
				VirtualProtect(addr, mbi.RegionSize, old_protect, &old_protect);
			}
		}

		addr += mbi.RegionSize;
	}
}

void c_autodestruct::on_tick(std::shared_ptr<c_context> ctx)
{
	delete_configs();
	delete_prefetch();
	clean_registry();

	overlay::g_streamproof.store(false, std::memory_order_relaxed);
	welllovely::instance->b_running = false;

	enabled = false;
}
