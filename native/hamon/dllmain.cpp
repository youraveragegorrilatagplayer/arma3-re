// HamonNative: native layer for the Hamon menu (singleplayer only).
//
// Chain: load -> build check -> BattlEye-off -> Present hook -> (first Present) confirm the
// hook runs on the game window thread -> draw an ImGui menu in the game's swapchain and call
// SQF handlers from it. F4 / Numpad + toggles the menu (Stand's keys); Left Ctrl+End unloads
// the DLL. Every engine call
// is SEH-guarded, so a wrong assumption disables the layer instead of crashing the game.
#include <windows.h>
#include <d3d11.h>
#include <cstdio>
#include <cstring>

#include "sqf_abi.hpp"
#include "build_check.hpp"
#include "log.hpp"
#include "present_hook.hpp"
#include "overlay.hpp"
#include "features.hpp"

using hamon::Log;

static HMODULE       g_self      = nullptr;
static volatile long g_unloading = 0;

// Present-thread state (only touched from the first thread that calls Present).
static DWORD g_presentTid = 0;
static HWND  g_gameWnd    = nullptr;
static bool  g_threadOk   = false;
static bool  g_dead       = false;
static int   g_lastSp     = -2;
static bool  g_greeted    = false;

// ---- engine calls (may fault if an assumption is wrong; always reached through Safe*) ----

__declspec(noinline) static int IsSpUnsafe() { return sqf::IsSingleplayer() ? 1 : 0; }
__declspec(noinline) static float TimeUnsafe() { return sqf::Call(sqf::rva::n_time).AsNumber(); }
__declspec(noinline) static float TickUnsafe() { return sqf::Call(sqf::rva::n_diag_tickTime).AsNumber(); }
__declspec(noinline) static void TypeOfPlayerUnsafe(char* out, unsigned n) {
    sqf::GameValue p = sqf::Call(sqf::rva::n_player);
    sqf::GameValue t = sqf::Call(sqf::rva::u_typeOf, p);
    strncpy_s(out, n, t.AsString(), _TRUNCATE);
}
__declspec(noinline) static void SystemChatUnsafe(const char* msg) {
    sqf::Call(sqf::rva::u_systemChat, sqf::GameValue::String(msg));
}

// Direct memory, no command handler: player object -> raw entity pointer -> read the struct.
__declspec(noinline) static void* PlayerEntityUnsafe() {
    sqf::GameValue p = sqf::Call(sqf::rva::n_player);
    if (p.IsNil()) return nullptr;
    using Fn = void* (*)(const sqf::GameValue*);
    return sqf::At<Fn>(sqf::rva::fn_entityFromValue)(&p);
}
__declspec(noinline) static bool VelocityUnsafe(float v[3]) {
    char* ent = static_cast<char*>(PlayerEntityUnsafe());
    if (!ent) return false;
    char* tf = *reinterpret_cast<char**>(ent + 0xD0);   // transform sub-object
    if (!tf) return false;
    const float* vv = reinterpret_cast<const float*>(tf + 0x54);
    v[0] = vv[0]; v[1] = vv[1]; v[2] = vv[2];
    return true;
}

static int SafeIsSp() { __try { return IsSpUnsafe(); } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; } }

namespace hamon {
bool SpActive() { return g_lastSp == 1; }
float SafeTime() { __try { return TimeUnsafe(); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0.0f; } }
float SafeTick() { __try { return TickUnsafe(); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0.0f; } }
bool SafeTypeOfPlayer(char* out, unsigned n) {
    __try { TypeOfPlayerUnsafe(out, n); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool SafeSystemChat(const char* msg) {
    __try { SystemChatUnsafe(msg); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool SafeEntityPtr(unsigned long long* out) {
    __try { *out = reinterpret_cast<unsigned long long>(PlayerEntityUnsafe()); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool SafeVelocity(float v[3]) {
    __try { return VelocityUnsafe(v); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
}  // namespace hamon

// ---- unload ----

static DWORD WINAPI UnloadThread(LPVOID) {
    Log("unloading");
    hamon::UnhookPresent();     // restores Present and waits for in-flight calls to drain
    hamon::OverlayShutdown();   // safe now: no more OverlayRender can run
    Log("Present restored, freeing the DLL");
    FreeLibraryAndExitThread(g_self, 0);
}

static void RequestUnload() {
    if (_InterlockedCompareExchange(&g_unloading, 1, 0) != 0) return;
    if (HANDLE t = CreateThread(nullptr, 0, UnloadThread, nullptr, 0, nullptr)) CloseHandle(t);
}

static bool Edge(int vk, bool& prev) {
    bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
    bool hit = down && !prev;
    prev = down;
    return hit;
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
        Log("first Present: thread %lu, window %p (thread %lu), %ux%u -> %s", g_presentTid, g_gameWnd,
            wndTid, d.BufferDesc.Width, d.BufferDesc.Height,
            g_threadOk ? "engine calls allowed" : "different thread, layer disabled");
    }
    if (GetCurrentThreadId() != g_presentTid) return;

    // Unload is LEFT Ctrl + End: Right Ctrl is Stand's "next tab" key, and with Num Lock off
    // Numpad 1 (also "next tab") sends End.
    static bool pEnd = false;
    bool focused = GetForegroundWindow() == g_gameWnd;
    if (focused && (GetAsyncKeyState(VK_LCONTROL) & 0x8000) && Edge(VK_END, pEnd)) { RequestUnload(); return; }
    if (!g_threadOk || g_dead) return;
    OverlayPollKeys(focused);

    // Refresh the singleplayer flag about once a second.
    static ULONGLONG nextCheck = 0;
    ULONGLONG now = GetTickCount64();
    if (now >= nextCheck) {
        nextCheck = now + 1000;
        int sp = SafeIsSp();
        if (sp < 0) { Log("fault calling isMultiplayer; disabling the layer"); g_dead = true; return; }
        if (sp != g_lastSp) { Log(sp ? "singleplayer world: active" : "no world / multiplayer: inert"); g_lastSp = sp; }
        if (!sp) g_greeted = false;
        if (sp && !g_greeted) {
            g_greeted = SafeSystemChat("[Hamon] native menu ready. F4 or Numpad + opens it.");
            if (g_greeted) Log("greeting sent");
        }
        if (sp) FeaturesTick();   // re-apply active features (survives respawn), auto heal
    }

    OverlayRender(sc);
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
        Log("host is not arma3_x64.exe; unloading");
    } else if (GetModuleHandleW(L"BEClient_x64.dll") || GetModuleHandleW(L"BEClient.dll")) {
        Log("BattlEye is loaded; Hamon native is singleplayer only, unloading");
    } else if (!hamon::CheckBuild(why, sizeof(why))) {
        Log("build check failed: %s; unloading", why);
    } else if (!hamon::HookPresent()) {
        Log("Present hook failed; unloading");
    } else {
        Log("build 2.22.154089 confirmed, Present hooked; F4 or Numpad + opens the menu");
        for (int i = 0; i < 100 && hamon::PresentCalls() == 0 && !g_unloading; ++i) Sleep(100);
        if (hamon::PresentCalls() == 0)
            Log("no Present calls yet; the hook fires on the first drawn frame");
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
