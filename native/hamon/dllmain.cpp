// HamonNative skeleton: proves the load -> build check -> Present hook -> SQF invoker chain.
//
// Singleplayer only. The layer does nothing unless all of these hold:
//   - the host is arma3_x64.exe build 2.22.154089 (build_check.hpp)
//   - BattlEye is not loaded in the process
//   - Present runs on the game window's thread (so engine calls happen on the engine thread)
//   - a world exists and isMultiplayer is false (checked every second)
// Every engine call is wrapped in SEH; any fault disables the layer instead of the game.
// Ctrl+End (with the game focused) unloads the DLL.
#include <windows.h>
#include <d3d11.h>
#include <cstdio>

#include "sqf_abi.hpp"
#include "build_check.hpp"
#include "log.hpp"
#include "present_hook.hpp"

using hamon::Log;

static HMODULE       g_self      = nullptr;
static volatile long g_unloading = 0;

// Present-thread state (only touched from the first thread that calls Present).
static DWORD     g_presentTid = 0;
static HWND      g_gameWnd    = nullptr;
static bool      g_threadOk   = false;
static bool      g_dead       = false;
static int       g_lastSp     = -2;
static float     g_lastTime   = -1.0f;
static ULONGLONG g_nextCheck  = 0;

// ---- engine calls (may fault if an assumption is wrong; always called through Safe*) ----

__declspec(noinline) static int IsSingleplayerUnsafe() { return sqf::IsSingleplayer() ? 1 : 0; }

__declspec(noinline) static float MissionTimeUnsafe() { return sqf::Call(sqf::rva::n_time).AsNumber(); }

__declspec(noinline) static void SelfTestUnsafe(char* out, size_t n) {
    using namespace sqf;
    GameValue up   = Call(rva::u_toUpper, GameValue::String("hamon"));
    GameValue tick = Call(rva::n_diag_tickTime);
    GameValue t    = Call(rva::n_time);
    snprintf(out, n, "toUpper \"hamon\" = \"%s\", diag_tickTime = %.3f, time = %.3f",
             up.AsString(), tick.AsNumber(), t.AsNumber());
}

__declspec(noinline) static void GreetUnsafe() {
    sqf::Call(sqf::rva::u_systemChat,
              sqf::GameValue::String("[Hamon] native layer loaded (singleplayer). Ctrl+End unloads it."));
}

static int SafeIsSingleplayer() {
    __try { return IsSingleplayerUnsafe(); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}
static bool SafeMissionTime(float* out) {
    __try { *out = MissionTimeUnsafe(); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static bool SafeSelfTest(char* out, size_t n) {
    __try { SelfTestUnsafe(out, n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static bool SafeGreet() {
    __try { GreetUnsafe(); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// ---- unload ----

static DWORD WINAPI UnloadThread(LPVOID) {
    Log("unloading");
    hamon::UnhookPresent();
    Log("Present restored, freeing the DLL");
    FreeLibraryAndExitThread(g_self, 0);
}

static void RequestUnload() {
    if (_InterlockedCompareExchange(&g_unloading, 1, 0) != 0) return;
    if (HANDLE t = CreateThread(nullptr, 0, UnloadThread, nullptr, 0, nullptr)) CloseHandle(t);
}

// ---- per frame ----

void hamon::OnFrame(IDXGISwapChain* sc) {
    if (g_unloading) return;
    if (!g_presentTid) {
        g_presentTid = GetCurrentThreadId();
        DXGI_SWAP_CHAIN_DESC d = {};
        sc->GetDesc(&d);
        g_gameWnd = d.OutputWindow;
        DWORD wndTid = g_gameWnd ? GetWindowThreadProcessId(g_gameWnd, nullptr) : 0;
        g_threadOk = g_gameWnd && wndTid == g_presentTid;
        Log("first Present: thread %lu, game window %p owned by thread %lu, %ux%u -> %s",
            g_presentTid, g_gameWnd, wndTid, d.BufferDesc.Width, d.BufferDesc.Height,
            g_threadOk ? "same thread, engine calls allowed"
                       : "different threads, engine calls disabled (needs a simulation-thread hook)");
    }
    if (GetCurrentThreadId() != g_presentTid) return;

    if (GetForegroundWindow() == g_gameWnd && (GetAsyncKeyState(VK_CONTROL) & 0x8000) &&
        (GetAsyncKeyState(VK_END) & 0x8000)) {
        RequestUnload();
        return;
    }
    if (!g_threadOk || g_dead) return;

    ULONGLONG now = GetTickCount64();
    if (now < g_nextCheck) return;
    g_nextCheck = now + 1000;

    int sp = SafeIsSingleplayer();
    if (sp < 0) { Log("fault calling isMultiplayer; disabling the layer"); g_dead = true; return; }
    if (sp != g_lastSp) {
        Log(sp ? "singleplayer world present: active" : "no world or multiplayer session: inert");
        g_lastSp = sp;
        if (!sp) g_lastTime = -1.0f;
    }
    if (!sp) return;

    float t = 0.0f;
    if (!SafeMissionTime(&t)) { Log("fault calling time; disabling the layer"); g_dead = true; return; }
    bool newMission = g_lastTime < 0.0f || t + 0.5f < g_lastTime;
    g_lastTime = t;
    if (!newMission) return;

    char buf[256];
    if (!SafeSelfTest(buf, sizeof(buf))) { Log("fault in ABI self-test; disabling the layer"); g_dead = true; return; }
    Log("ABI self-test: %s", buf);
    if (!SafeGreet()) { Log("fault calling systemChat; disabling the layer"); g_dead = true; return; }
    Log("greeting sent with systemChat");
}

// ---- load ----

static bool HostIsArma() {
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
    const wchar_t* exe = L"\\arma3_x64.exe";
    size_t len = wcslen(exe);
    return n > len && _wcsicmp(path + n - len, exe) == 0;
}

static DWORD WINAPI InitThread(LPVOID) {
    hamon::LogInit();
    Log("HamonNative loaded at %p into pid %lu", g_self, GetCurrentProcessId());
    char why[256] = "";
    if (!HostIsArma()) {
        Log("host is not arma3_x64.exe; staying inert and unloading");
    } else if (GetModuleHandleW(L"BEClient_x64.dll") || GetModuleHandleW(L"BEClient.dll")) {
        Log("BattlEye is loaded; Hamon native is singleplayer only, unloading");
    } else if (!hamon::CheckBuild(why, sizeof(why))) {
        Log("build check failed: %s; unloading", why);
    } else if (!hamon::HookPresent()) {
        Log("Present hook failed; unloading");
    } else {
        Log("build 2.22.154089 confirmed, Present hooked");
        for (int i = 0; i < 100 && hamon::PresentCalls() == 0 && !g_unloading; ++i) Sleep(100);
        if (hamon::PresentCalls() == 0)
            Log("no Present calls in 10 s: the game's swapchain may not share the dummy's vtable");
        return 0;
    }
    FreeLibraryAndExitThread(g_self, 0);
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = module;
        DisableThreadLibraryCalls(module);
        if (HANDLE t = CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr)) CloseHandle(t);
    }
    return TRUE;
}
