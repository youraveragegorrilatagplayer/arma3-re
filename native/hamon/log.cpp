#include "log.hpp"

#include <windows.h>
#include <cstdarg>
#include <cstdio>

namespace hamon {

static SRWLOCK s_lock = SRWLOCK_INIT;
static wchar_t s_path[MAX_PATH] = L"";

void LogInit() {
    // Log next to the DLL. The game process may not have LOCALAPPDATA (or other vars)
    // in its environment, so don't depend on any environment variable for the path.
    wchar_t path[MAX_PATH];
    HMODULE self = GetModuleHandleW(L"HamonNative.dll");
    DWORD n = GetModuleFileNameW(self, path, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        wchar_t* slash = wcsrchr(path, L'\\');
        if (slash) {
            wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - path), L"hamon.log");
            wcscpy_s(s_path, path);
        }
    }
    if (!s_path[0]) {   // fallback: system temp directory
        wchar_t tmp[MAX_PATH];
        DWORD t = GetTempPathW(MAX_PATH, tmp);
        if (t > 0 && t < MAX_PATH - 12) swprintf_s(s_path, L"%shamon.log", tmp);
    }
    if (s_path[0]) {
        FILE* f = nullptr;
        if (_wfopen_s(&f, s_path, L"w") == 0 && f) fclose(f);
    }
}

void Log(const char* fmt, ...) {
    if (!s_path[0]) return;
    char msg[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    SYSTEMTIME t;
    GetLocalTime(&t);
    AcquireSRWLockExclusive(&s_lock);
    FILE* f = nullptr;
    if (_wfopen_s(&f, s_path, L"a") == 0 && f) {
        fprintf(f, "[%02d:%02d:%02d.%03d] [tid %lu] %s\n", t.wHour, t.wMinute, t.wSecond,
                t.wMilliseconds, GetCurrentThreadId(), msg);
        fclose(f);
    }
    ReleaseSRWLockExclusive(&s_lock);
}

}  // namespace hamon
