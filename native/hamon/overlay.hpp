// ImGui overlay drawn inside the game's own swapchain via the Present hook.
#pragma once

struct IDXGISwapChain;

namespace hamon {

void OverlayPollKeys(bool focused);       // Stand's input scheme: F4/Num+ open, numpad navigation
bool OverlayVisible();
void OverlayClose();                       // close the menu (e.g. before taking control of an AI)
void OverlayBackRefresh();                 // after an action: go back one level and rebuild that list
void Notify(const char* fmt, ...);         // Stand-style toast, top-left, 4 s (Hamon's notify)
void OverlayRender(IDXGISwapChain* sc);   // called every Present, on the game's render thread
void OverlayShutdown();                    // after Present is unhooked and drained

// SEH-guarded engine access, provided by dllmain.cpp (keeps __try away from C++ objects).
bool  SpActive();                              // singleplayer world present
float SafeTime();                              // mission time, 0 on fault
float SafeTick();                              // diag_tickTime, 0 on fault
bool  SafeTypeOfPlayer(char* out, unsigned n); // typeOf player into out; false on fault
bool  SafeSystemChat(const char* msg);         // systemChat msg; false on fault
bool  SafeEntityPtr(unsigned long long* out);  // player entity address, read directly; false on fault
bool  SafeVelocity(float xyz[3]);              // player velocity Vec3, read from the struct
int   SafeEspPoints(float* xy, int maxN);      // units' [east,north] offsets from the player; count

}  // namespace hamon
