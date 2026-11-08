// HamonInject: load HamonNative.dll into a running arma3_x64.exe (singleplayer, BattlEye off).
//
//   HamonInject.exe [path\to\HamonNative.dll]     default: HamonNative.dll next to this exe
//
// Refuses when BattlEye is running or the DLL is already loaded. The DLL does its own
// build, BattlEye and singleplayer checks after it loads.
#include <windows.h>
#include <tlhelp32.h>
#include <cstdio>
#include <cwchar>

static DWORD FindProcess(const wchar_t* name, int* count) {
    DWORD pid = 0;
    *count = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe = {sizeof(pe)};
    for (BOOL ok = Process32FirstW(snap, &pe); ok; ok = Process32NextW(snap, &pe)) {
        if (_wcsicmp(pe.szExeFile, name) == 0) {
            if (!pid) pid = pe.th32ProcessID;
            ++*count;
        }
    }
    CloseHandle(snap);
    return pid;
}

static bool ProcessHasModule(DWORD pid, const wchar_t* module) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snap == INVALID_HANDLE_VALUE) return false;
    MODULEENTRY32W me = {sizeof(me)};
    bool found = false;
    for (BOOL ok = Module32FirstW(snap, &me); ok && !found; ok = Module32NextW(snap, &me))
        found = _wcsicmp(me.szModule, module) == 0;
    CloseHandle(snap);
    return found;
}

int wmain(int argc, wchar_t** argv) {
    wchar_t dll[MAX_PATH];
    if (argc > 1) {
        if (!GetFullPathNameW(argv[1], MAX_PATH, dll, nullptr)) { fwprintf(stderr, L"bad path\n"); return 1; }
    } else {
        GetModuleFileNameW(nullptr, dll, MAX_PATH);
        wchar_t* slash = wcsrchr(dll, L'\\');
        if (!slash) return 1;
        wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - dll), L"HamonNative.dll");
    }
    if (GetFileAttributesW(dll) == INVALID_FILE_ATTRIBUTES) { fwprintf(stderr, L"not found: %s\n", dll); return 1; }

    int dummy = 0;
    if (FindProcess(L"BEService.exe", &dummy) || FindProcess(L"BEService_x64.exe", &dummy)) {
        fwprintf(stderr, L"BattlEye is running. Hamon native is singleplayer only: start Arma 3 with\n"
                         L"BattlEye disabled in the launcher and play a singleplayer mission.\n");
        return 2;
    }
    int count = 0;
    DWORD pid = FindProcess(L"arma3_x64.exe", &count);
    if (!pid) { fwprintf(stderr, L"arma3_x64.exe is not running\n"); return 1; }
    if (count > 1) { fwprintf(stderr, L"%d arma3_x64.exe processes; close the extras\n", count); return 1; }
    if (ProcessHasModule(pid, L"BEClient_x64.dll")) {
        fwprintf(stderr, L"BattlEye is loaded in the game. Restart with BattlEye disabled.\n");
        return 2;
    }
    if (ProcessHasModule(pid, L"HamonNative.dll")) { fwprintf(stderr, L"HamonNative.dll is already loaded\n"); return 1; }

    HANDLE proc = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION |
                              PROCESS_VM_WRITE | PROCESS_VM_READ, FALSE, pid);
    if (!proc) { fwprintf(stderr, L"OpenProcess failed (%lu)\n", GetLastError()); return 1; }

    size_t bytes = (wcslen(dll) + 1) * sizeof(wchar_t);
    void* remote = VirtualAllocEx(proc, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    int rc = 1;
    if (remote && WriteProcessMemory(proc, remote, dll, bytes, nullptr)) {
        auto loadLib = reinterpret_cast<LPTHREAD_START_ROUTINE>(
            GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW"));
        HANDLE th = CreateRemoteThread(proc, nullptr, 0, loadLib, remote, 0, nullptr);
        if (th) {
            WaitForSingleObject(th, 15000);
            DWORD code = 0;
            GetExitCodeThread(th, &code);
            CloseHandle(th);
            if (code) {
                wprintf(L"Loaded %s into pid %lu.\nLog: %%LOCALAPPDATA%%\\HamonNative\\hamon.log\n", dll, pid);
                rc = 0;
            } else {
                fwprintf(stderr, L"LoadLibraryW returned NULL in the game process\n");
            }
        } else {
            fwprintf(stderr, L"CreateRemoteThread failed (%lu)\n", GetLastError());
        }
    } else {
        fwprintf(stderr, L"could not write the DLL path into the game (%lu)\n", GetLastError());
    }
    if (remote) VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
    CloseHandle(proc);
    return rc;
}
