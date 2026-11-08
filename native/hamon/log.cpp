#include "log.hpp"

#include <windows.h>
#include <cstdarg>
#include <cstdio>

namespace hamon {

static SRWLOCK s_lock = SRWLOCK_INIT;
static wchar_t s_path[MAX_PATH] = L"";

void LogInit() {
    wchar_t dir[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", dir, MAX_PATH);
    if (n == 0 || n >= MAX_PATH - 40) return;
    wcscat_s(dir, L"\\HamonNative");
    CreateDirectoryW(dir, nullptr);
    swprintf_s(s_path, L"%s\\hamon.log", dir);
    FILE* f = nullptr;
    if (_wfopen_s(&f, s_path, L"w") == 0 && f) fclose(f);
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
