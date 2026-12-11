#include "../sdk/includes.h"
#include "../main/welllovely.h"

static HINSTANCE g_dll_base = nullptr;
static PVOID g_crash_handler = nullptr;

namespace {

	void crash_write(HANDLE h, const char* buf, int len)
	{
		DWORD written;
		WriteFile(h, buf, static_cast<DWORD>(len), &written, nullptr);
	}

	void crash_puts(HANDLE h, const char* s)
	{
		int len = 0;
		while (s[len]) len++;
		crash_write(h, s, len);
	}

	void crash_hex(HANDLE h, DWORD64 val)
	{
		char buf[19];
		buf[0] = '0'; buf[1] = 'x';
		for (int i = 15; i >= 0; i--)
		{
			int nib = (int)((val >> (i * 4)) & 0xF);
			buf[17 - i] = (nib < 10) ? ('0' + nib) : ('A' + nib - 10);
		}
		buf[18] = '\0';
		const char* p = buf + 2;
		while (*p == '0' && *(p + 1) != '\0') p++;
		p -= 2;
		crash_write(h, buf, (int)(buf + 18 - p));
	}

	void crash_dec(HANDLE h, unsigned long val)
	{
		char buf[12];
		int i = 11;
		buf[i] = '\0';
		if (val == 0) { buf[--i] = '0'; }
		else { while (val > 0) { buf[--i] = '0' + (val % 10); val /= 10; } }
		crash_puts(h, buf + i);
	}
}

static LONG CALLBACK crash_handler(EXCEPTION_POINTERS* ep)
{
	if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION)
		return EXCEPTION_CONTINUE_SEARCH;

	auto fault_addr = ep->ExceptionRecord->NumberParameters >= 2
		? ep->ExceptionRecord->ExceptionInformation[1] : 0;
	if (fault_addr < 0x10000)
		return EXCEPTION_CONTINUE_SEARCH;

	char appdata[MAX_PATH]{};
	if (GetEnvironmentVariableA("APPDATA", appdata, MAX_PATH) == 0)
		return EXCEPTION_CONTINUE_SEARCH;

	char dir[MAX_PATH];
	snprintf(dir, MAX_PATH, "%s\\WellLovely", appdata);
	CreateDirectoryA(dir, nullptr);

	char path[MAX_PATH];
	snprintf(path, MAX_PATH, "%s\\crash.log", dir);

	HANDLE h = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr,
		OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (h == INVALID_HANDLE_VALUE)
		return EXCEPTION_CONTINUE_SEARCH;

	auto ctx = ep->ContextRecord;
	auto rec = ep->ExceptionRecord;

	HMODULE faulting_mod = nullptr;
	GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		(LPCSTR)ctx->Rip, &faulting_mod);

	char mod_name[MAX_PATH] = "unknown";
	if (faulting_mod)
		GetModuleFileNameA(faulting_mod, mod_name, MAX_PATH);

	DWORD64 mod_offset = faulting_mod ? (ctx->Rip - (DWORD64)faulting_mod) : 0;

	crash_puts(h, "=== CRASH tid=");
	crash_dec(h, GetCurrentThreadId());
	crash_puts(h, " tick=");
	crash_hex(h, GetTickCount64());
	crash_puts(h, " ===\nACCESS_VIOLATION ");
	crash_puts(h, rec->NumberParameters >= 1
		? (rec->ExceptionInformation[0] == 0 ? "READ" :
		   rec->ExceptionInformation[0] == 1 ? "WRITE" : "EXECUTE") : "?");
	crash_puts(h, " at ");
	crash_hex(h, rec->NumberParameters >= 2 ? rec->ExceptionInformation[1] : 0);
	crash_puts(h, "\nRIP: ");
	crash_hex(h, ctx->Rip);
	crash_puts(h, "  (");
	crash_puts(h, mod_name);
	crash_puts(h, " + ");
	crash_hex(h, mod_offset);
	crash_puts(h, ")\nDLL base: ");
	crash_hex(h, (DWORD64)g_dll_base);
	crash_puts(h, "  RIP-DLL: ");
	crash_hex(h, g_dll_base ? (ctx->Rip - (DWORD64)g_dll_base) : 0);
	crash_puts(h, "\nRSP: ");
	crash_hex(h, ctx->Rsp);
	crash_puts(h, "  RBP: ");
	crash_hex(h, ctx->Rbp);
	crash_puts(h, "\nRAX: ");
	crash_hex(h, ctx->Rax);
	crash_puts(h, "  RBX: ");
	crash_hex(h, ctx->Rbx);
	crash_puts(h, "  RCX: ");
	crash_hex(h, ctx->Rcx);
	crash_puts(h, "  RDX: ");
	crash_hex(h, ctx->Rdx);
	crash_puts(h, "\nRSI: ");
	crash_hex(h, ctx->Rsi);
	crash_puts(h, "  RDI: ");
	crash_hex(h, ctx->Rdi);
	crash_puts(h, "\nR8:  ");
	crash_hex(h, ctx->R8);
	crash_puts(h, "  R9:  ");
	crash_hex(h, ctx->R9);
	crash_puts(h, "  R10: ");
	crash_hex(h, ctx->R10);
	crash_puts(h, "  R11: ");
	crash_hex(h, ctx->R11);

	crash_puts(h, "\nStack (top 20 qwords from RSP):\n");
	DWORD64* sp = (DWORD64*)ctx->Rsp;
	for (int i = 0; i < 20; i++)
	{
		__try {
			DWORD64 val = sp[i];
			crash_puts(h, "  [RSP+");
			crash_hex(h, i * 8);
			crash_puts(h, "] ");
			crash_hex(h, val);
			HMODULE sm = nullptr;
			if (GetModuleHandleExA(
				GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				(LPCSTR)val, &sm) && sm)
			{
				char sn[MAX_PATH] = {};
				GetModuleFileNameA(sm, sn, MAX_PATH);
				crash_puts(h, "  (");
				crash_puts(h, sn);
				crash_puts(h, "+");
				crash_hex(h, val - (DWORD64)sm);
				crash_puts(h, ")");
			}
			crash_puts(h, "\n");
		} __except(EXCEPTION_EXECUTE_HANDLER) {
			crash_puts(h, "  <inaccessible>\n");
			break;
		}
	}

	crash_puts(h, "===\n\n");
	CloseHandle(h);

	return EXCEPTION_CONTINUE_SEARCH;
}

void start_welllovely_thread();

int __stdcall DllMain(
    HINSTANCE hinstDLL,
    unsigned long     fdwReason,
    void* lpvReserved
)   {

    if (fdwReason != DLL_PROCESS_ATTACH)
        return false;

    g_dll_base = hinstDLL;

    wrapper::spawn_thread(reinterpret_cast<LPTHREAD_START_ROUTINE>(start_welllovely_thread));

    return true;
}

void start_welllovely_thread() {

    g_crash_handler = AddVectoredExceptionHandler(0, crash_handler);

    std::this_thread::sleep_for(std::chrono::seconds(5));

    welllovely::instance = std::make_unique<welllovely::c_welllovely>();

    if (!welllovely::instance->attach())
        std::exit(0);

    welllovely::instance->run();

    std::this_thread::sleep_for(std::chrono::seconds(1));

    welllovely::instance->dispose();
}
