// IDXGISwapChain::Present hook by patching DXGI's shared swapchain vtable slot (index 8).
#pragma once

struct IDXGISwapChain;

namespace hamon {
bool HookPresent();          // finds the vtable with a throwaway device; true on success
void UnhookPresent();        // restores the slot and waits for in-flight calls to drain
long PresentCalls();         // number of hooked Present calls so far
void OnFrame(IDXGISwapChain* sc);   // implemented in dllmain.cpp, runs before every Present
}
