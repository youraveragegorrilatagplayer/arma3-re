#include "present_hook.hpp"

#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>

#include "log.hpp"

namespace hamon {

using PresentFn = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT);

static void**        s_slot     = nullptr;
static PresentFn     s_original = nullptr;
static volatile long s_inFlight = 0;
static volatile long s_calls    = 0;

static HRESULT __stdcall HookedPresent(IDXGISwapChain* sc, UINT sync, UINT flags) {
    _InterlockedIncrement(&s_inFlight);
    _InterlockedIncrement(&s_calls);
    OnFrame(sc);
    HRESULT hr = s_original(sc, sync, flags);
    _InterlockedDecrement(&s_inFlight);
    return hr;
}

static bool WriteSlot(void** slot, void* value) {
    DWORD old = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) return false;
    *slot = value;
    VirtualProtect(slot, sizeof(void*), old, &old);
    return true;
}

bool HookPresent() {
    HINSTANCE inst = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc = {sizeof(wc)};
    wc.lpfnWndProc   = DefWindowProcW;
    wc.hInstance     = inst;
    wc.lpszClassName = L"HamonNativeDummy";
    RegisterClassExW(&wc);
    HWND wnd = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPED, 0, 0, 16, 16,
                               nullptr, nullptr, inst, nullptr);
    if (!wnd) { Log("dummy window failed (%lu)", GetLastError()); return false; }

    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount       = 1;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.Width  = 16;
    sd.BufferDesc.Height = 16;
    sd.BufferUsage       = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow      = wnd;
    sd.SampleDesc.Count  = 1;
    sd.Windowed          = TRUE;
    sd.SwapEffect        = DXGI_SWAP_EFFECT_DISCARD;

    IDXGISwapChain*      sc  = nullptr;
    ID3D11Device*        dev = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
                                               D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, &ctx);
    bool ok = false;
    if (SUCCEEDED(hr) && sc) {
        void** vtbl = *reinterpret_cast<void***>(sc);
        s_slot      = &vtbl[8];
        s_original  = reinterpret_cast<PresentFn>(*s_slot);
        ok = WriteSlot(s_slot, reinterpret_cast<void*>(&HookedPresent));
        Log("Present vtable slot %p, original %p, patched: %s", s_slot, s_original, ok ? "yes" : "no");
    } else {
        Log("D3D11CreateDeviceAndSwapChain failed: 0x%08lx", static_cast<unsigned long>(hr));
    }
    if (ctx) ctx->Release();
    if (dev) dev->Release();
    if (sc) sc->Release();
    DestroyWindow(wnd);
    UnregisterClassW(wc.lpszClassName, inst);
    return ok;
}

void UnhookPresent() {
    if (s_slot && s_original) WriteSlot(s_slot, reinterpret_cast<void*>(s_original));
    for (int i = 0; i < 200 && s_inFlight != 0; ++i) Sleep(10);
    Sleep(100);   // let the last caller finish its epilogue
}

long PresentCalls() { return s_calls; }

}  // namespace hamon
