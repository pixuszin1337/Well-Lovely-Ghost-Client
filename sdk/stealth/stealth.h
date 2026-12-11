#pragma once

/// Técnicas anti-detecção pra evadir scans do anticheat.
/// Todas inline pra evitar dependência de .cpp separado.

namespace stealth {

	/// Zera o PE header da DLL manual-mapped em memória.
	/// Sem header válido, um dump de memória não consegue reconstruir o PE.
	inline void erase_pe_header(void* base)
	{
		if (!base)
			return;

		auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
		if (dos->e_magic != IMAGE_DOS_SIGNATURE)
			return;

		auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(
			reinterpret_cast<BYTE*>(base) + dos->e_lfanew);
		if (nt->Signature != IMAGE_NT_SIGNATURE)
			return;

		DWORD old_protect = 0;
		DWORD header_size = nt->OptionalHeader.SizeOfHeaders;

		VirtualProtect(base, header_size, PAGE_READWRITE, &old_protect);
		SecureZeroMemory(base, header_size);
		VirtualProtect(base, header_size, old_protect, &old_protect);
	}

	/// Limpa flags de debug no PEB do processo atual.
	/// O custom client lê o PEB via NtQueryInformationProcess + ReadProcessMemory.
	/// Se BeingDebugged == 1 ou NtGlobalFlag tem flags de heap debug, detecta.
	inline void clear_debug_flags()
	{
#ifdef _WIN64
		auto peb = reinterpret_cast<BYTE*>(__readgsqword(0x60));
#else
		auto peb = reinterpret_cast<BYTE*>(__readfsdword(0x30));
#endif
		peb[0x02] = 0;

#ifdef _WIN64
		*reinterpret_cast<DWORD*>(peb + 0xBC) = 0;
#else
		*reinterpret_cast<DWORD*>(peb + 0x68) = 0;
#endif
	}

	/// Esconde a thread atual de debuggers.
	/// NtSetInformationThread com ThreadHideFromDebugger (0x11) faz a thread
	/// parar de gerar eventos de debug (breakpoints, exceptions, etc).
	inline void hide_thread()
	{
		using fn_t = LONG(WINAPI*)(HANDLE, ULONG, PVOID, ULONG);
		auto ntdll = GetModuleHandleA(xorstr_("ntdll.dll"));
		if (!ntdll)
			return;
		auto fn = reinterpret_cast<fn_t>(
			GetProcAddress(ntdll, xorstr_("NtSetInformationThread")));
		if (fn)
			fn(GetCurrentThread(), 0x11, nullptr, 0);
	}

	/// Chama tudo de uma vez: limpa PEB, esconde thread, apaga PE header.
	inline void apply_all(void* dll_base = nullptr)
	{
		clear_debug_flags();
		hide_thread();
		if (dll_base)
			erase_pe_header(dll_base);
	}
}
