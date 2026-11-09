// ImGui overlay drawn inside the game's swapchain via the Present hook.
//
// Visual design modelled on the Stand menu (left vertical tab column, 32px command rows,
// solid magenta selection bar, translucent black list, description footer). Drawn with raw
// draw-list primitives (like Stand) rather than stock ImGui widgets. Metrics come from
// Stand's renderer defaults, scaled to the current resolution.
#include "overlay.hpp"

#include <windows.h>
#include <d3d11.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <vector>

#include "imgui.h"
#include "backends/imgui_impl_dx11.h"
#include "backends/imgui_impl_win32.h"

#include "features.hpp"
#include "log.hpp"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace hamon {

// ---- Stand design constants (1080p reference; scaled at draw time) ----
namespace design {
    // From Stand: tabs_width 112, command_width 450, command_height 32, addressbar_height 24,
    // MenuGrid spacer 3, scrollbar_width 6. Text: command/tabs 15 * 0.021875 * 2 sprite scale
    // (~24px at 1080p), address bar 12 * ... (~18px).
    constexpr float TAB_W = 112, CMD_W = 450, ROW_H = 32, HEADER_H = 24, SPACER = 3, SCROLLBAR_W = 6;
    constexpr float FONT_ROW = 24, FONT_HDR = 18;
    constexpr float ORIGIN_X = 1323, ORIGIN_Y = 560;   // MenuGrid::default_origin (top-left, 1920x1080 HUD)
    constexpr int   ROWS = 14;
    constexpr ImU32 ACCENT   = IM_COL32(255, 0, 255, 255);   // magenta
    constexpr ImU32 LIST_BG  = IM_COL32(0, 0, 0, 102);       // black ~40%, as in the reference shot
    constexpr ImU32 TAB_BG   = IM_COL32(0, 0, 0, 102);
    constexpr ImU32 TEXT      = IM_COL32(235, 235, 235, 255);
    constexpr ImU32 TEXT_SEL  = IM_COL32(255, 255, 255, 255);
    constexpr ImU32 TEXT_DIM  = IM_COL32(170, 170, 170, 255);
}

// ---- menu model ----
enum class Kind { Sub, Toggle, Slider, Action, Info };
struct Row {
    const char* name;
    Kind        kind;
    const char* desc  = "";
    bool*       b     = nullptr;
    float*      f     = nullptr;
    float       fmin = 0, fmax = 1, fstep = 0.1f;
    void      (*action)() = nullptr;
    const char* (*info)() = nullptr;
};
struct Tab { const char* name; std::vector<Row> rows; };

static void SetVisible(bool v);

static void ActChat()    { SafeSystemChat("[Hamon] systemChat from the native menu."); }
static void ActHeal()    { FeaturesHeal(); }
static void ActSuicide() { SetVisible(false); FeaturesSuicide(); }
static const char* InfoTime() { static char b[32]; if (!SpActive()) return "-"; snprintf(b, sizeof b, "%.2f", SafeTime()); return b; }
static const char* InfoTick() { static char b[32]; if (!SpActive()) return "-"; snprintf(b, sizeof b, "%.2f", SafeTick()); return b; }
static const char* InfoClass() {
    static char b[96];
    if (!SpActive()) return "-";
    return SafeTypeOfPlayer(b, sizeof b) ? b : "<fault>";
}

static std::vector<Tab> BuildModel() {
    return {
        // Hamon fn_tabself.sqf (top-level items, plus Super Run / Invisibility from its
        // Movement / Appearance submenus until submenus are ported).
        {"Self", {
            {"Immortality",        Kind::Toggle, "You can't be damaged.",                     &g_feat.immortal},
            {"Auto Heal",          Kind::Toggle, "Heals you whenever you're hurt.",           &g_feat.autoHeal},
            {"Refill Health",      Kind::Action, "Fully heals you.",                          nullptr, nullptr, 0, 1, 0, ActHeal},
            {"Infinite Stamina",   Kind::Toggle, "Never get tired.",                          &g_feat.stamina},
            {"Ignored By Enemies", Kind::Toggle, "Enemy AI won't target you (captive).",      &g_feat.captive},
            {"Invisibility",       Kind::Toggle, "Hides your unit, including from yourself.", &g_feat.invisible},
            {"Super Run",          Kind::Slider, "Animation speed multiplier. 1.0 is normal.", nullptr, &g_feat.superRun, 1.0f, 3.0f, 0.1f},
            {"Suicide",            Kind::Action, "",                                          nullptr, nullptr, 0, 1, 0, ActSuicide},
        }},
        {"Vehicle", {{"(port target: fn_tabvehicle.sqf)", Kind::Info, "Not wired yet."}}},
        {"World",   {{"(port target: fn_tabworld.sqf)",   Kind::Info, "Not wired yet."}}},
        {"Game",    {{"(port target: fn_tabgame.sqf)",    Kind::Info, "Not wired yet."}}},
        {"Debug", {
            {"time",          Kind::Info,   "Mission time, read natively.",      nullptr, nullptr, 0, 1, 0, nullptr, InfoTime},
            {"diag_tickTime", Kind::Info,   "Engine tick, read natively.",       nullptr, nullptr, 0, 1, 0, nullptr, InfoTick},
            {"typeOf player", Kind::Info,   "Player class, via the invoker.",    nullptr, nullptr, 0, 1, 0, nullptr, InfoClass},
            {"Send systemChat test", Kind::Action, "Fire a chat line natively.", nullptr, nullptr, 0, 1, 0, ActChat},
        }},
    };
}

// ---- state ----
static bool                 s_init    = false;
static bool                 s_visible = false;
static ID3D11Device*        s_device  = nullptr;
static ID3D11DeviceContext* s_context = nullptr;
static HWND                 s_wnd     = nullptr;
static WNDPROC              s_oldProc = nullptr;
static ImFont*              s_font    = nullptr;
static std::vector<Tab>     s_tabs;
static int                  s_tab     = 0;
static std::vector<int>     s_cursor;   // per-tab
static int                  s_scroll  = 0;

static LRESULT CALLBACK HookedWndProc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    if (s_visible) {
        ImGui_ImplWin32_WndProcHandler(h, msg, w, l);
        switch (msg) {   // the menu owns input while it's open
            case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
            case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_MBUTTONDOWN: case WM_MBUTTONUP:
            case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL:
            case WM_KEYDOWN: case WM_KEYUP: case WM_CHAR: case WM_SYSKEYDOWN: case WM_SYSKEYUP:
                return TRUE;
            default: break;
        }
    }
    return CallWindowProcW(s_oldProc, h, msg, w, l);
}

static bool Init(IDXGISwapChain* sc) {
    if (FAILED(sc->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&s_device)))) {
        Log("overlay: GetDevice failed"); return false;
    }
    s_device->GetImmediateContext(&s_context);
    DXGI_SWAP_CHAIN_DESC d = {};
    sc->GetDesc(&d);
    s_wnd = d.OutputWindow;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    // Stand renders Be Vietnam Pro at ~24px; Segoe UI (regular) is the closest font that ships
    // with Windows. Atlas built at the row size; the header draws it smaller.
    float px = design::FONT_ROW * (d.BufferDesc.Height / 1080.0f);
    ImFontConfig cfg;
    cfg.OversampleH = 3;
    cfg.OversampleV = 2;
    s_font = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", px, &cfg);
    if (!s_font) s_font = io.Fonts->AddFontDefault();

    if (!ImGui_ImplWin32_Init(s_wnd) || !ImGui_ImplDX11_Init(s_device, s_context)) {
        Log("overlay: ImGui backend init failed"); return false;
    }
    s_oldProc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrW(s_wnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&HookedWndProc)));
    s_tabs = BuildModel();
    s_cursor.assign(s_tabs.size(), 0);
    Log("overlay: ImGui %s ready, window %p, font %.0fpx", IMGUI_VERSION, s_wnd, px);
    s_init = true;
    return true;
}

static void Text(ImDrawList* dl, float sz, ImVec2 p, ImU32 col, const char* t) {
    dl->AddText(s_font, sz, p, col, t);
}
static void TextR(ImDrawList* dl, float sz, float rx, float y, ImU32 col, const char* t) {
    ImVec2 ts = s_font->CalcTextSizeA(sz, FLT_MAX, 0, t);
    dl->AddText(s_font, sz, ImVec2(rx - ts.x, y), col, t);
}

static const char* RowValue(const Row& r, char* buf, size_t n) {
    switch (r.kind) {
        case Kind::Sub:    return "";   // drawn as a chevron
        case Kind::Toggle: return "";   // drawn as a checkbox
        case Kind::Slider: snprintf(buf, n, "< %.1f >", r.f ? *r.f : 0.0f); return buf;
        case Kind::Action: return "";
        case Kind::Info:   return r.info ? r.info() : "";
    }
    return "";
}

// Stand-style checkbox: rounded white outline, white tick when on. x2 = right edge.
static void DrawCheck(ImDrawList* dl, float x2, float cy, float s, bool on, ImU32 col) {
    float sz = 20.0f * s, x1 = x2 - sz, y1 = cy - sz * 0.5f, y2 = cy + sz * 0.5f;
    dl->AddRect(ImVec2(x1, y1), ImVec2(x2, y2), col, 3.0f * s, 0, 2.0f * s);
    if (on) {
        ImVec2 a(x1 + sz * 0.22f, y1 + sz * 0.52f), b(x1 + sz * 0.42f, y2 - sz * 0.24f), c(x2 - sz * 0.2f, y1 + sz * 0.26f);
        dl->AddLine(a, b, col, 2.5f * s);
        dl->AddLine(b, c, col, 2.5f * s);
    }
}

// Stand-style submenu chevron. x2 = right edge.
static void DrawChevron(ImDrawList* dl, float x2, float cy, float s, ImU32 col) {
    float w = 8.0f * s, h = 16.0f * s;
    ImVec2 pts[3] = {ImVec2(x2 - w, cy - h * 0.5f), ImVec2(x2, cy), ImVec2(x2 - w, cy + h * 0.5f)};
    dl->AddPolyline(pts, 3, col, 0, 3.0f * s);
}

static void SetVisible(bool v) {
    s_visible = v;
    if (s_init) ImGui::GetIO().MouseDrawCursor = v;
    Log("menu %s", v ? "opened" : "closed");
}

static void Activate(Row& r) {
    if (r.kind == Kind::Toggle && r.b) { *r.b = !*r.b; FeaturesApply(); }
    else if (r.kind == Kind::Action && r.action) r.action();
}

static void Nudge(Row& r, int dir) {
    if (r.kind != Kind::Slider || !r.f) return;
    float v = *r.f + dir * r.fstep;
    v = std::round(v / r.fstep) * r.fstep;   // stay on the step grid (no 0.9999 drift)
    *r.f = std::clamp(v, r.fmin, r.fmax);
    FeaturesApply();
}

// Keys are polled directly (GetAsyncKeyState), like Stand, so they work regardless of Num Lock
// and of how the game consumes window messages. Hold to repeat after 400 ms, then every 75 ms.
struct KeyState { bool down = false; ULONGLONG next = 0; };

static bool KeyHit(std::initializer_list<int> vks, KeyState& st, bool repeat) {
    bool down = false;
    for (int vk : vks) down |= (GetAsyncKeyState(vk) & 0x8000) != 0;
    ULONGLONG now = GetTickCount64();
    if (!down) { st.down = false; return false; }
    if (!st.down) { st.down = true; st.next = now + 400; return true; }
    if (repeat && now >= st.next) { st.next = now + 75; return true; }
    return false;
}

// Stand's default input scheme (Stand/input.hpp).
void OverlayPollKeys(bool focused) {
    static KeyState kOpen, kRootUp, kRootDown, kUp, kDown, kLeft, kRight, kClick, kBack;
    if (!s_init || !focused) return;
    if (KeyHit({VK_F4, VK_ADD}, kOpen, false)) SetVisible(!s_visible);
    if (!s_visible || s_tabs.empty()) return;

    int nTabs = (int)s_tabs.size();
    if (KeyHit({VK_RSHIFT, VK_NUMPAD7}, kRootUp, true))     { s_tab = (s_tab - 1 + nTabs) % nTabs; s_scroll = 0; return; }
    if (KeyHit({VK_RCONTROL, VK_NUMPAD1}, kRootDown, true)) { s_tab = (s_tab + 1) % nTabs; s_scroll = 0; return; }

    auto& rows = s_tabs[s_tab].rows;
    int n = (int)rows.size();
    if (!n) return;
    int& cur = s_cursor[s_tab];
    if (KeyHit({VK_DOWN, VK_NUMPAD2}, kDown, true)) cur = (cur + 1) % n;
    if (KeyHit({VK_UP, VK_NUMPAD8}, kUp, true))     cur = (cur - 1 + n) % n;

    Row& r = rows[cur];
    if (KeyHit({VK_RIGHT, VK_NUMPAD6}, kRight, true)) Nudge(r, +1);
    if (KeyHit({VK_LEFT, VK_NUMPAD4}, kLeft, true))   Nudge(r, -1);
    if (KeyHit({VK_RETURN, VK_NUMPAD5}, kClick, false)) Activate(r);
    KeyHit({VK_BACK, VK_NUMPAD0}, kBack, false);   // Back: no submenus yet
}

static void DrawMenu() {
    using namespace design;
    ImGuiIO& io = ImGui::GetIO();
    // Stand lays the menu out on a 1920x1080 HUD, letterboxed/pillarboxed to 16:9.
    float W = io.DisplaySize.x, H = io.DisplaySize.y, s, offX = 0, offY = 0;
    if (W / H >= 16.0f / 9.0f) { s = H / 1080.0f; offX = (W - 1920.0f * s) * 0.5f; }
    else                       { s = W / 1920.0f; offY = (H - 1080.0f * s) * 0.5f; }
    float tabW = TAB_W * s, cmdW = CMD_W * s, rowH = ROW_H * s, scroll = SCROLLBAR_W * s;
    float hdrH = HEADER_H * s, gap = SPACER * s;
    float fRow = FONT_ROW * s, fHdr = FONT_HDR * s;

    int nTabs = (int)s_tabs.size();
    auto& rows = s_tabs[s_tab].rows;
    int n = (int)rows.size();
    int& cur = s_cursor[s_tab];
    int visible = n < ROWS ? n : ROWS;
    if (cur < s_scroll) s_scroll = cur;
    if (cur >= s_scroll + visible) s_scroll = cur - visible + 1;

    float listH = rowH * visible;
    float menuW = tabW + gap + cmdW;
    float ox = offX + ORIGIN_X * s;
    float oy = offY + ORIGIN_Y * s;
    float ty0 = oy + hdrH + gap;                // body begins one spacer below the address bar

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    auto vcentre = [&](float boxH, float font) { return (boxH - font) * 0.5f; };

    // address bar: magenta, "HAMON / <tab>" left, "<cur>/<n>" right
    dl->AddRectFilled(ImVec2(ox, oy), ImVec2(ox + menuW, oy + hdrH), ACCENT);
    char hdr[96]; snprintf(hdr, sizeof hdr, "HAMON / %s", s_tabs[s_tab].name);
    Text(dl, fHdr, ImVec2(ox + 6 * s, oy + vcentre(hdrH, fHdr)), TEXT_SEL, hdr);
    char cnt[24]; snprintf(cnt, sizeof cnt, "%d/%d", n ? cur + 1 : 0, n);
    TextR(dl, fHdr, ox + menuW - 6 * s, oy + vcentre(hdrH, fHdr), TEXT_SEL, cnt);

    // left tabs
    for (int i = 0; i < nTabs; ++i) {
        float yy = ty0 + i * rowH;
        bool act = i == s_tab;
        dl->AddRectFilled(ImVec2(ox, yy), ImVec2(ox + tabW, yy + rowH), act ? ACCENT : TAB_BG);
        Text(dl, fRow, ImVec2(ox + 6 * s, yy + vcentre(rowH, fRow)), act ? TEXT_SEL : TEXT, s_tabs[i].name);
    }

    // list
    float lx = ox + tabW + gap;
    dl->AddRectFilled(ImVec2(lx, ty0), ImVec2(lx + cmdW, ty0 + listH), LIST_BG);
    char vbuf[64];
    for (int vi = 0; vi < visible; ++vi) {
        int i = s_scroll + vi;
        if (i >= n) break;
        const Row& r = rows[i];
        float ry = ty0 + vi * rowH;
        bool sel = i == cur;
        if (sel) dl->AddRectFilled(ImVec2(lx, ry), ImVec2(lx + cmdW, ry + rowH), ACCENT);
        ImU32 tcol = (r.kind == Kind::Info && !sel) ? TEXT_DIM : (sel ? TEXT_SEL : TEXT);
        Text(dl, fRow, ImVec2(lx + 6 * s, ry + vcentre(rowH, fRow)), tcol, r.name);
        float rightX = lx + cmdW - 6 * s - (n > visible ? scroll : 0);
        ImU32 vcol = sel ? TEXT_SEL : TEXT;
        if (r.kind == Kind::Toggle) {
            DrawCheck(dl, rightX, ry + rowH * 0.5f, s, r.b && *r.b, vcol);
        } else if (r.kind == Kind::Sub) {
            DrawChevron(dl, rightX - 2 * s, ry + rowH * 0.5f, s, vcol);
        } else {
            const char* val = RowValue(r, vbuf, sizeof vbuf);
            if (val[0]) TextR(dl, fRow, rightX, ry + vcentre(rowH, fRow), vcol, val);
        }
    }

    // scrollbar
    if (n > visible) {
        float sx = lx + cmdW - scroll;
        dl->AddRectFilled(ImVec2(sx, ty0), ImVec2(sx + scroll, ty0 + listH), IM_COL32(0, 0, 0, 120));
        dl->AddRectFilled(ImVec2(sx, ty0 + listH * s_scroll / n), ImVec2(sx + scroll, ty0 + listH * (s_scroll + visible) / n), ACCENT);
    }

    // mouse: hover to select, click to activate; click a tab to switch
    ImVec2 m = io.MousePos;
    for (int i = 0; i < nTabs; ++i) {
        float yy = ty0 + i * rowH;
        if (m.x >= ox && m.x <= ox + tabW && m.y >= yy && m.y <= yy + rowH && ImGui::IsMouseClicked(0)) { s_tab = i; s_scroll = 0; }
    }
    for (int vi = 0; vi < visible; ++vi) {
        int i = s_scroll + vi;
        if (i >= n) break;
        float ry = ty0 + vi * rowH;
        if (m.x >= lx && m.x <= lx + cmdW && m.y >= ry && m.y <= ry + rowH) {
            cur = i;
            if (ImGui::IsMouseClicked(0)) Activate(rows[i]);
        }
    }
}

bool OverlayVisible() { return s_visible; }

void OverlayRender(IDXGISwapChain* sc) {
    if (!s_init && !Init(sc)) return;
    if (!s_visible) return;

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    DrawMenu();
    ImGui::Render();

    ID3D11Texture2D* backbuffer = nullptr;
    if (SUCCEEDED(sc->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&backbuffer))) && backbuffer) {
        ID3D11RenderTargetView* rtv = nullptr;
        if (SUCCEEDED(s_device->CreateRenderTargetView(backbuffer, nullptr, &rtv)) && rtv) {
            s_context->OMSetRenderTargets(1, &rtv, nullptr);
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
            rtv->Release();
        }
        backbuffer->Release();
    }
}

void OverlayShutdown() {
    if (!s_init) return;
    if (s_wnd && s_oldProc)
        SetWindowLongPtrW(s_wnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(s_oldProc));
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    if (s_context) { s_context->Release(); s_context = nullptr; }
    if (s_device)  { s_device->Release();  s_device = nullptr; }
    s_init = false;
    Log("overlay: shut down");
}

}  // namespace hamon
