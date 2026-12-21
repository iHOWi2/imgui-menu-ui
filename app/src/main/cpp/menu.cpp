// UI clone drawn with Dear ImGui only (ImDrawList + ImGuiIO). No game logic inside.
// All coordinates below are "design pixels" measured on the 1080x697 reference screenshot,
// then scaled to the real screen through P()/S().
#include "menu.h"
#include "imgui.h"
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <vector>

namespace
{

// ------------------------------------------------------------------ math
const float PI = 3.14159265f;
inline float Rad(float d) { return d * PI / 180.0f; }
inline float Clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
inline float EaseOut(float t) { t = Clamp01(t); float u = 1.0f - t; return 1.0f - u * u * u; }
inline float Approach(float cur, float target, float speed, float dt) { return cur + (target - cur) * (1.0f - expf(-speed * dt)); }
inline ImVec4 Hex(unsigned rgb, float a = 1.0f)
{
    return ImVec4(((rgb >> 16) & 255) / 255.0f, ((rgb >> 8) & 255) / 255.0f, (rgb & 255) / 255.0f, a);
}
inline ImVec4 Mix(const ImVec4& a, const ImVec4& b, float t)
{
    return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
}

// ------------------------------------------------------------------ palette
enum { cWindow, cSidebar, cCard, cField, cActive, cLine, cText, cDim, cKnob, cOff, cOffKnob, cHud, cBgTop, cBgBot, cCount };
struct Theme { const char* name; ImVec4 c[cCount]; };

const Theme kThemes[] = {
    { "Dark", {
        Hex(0x181A20, 0.94f), Hex(0x101216, 0.92f), Hex(0x13151A, 0.90f), Hex(0x101216, 0.90f), Hex(0x23262E),
        Hex(0xFFFFFF, 0.05f), Hex(0xE9EBEF), Hex(0x7B7F89), Hex(0x1C1F26), Hex(0x23252D), Hex(0x3A3D4D),
        Hex(0x0C0D11, 0.92f), Hex(0x14113A), Hex(0x3B2A6E) } },
    { "Light", {
        Hex(0xF3F5F9, 0.96f), Hex(0xE4E8EF, 0.96f), Hex(0xFFFFFF, 0.95f), Hex(0xE4E8EF, 0.96f), Hex(0xFFFFFF),
        Hex(0x000000, 0.07f), Hex(0x1A1D24), Hex(0x8A8F9C), Hex(0xFFFFFF), Hex(0xD3D8E2), Hex(0xFFFFFF),
        Hex(0xFFFFFF, 0.94f), Hex(0x8DB9EE), Hex(0xE9D6F2) } },
    { "Midnight", {
        Hex(0x08090B, 0.96f), Hex(0x000000, 0.95f), Hex(0x0E0F13, 0.95f), Hex(0x000000, 0.95f), Hex(0x1A1C22),
        Hex(0xFFFFFF, 0.06f), Hex(0xF2F3F5), Hex(0x6C707A), Hex(0x08090B), Hex(0x1A1C22), Hex(0x33363F),
        Hex(0x000000, 0.92f), Hex(0x04050A), Hex(0x151B33) } },
    { "Ocean", {
        Hex(0x0F1A24, 0.94f), Hex(0x09121A, 0.92f), Hex(0x0B161F, 0.90f), Hex(0x09121A, 0.90f), Hex(0x1A2A38),
        Hex(0xFFFFFF, 0.05f), Hex(0xE3EEF5), Hex(0x6F8494), Hex(0x0F1A24), Hex(0x17242F), Hex(0x2E4254),
        Hex(0x08111A, 0.92f), Hex(0x051A27), Hex(0x135068) } },
};
const int kThemeCount = (int)(sizeof(kThemes) / sizeof(kThemes[0]));

const ImVec4 kAccents[] = {
    Hex(0xB4D2E6), Hex(0xA6E3C4), Hex(0xC5B9F6), Hex(0xF2A7BC), Hex(0xF1CF8E), Hex(0xF3A088), Hex(0x6FB1FF),
};
const int kAccentCount = (int)(sizeof(kAccents) / sizeof(kAccents[0]));

// ------------------------------------------------------------------ data (labels only, nothing is wired to anything)
struct Item { const char* label; bool on; float anim; };
struct Tab { const char* name; const char* group; std::vector<Item> items; const char* group2; std::vector<Item> items2; };
struct Section { std::vector<Tab> tabs; int tab; };
std::vector<Section> g_sec;

Item I(const char* label, int on) { return Item{ label, on != 0, on ? 1.0f : 0.0f }; }

void BuildData()
{
    if (!g_sec.empty())
        return;
    g_sec = {
        Section{ {
            Tab{ "Players", "Player ESP", {
                I("Enable ESP", 1), I("Player Box ESP", 0), I("Visible Check", 1), I("Skeleton ESP", 1),
                I("Offscreen Arrows", 1), I("Snaplines", 0), I("Name ESP", 1), I("Distance ESP", 1),
                I("Health Bar", 0), I("Weapon ESP", 1), I("Team Check", 0), I("Sleepers", 0),
                I("Head Dot", 1), I("Glow Outline", 0) }, nullptr, {} },
            Tab{ "Character", "Character", {
                I("Show Local Player", 1), I("Third Person", 0), I("Hands", 1), I("Held Item", 1),
                I("Clothing", 0), I("Backpack", 0) }, nullptr, {} },
            Tab{ "Chams", "Chams", {
                I("Enable Chams", 1), I("Visible Only", 0), I("Wireframe", 0), I("Flat Shading", 1),
                I("Rainbow", 0), I("Pulse", 0), I("Outline", 1) }, nullptr, {} },
            Tab{ "Resources", "Resource ESP", {
                I("Wood", 1), I("Stone", 1), I("Metal Ore", 0), I("Sulfur", 0), I("Hemp", 1),
                I("Barrels", 0), I("Crates", 1), I("Dropped Items", 1), I("Distance", 1), I("Icons", 0) }, nullptr, {} },
            Tab{ "World", "World ESP", {
                I("Animals", 1), I("Vehicles", 0), I("Stashes", 0), I("Airdrops", 1), I("Corpses", 0),
                I("Night Mode", 0), I("No Fog", 1) }, nullptr, {} },
        }, 0 },
        Section{ {
            Tab{ "General", "General", { I("Enable", 0), I("Visible Check", 1), I("Draw FOV", 1), I("Smoothing", 1), I("Team Check", 1) },
                 "Extra", { I("Crosshair", 1), I("Hit Marker", 0), I("Hit Sound", 0) } },
            Tab{ "Targeting", "Target", { I("Head", 1), I("Neck", 0), I("Chest", 0), I("Nearest", 1), I("Lock Target", 0) },
                 "Filters", { I("Ignore Team", 1), I("Ignore Sleepers", 1), I("Ignore Wounded", 0) } },
            Tab{ "Weapons", "Weapons", { I("Rifles", 1), I("Pistols", 1), I("Bows", 0), I("Melee", 0) },
                 "Indicators", { I("Ammo", 1), I("Reload", 0) } },
        }, 0 },
        Section{ {
            Tab{ "Configs", "Local configs", { I("Default", 1), I("Legit", 0), I("Stream", 0), I("Custom 1", 0), I("Custom 2", 0) },
                 "Options", { I("Auto Save", 1), I("Auto Load", 1), I("Backup", 0) } },
            Tab{ "Cloud", "Cloud configs", { I("Sync", 0), I("Public Profile", 0), I("Share Link", 0) },
                 "Options", { I("Notify", 1) } },
        }, 0 },
        Section{ {
            Tab{ "Environment", "Environment", { I("Always Day", 0), I("Bright Night", 1), I("No Rain", 0), I("No Fog", 1), I("Custom Sky", 0) },
                 "Foliage", { I("Hide Grass", 0), I("Hide Bushes", 0), I("Hide Trees", 0) } },
            Tab{ "Weather", "Weather", { I("Clear", 1), I("Storm", 0), I("Snow", 0) },
                 "Time", { I("Freeze Time", 0), I("Show Clock", 1) } },
        }, 0 },
        Section{ {
            Tab{ "Interface", "Interface", { I("Info Bar", 1), I("Watermark", 0), I("Animations", 1), I("Ripple Effect", 1), I("Blur", 0), I("Tooltips", 1) },
                 "Info Bar", { I("Players", 1), I("Ping", 1), I("FPS", 1), I("Clock", 1) } },
            Tab{ "Hotkeys", "Hotkeys", { I("Menu Button", 1), I("Double Tap", 0), I("Volume Keys", 0) },
                 "Gestures", { I("Swipe To Close", 0), I("Hold To Peek", 0) } },
            Tab{ "Language", "Language", { I("English", 1), I("Russian", 0), I("German", 0), I("Spanish", 0) },
                 "Format", { I("24h Clock", 1), I("Metric Units", 1) } },
        }, 0 },
        Section{ {
            Tab{ "Debug", "Debug", { I("Show Log", 0), I("Draw Bounds", 0), I("Frame Graph", 0), I("Verbose", 0), I("Safe Mode", 1) },
                 "Overlay", { I("Touch Points", 0), I("Layout Grid", 0) } },
            Tab{ "Logs", "Logs", { I("Errors", 1), I("Warnings", 1), I("Info", 0) },
                 "Output", { I("Save To File", 0), I("Timestamps", 1) } },
        }, 0 },
    };
}

// ------------------------------------------------------------------ state
struct State
{
    ImFont* font = nullptr;
    ImFont* fontS = nullptr;
    float base = 1.0f;                  // screen px per design px
    float sc = 1.0f, ox = 0.0f, oy = 0.0f, alpha = 1.0f, dt = 0.016f, time = 0.0f;
    bool open = true;
    float openAnim = 0.0f, introT = 0.0f, tabsT = -0.12f, contentT = -0.22f;
    int section = 0;
    float secY = 189.0f;
    float tabX = -1.0f;
    float scroll = 0.0f, scrollVel = 0.0f;
    bool dragList = false, dragBar = false;
    bool palette = false;
    float palAnim = 0.0f;
    int layer = 0;                      // 0 = menu, 1 = palette popup
    bool interactive = false;
    int theme = 0, accentIdx = 0;
    bool colorsInit = false;
    ImVec4 c[cCount];
    ImVec4 accent;
    bool showItems = true;
    float itemsAnim = 1.0f;
    ImVec2 ripplePos;
    float rippleT = 9.0f;
} G;

ImDrawList* DL = nullptr;

// ------------------------------------------------------------------ transform / color / input helpers
inline ImVec2 P(float x, float y) { return ImVec2(G.ox + x * G.sc, G.oy + y * G.sc); }
inline float S(float v) { return v * G.sc; }
inline ImU32 C(const ImVec4& c, float a = 1.0f)
{
    return ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, Clamp01(c.w * a * G.alpha)));
}
inline ImU32 T(int id, float a = 1.0f) { return C(G.c[id], a); }
inline ImU32 Acc(float a = 1.0f) { return C(G.accent, a); }
inline float F(float t, float delay) { return EaseOut((t - delay) / 0.34f); }   // staggered fade-in

inline bool In(const ImVec2& p, const ImVec2& a, const ImVec2& b) { return p.x >= a.x && p.x < b.x && p.y >= a.y && p.y < b.y; }

bool RawTap(const ImVec2& a, const ImVec2& b)
{
    ImGuiIO& io = ImGui::GetIO();
    if (!io.MouseReleased[0])
        return false;
    const float th = 14.0f * G.base;
    if (io.MouseDragMaxDistanceSqr[0] > th * th)
        return false;
    return In(io.MouseClickedPos[0], a, b) && In(io.MousePos, a, b);
}
bool Tap(const ImVec2& a, const ImVec2& b, int layer = 0)
{
    return G.interactive && G.layer == layer && RawTap(a, b);
}

// ------------------------------------------------------------------ drawing primitives
ImFont* FontFor(float size)
{
    ImFont* f = (size <= 12.5f) ? G.fontS : G.font;
    return f ? f : ImGui::GetFont();
}
float TxtW(const char* s, float size = 15.0f)
{
    return FontFor(size)->CalcTextSizeA(size * G.sc, FLT_MAX, 0.0f, s).x / G.sc;
}
void Txt(float x, float y, const char* s, ImU32 col, float size = 15.0f, float ax = 0.0f)
{
    ImFont* f = FontFor(size);
    float px = size * G.sc;
    if (fabsf(px - f->FontSize) < 0.75f)
        px = f->FontSize;                                   // keep glyphs crisp when not animating
    ImVec2 ts = f->CalcTextSizeA(px, FLT_MAX, 0.0f, s);
    ImVec2 p = P(x, y);
    p.x = floorf(p.x - ts.x * ax + 0.5f);
    p.y = floorf(p.y - ts.y * 0.5f + 0.5f);
    DL->AddText(f, px, p, col, s);
}
void Line(float x1, float y1, float x2, float y2, ImU32 c, float th = 1.7f) { DL->AddLine(P(x1, y1), P(x2, y2), c, S(th)); }
void Circ(float x, float y, float r, ImU32 c, float th = 1.7f) { DL->AddCircle(P(x, y), S(r), c, 32, S(th)); }
void Dot(float x, float y, float r, ImU32 c) { DL->AddCircleFilled(P(x, y), S(r), c, 24); }
void Arc(float x, float y, float r, float a0, float a1, ImU32 c, float th = 1.7f)
{
    DL->PathArcTo(P(x, y), S(r), a0, a1, 24);
    DL->PathStroke(c, ImDrawFlags_None, S(th));
}
void Box(float x0, float y0, float x1, float y1, ImU32 c, float r) { DL->AddRectFilled(P(x0, y0), P(x1, y1), c, S(r)); }

// Filled polygon in screen space; fixes the winding so ImGui anti-aliasing is always outward.
void Poly(ImVec2* p, int n, ImU32 col)
{
    float area = 0.0f;
    for (int i = 0; i < n; i++)
    {
        int j = (i + 1) % n;
        area += p[i].x * p[j].y - p[j].x * p[i].y;
    }
    if (area < 0.0f)
        for (int i = 0; i < n / 2; i++)
        {
            ImVec2 t = p[i];
            p[i] = p[n - 1 - i];
            p[n - 1 - i] = t;
        }
    DL->AddConcavePolyFilled(p, n, col);
}
void PolyD(const float* xy, int n, ImU32 col)      // design-space pairs
{
    ImVec2 pts[16];
    for (int i = 0; i < n && i < 16; i++)
        pts[i] = P(xy[i * 2], xy[i * 2 + 1]);
    Poly(pts, n, col);
}
// Tapered capsule between two joints.
void Limb(float ax, float ay, float bx, float by, float ra, float rb, ImU32 col)
{
    ImVec2 a = P(ax, ay), b = P(bx, by);
    float dx = b.x - a.x, dy = b.y - a.y, l = sqrtf(dx * dx + dy * dy);
    if (l < 0.001f)
        return;
    float nx = -dy / l, ny = dx / l;
    ra = S(ra);
    rb = S(rb);
    ImVec2 q[4] = { ImVec2(a.x + nx * ra, a.y + ny * ra), ImVec2(b.x + nx * rb, b.y + ny * rb),
                    ImVec2(b.x - nx * rb, b.y - ny * rb), ImVec2(a.x - nx * ra, a.y - ny * ra) };
    Poly(q, 4, col);
    DL->AddCircleFilled(a, ra, col, 24);
    DL->AddCircleFilled(b, rb, col, 24);
}

// ------------------------------------------------------------------ logo + icons (vector, no textures)
void Logo(float cx, float cy, float h, float a)
{
    const float w = h * 0.90f, x0 = cx - w * 0.5f, y0 = cy - h * 0.5f;
    static const float A[] = { 0.00f, 0.06f, 0.37f, 0.35f, 0.37f, 0.60f, 0.52f, 0.72f, 0.52f, 1.00f, 0.00f, 0.60f };
    static const float B[] = { 1.00f, 0.02f, 1.00f, 0.28f, 0.63f, 0.50f, 0.63f, 0.33f };
    static const float D[] = { 1.00f, 0.40f, 1.00f, 0.62f, 0.58f, 0.96f, 0.58f, 0.66f };
    const float* shapes[3] = { A, B, D };
    const int counts[3] = { 6, 4, 4 };
    const ImU32 cols[3] = { T(cText, a), T(cText, a), C(Mix(G.c[cText], G.c[cDim], 0.65f), a) };
    for (int s = 0; s < 3; s++)
    {
        ImVec2 pts[8];
        for (int i = 0; i < counts[s]; i++)
            pts[i] = P(x0 + shapes[s][i * 2] * w, y0 + shapes[s][i * 2 + 1] * h);
        Poly(pts, counts[s], cols[s]);
    }
}

enum { icEye, icAim, icFolder, icLeaf, icSliders, icBug, icSort, icSearch, icGear, icList, icUser, icCompass, icChart, icTimer };

void Icon(int id, float cx, float cy, ImU32 c)
{
    const float t = 1.7f;
    switch (id)
    {
    case icEye:
        Arc(cx, cy + 9, 17, Rad(218), Rad(322), c, t);
        Circ(cx, cy + 2, 4.8f, c, t);
        break;
    case icAim:
        Arc(cx - 1, cy + 1, 11, Rad(-5), Rad(275), c, t);
        Circ(cx - 1, cy + 1, 5.5f, c, t);
        Dot(cx - 1, cy + 1, 1.8f, c);
        Line(cx + 6, cy - 9, cx + 13, cy - 9, c, 1.5f);
        Line(cx + 9.5f, cy - 12.5f, cx + 9.5f, cy - 5.5f, c, 1.5f);
        break;
    case icFolder:
        DL->PathLineTo(P(cx - 12, cy + 7));
        DL->PathLineTo(P(cx - 12, cy - 8));
        DL->PathLineTo(P(cx - 9, cy - 11));
        DL->PathLineTo(P(cx - 3, cy - 11));
        DL->PathLineTo(P(cx, cy - 7));
        DL->PathLineTo(P(cx + 9, cy - 7));
        DL->PathLineTo(P(cx + 12, cy - 4));
        DL->PathLineTo(P(cx + 12, cy + 7));
        DL->PathLineTo(P(cx + 9, cy + 10));
        DL->PathLineTo(P(cx - 9, cy + 10));
        DL->PathStroke(c, ImDrawFlags_Closed, S(t));
        Line(cx - 5, cy + 2, cx + 5, cy + 2, c, t);
        break;
    case icLeaf:
        DL->PathLineTo(P(cx - 9, cy + 8));
        DL->PathBezierCubicCurveTo(P(cx - 13, cy - 6), P(cx, cy - 12), P(cx + 12, cy - 10), 16);
        DL->PathBezierCubicCurveTo(P(cx + 12, cy + 2), P(cx + 4, cy + 12), P(cx - 9, cy + 8), 16);
        DL->PathStroke(c, ImDrawFlags_Closed, S(t));
        Line(cx - 13, cy + 12, cx + 3, cy - 3, c, t);
        break;
    case icSliders:
        Line(cx - 12, cy - 6, cx + 0.5f, cy - 6, c, t);
        Circ(cx + 4, cy - 6, 3.5f, c, t);
        Line(cx + 7.5f, cy - 6, cx + 12, cy - 6, c, t);
        Line(cx - 12, cy + 6, cx - 7.5f, cy + 6, c, t);
        Circ(cx - 4, cy + 6, 3.5f, c, t);
        Line(cx - 0.5f, cy + 6, cx + 12, cy + 6, c, t);
        break;
    case icBug:
        DL->AddRect(P(cx - 6, cy - 4), P(cx + 6, cy + 11), c, S(6), ImDrawFlags_None, S(t));
        Arc(cx, cy - 4, 4.5f, Rad(180), Rad(360), c, t);
        Line(cx, cy + 1, cx, cy + 11, c, t);
        for (int s = -1; s <= 1; s += 2)
        {
            Line(cx + s * 6, cy + 0.5f, cx + s * 12, cy - 2.5f, c, t);
            Line(cx + s * 6, cy + 4.5f, cx + s * 12.5f, cy + 4.5f, c, t);
            Line(cx + s * 6, cy + 8, cx + s * 12, cy + 11.5f, c, t);
            Line(cx + s * 2.5f, cy - 8, cx + s * 5.5f, cy - 12, c, t);
        }
        break;
    case icSort:
        Line(cx - 5, cy - 6, cx - 5, cy + 6, c, 1.5f);
        Line(cx - 8.5f, cy + 2.5f, cx - 5, cy + 6, c, 1.5f);
        Line(cx - 1.5f, cy + 2.5f, cx - 5, cy + 6, c, 1.5f);
        Line(cx, cy - 5, cx + 8, cy - 5, c, 1.5f);
        Line(cx + 1, cy, cx + 8, cy, c, 1.5f);
        Line(cx + 3.5f, cy + 5, cx + 8, cy + 5, c, 1.5f);
        break;
    case icSearch:
        Circ(cx - 1, cy - 1, 6.5f, c, 1.6f);
        Line(cx + 4, cy + 4, cx + 8, cy + 8, c, 1.6f);
        break;
    case icGear:
        DL->AddCircle(P(cx, cy), S(4.6f), c, 24, S(3.6f));
        for (int i = 0; i < 8; i++)
        {
            float a = i * PI / 4.0f + PI / 8.0f, cs = cosf(a), sn = sinf(a);
            DL->AddLine(P(cx + cs * 6.0f, cy + sn * 6.0f), P(cx + cs * 9.2f, cy + sn * 9.2f), c, S(3.4f));
        }
        break;
    case icList:
        for (int i = -1; i <= 1; i++)
        {
            Dot(cx - 6, cy + i * 5.0f, 1.1f, c);
            Line(cx - 2.5f, cy + i * 5.0f, cx + 7, cy + i * 5.0f, c, 1.5f);
        }
        break;
    case icUser:
        Circ(cx, cy, 8.5f, c, 1.4f);
        Circ(cx, cy - 2.2f, 2.6f, c, 1.4f);
        Arc(cx, cy + 7.5f, 5.2f, Rad(205), Rad(335), c, 1.4f);
        break;
    case icCompass:
        Circ(cx, cy, 8.5f, c, 1.4f);
        DL->PathLineTo(P(cx + 3.6f, cy - 3.6f));
        DL->PathLineTo(P(cx + 1.3f, cy + 1.3f));
        DL->PathLineTo(P(cx - 3.6f, cy + 3.6f));
        DL->PathLineTo(P(cx - 1.3f, cy - 1.3f));
        DL->PathStroke(c, ImDrawFlags_Closed, S(1.3f));
        break;
    case icChart:
        Circ(cx, cy, 8.5f, c, 1.4f);
        Line(cx - 3, cy + 3.5f, cx - 3, cy + 0.5f, c, 1.5f);
        Line(cx, cy + 3.5f, cx, cy - 3.5f, c, 1.5f);
        Line(cx + 3, cy + 3.5f, cx + 3, cy - 1, c, 1.5f);
        break;
    case icTimer:
        Arc(cx, cy, 8.5f, Rad(-75), Rad(215), c, 1.4f);
        Line(cx, cy, cx, cy - 4.5f, c, 1.4f);
        Line(cx, cy, cx + 3, cy + 2, c, 1.4f);
        Line(cx - 6.5f, cy - 8, cx - 3, cy - 9.5f, c, 1.4f);
        break;
    }
}

// ------------------------------------------------------------------ widgets
void Toggle(float x, float cy, float anim, float a)
{
    Box(x, cy - 14, x + 43, cy + 14, C(Mix(G.c[cOff], G.accent, anim), a), 12);
    const float kx = x + 14.5f + 14.0f * anim;
    DL->AddCircleFilled(P(kx, cy), S(10.0f), C(Mix(G.c[cOffKnob], G.c[cKnob], anim), a), 32);
    if (anim > 0.02f)
    {
        DL->PathLineTo(P(kx - 4.0f, cy + 0.3f));
        DL->PathLineTo(P(kx - 1.2f, cy + 3.1f));
        DL->PathLineTo(P(kx + 4.2f, cy - 2.8f));
        DL->PathStroke(T(cText, a * anim), ImDrawFlags_None, S(1.7f));
    }
}

void Row(float x0, float x1, float cy, const Item& it, float a)
{
    Txt(x0 + 15, cy, it.label, C(Mix(G.c[cDim], G.c[cText], it.anim), a));
    Toggle(x1 - 58, cy, it.anim, a);
}

void ResetContent(float delay)
{
    G.contentT = -delay;
    G.scroll = 0.0f;
    G.scrollVel = 0.0f;
}

void OpenMenu()
{
    G.open = true;
    G.introT = 0.0f;
    G.tabsT = -0.12f;
    ResetContent(0.22f);
}

// ------------------------------------------------------------------ background (stand-in for the game)
void DrawBackground(float W, float H)
{
    G.alpha = 1.0f;
    const ImU32 top = T(cBgTop), bot = T(cBgBot);
    DL->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(W, H), top, top, bot, bot);
    DL->AddCircleFilled(ImVec2(W * 0.82f, H * 0.2f), H * 0.55f, C(G.accent, 0.035f), 64);
    DL->AddCircleFilled(ImVec2(W * 0.15f, H * 0.9f), H * 0.45f, C(G.accent, 0.03f), 64);
    unsigned seed = 20261221u;
    for (int i = 0; i < 80; i++)
    {
        seed = seed * 1664525u + 1013904223u; float x = ((seed >> 8) & 0xFFFF) / 65535.0f * W;
        seed = seed * 1664525u + 1013904223u; float y = ((seed >> 8) & 0xFFFF) / 65535.0f * H;
        seed = seed * 1664525u + 1013904223u; float ph = ((seed >> 8) & 0xFFFF) / 65535.0f * 6.28f;
        float tw = 0.3f + 0.7f * (0.5f + 0.5f * sinf(G.time * 1.4f + ph));
        float r = (0.8f + ((seed >> 26) & 3) * 0.35f) * G.base;
        DL->AddCircleFilled(ImVec2(x, y), r, C(Hex(0xFFFFFF), 0.55f * tw), 8);
    }
}

// ------------------------------------------------------------------ info bar (second screenshot)
void DrawHud(float W, float a)
{
    if (a <= 0.002f)
        return;
    ImGuiIO& io = ImGui::GetIO();
    G.sc = G.base;
    G.ox = floorf(W * 0.5f - 217.5f * G.sc);
    G.oy = floorf((20.0f - (1.0f - a) * 26.0f) * G.sc);
    G.alpha = a;

    Box(0, 0, 435, 60, T(cHud), 18);
    const ImU32 tx = T(cText), dm = T(cDim), ic = T(cText, 0.85f), sep = T(cDim, 0.45f);

    Icon(icUser, 28, 30, ic);
    Txt(50, 30, "--", tx, 15.5f);
    Line(82, 23, 82, 37, sep, 1.0f);
    Icon(icCompass, 108, 30, ic);
    Txt(128, 30, "--", tx, 15.5f);
    Txt(128 + TxtW("--", 15.5f) + 1.5f, 32, "ms", dm, 11.0f);

    Logo(197, 30, 30, 1.0f);

    char buf[16];
    Icon(icChart, 238, 30, ic);
    snprintf(buf, sizeof(buf), "%d", (int)(io.Framerate + 0.5f));
    Txt(260, 30, buf, tx, 15.5f);
    Txt(260 + TxtW(buf, 15.5f) + 5.0f, 32, "fps", dm, 11.0f);
    Line(326, 23, 326, 37, sep, 1.0f);
    Icon(icTimer, 352, 30, ic);
    time_t now = time(nullptr);
    struct tm tmv;
    localtime_r(&now, &tmv);
    snprintf(buf, sizeof(buf), "%02d:%02d", tmv.tm_hour, tmv.tm_min);
    Txt(374, 30, buf, tx, 15.5f);

    if (!G.open && G.openAnim < 0.2f && RawTap(P(-10, -10), P(445, 75)))
        OpenMenu();
}

// ------------------------------------------------------------------ left list + fat scrollbar
void DrawList(Tab& tab)
{
    ImGuiIO& io = ImGui::GetIO();
    const float x0 = 136, x1 = 505, top = 182, bot = 650, rowH = 58.2f;
    const float ty0 = 153, ty1 = 640, tx0 = 522, tx1 = 552;
    const int n = (int)tab.items.size();
    const float viewH = bot - top, contentH = n * rowH;
    const float maxScroll = contentH > viewH ? contentH - viewH : 0.0f;
    const float trackH = ty1 - ty0;
    float grabH = maxScroll > 0.0f ? trackH * viewH / contentH : trackH;
    if (grabH < 48.0f)
        grabH = 48.0f;

    const bool can = G.interactive && G.layer == 0;
    if (can && io.MouseClicked[0])
    {
        if (In(io.MousePos, P(x0, top), P(x1, bot)))
            G.dragList = true;
        else if (In(io.MousePos, P(tx0 - 12, ty0), P(tx1 + 12, ty1)))
            G.dragBar = true;
    }
    if (!io.MouseDown[0] || !can)
        G.dragList = G.dragBar = false;

    if (G.dragList && !io.MouseClicked[0])
    {
        float d = -io.MouseDelta.y / G.sc;
        G.scroll += d;
        if (G.dt > 0.0f)
            G.scrollVel = G.scrollVel * 0.5f + (d / G.dt) * 0.5f;
    }
    else if (G.dragBar && !io.MouseClicked[0])
    {
        if (maxScroll > 0.0f && trackH > grabH)
            G.scroll += io.MouseDelta.y / G.sc * maxScroll / (trackH - grabH);
        G.scrollVel = 0.0f;
    }
    else if (!io.MouseDown[0])
    {
        G.scroll += G.scrollVel * G.dt;                     // inertia after the finger is lifted
        G.scrollVel *= expf(-4.5f * G.dt);
        if (fabsf(G.scrollVel) < 2.0f)
            G.scrollVel = 0.0f;
    }
    if (G.scroll < 0.0f) { G.scroll = 0.0f; G.scrollVel = 0.0f; }
    if (G.scroll > maxScroll) { G.scroll = maxScroll; G.scrollVel = 0.0f; }

    const float ca = F(G.contentT, 0.0f);
    Box(x0, top, x1, bot, T(cCard, ca), 12);
    DL->PushClipRect(P(x0, top), P(x1, bot), true);
    int k = 0;
    for (int i = 0; i < n; i++)
    {
        const float y = top + i * rowH - G.scroll;
        if (y + rowH < top || y > bot)
            continue;
        const float a = F(G.contentT, 0.04f + 0.035f * k++);
        if (i > 0)
            DL->AddLine(P(x0, y), P(x1, y), T(cLine, a), 1.0f);
        Row(x0, x1, y + rowH * 0.5f + (1.0f - a) * 12.0f, tab.items[i], a);
        const float ya = y > top ? y : top, yb = (y + rowH) < bot ? (y + rowH) : bot;
        if (Tap(P(x0, ya), P(x1, yb)))
            tab.items[i].on = !tab.items[i].on;
    }
    DL->PopClipRect();

    const float sa = F(G.introT, 0.30f);
    Box(tx0, ty0, tx1, ty1, T(cCard, sa), 10);
    const float gy = ty0 + (maxScroll > 0.0f ? (trackH - grabH) * G.scroll / maxScroll : 0.0f);
    Box(tx0, gy, tx1, gy + grabH, Acc(sa * (G.dragBar ? 0.85f : 1.0f)), 10);
}

// Right column for the sections that have no preview.
void DrawSecond(Tab& tab)
{
    if (!tab.group2 || tab.items2.empty())
        return;
    const float x0 = 568, x1 = 1050, top = 182, rowH = 58.2f;
    const int n = (int)tab.items2.size();
    float a = F(G.contentT, 0.06f);
    Txt(569, 164 + (1.0f - a) * 8.0f, tab.group2, T(cText, a));
    Box(x0, top, x1, top + n * rowH, T(cCard, a), 12);
    for (int i = 0; i < n; i++)
    {
        const float y = top + i * rowH;
        a = F(G.contentT, 0.10f + 0.035f * i);
        if (i > 0)
            DL->AddLine(P(x0, y), P(x1, y), T(cLine, a), 1.0f);
        Row(x0, x1, y + rowH * 0.5f + (1.0f - a) * 12.0f, tab.items2[i], a);
        if (Tap(P(x0, y), P(x1, y + rowH)))
            tab.items2[i].on = !tab.items2[i].on;
    }
}

// ------------------------------------------------------------------ ESP preview (vector mannequin, reacts to the toggles)
void DrawRifle(float cx, float cy, float a)
{
    const float ang = Rad(-45), cs = cosf(ang), sn = sinf(ang);
    const ImU32 metal = C(Hex(0x666A72), a), wood = C(Hex(0xB57A45), a);
    struct Part { float p[8]; bool isWood; };
    static const Part parts[] = {
        { { -21, -2.0f, -9, -2.6f, -9, 2.6f, -21, 5.0f }, true },       // stock
        { { -9, -3.0f, 6, -3.0f, 6, 3.0f, -9, 3.0f }, false },          // receiver
        { { 6, -2.6f, 15, -2.4f, 15, 2.0f, 6, 2.6f }, true },           // handguard
        { { 15, -1.1f, 24, -1.1f, 24, 0.8f, 15, 0.8f }, false },        // barrel
        { { 20, -3.4f, 21.6f, -3.4f, 21.6f, -1.0f, 20, -1.0f }, false },// front sight
        { { -1, 3.0f, 4, 3.0f, 8.5f, 12.0f, 3.5f, 13.0f }, false },     // magazine
        { { -8, 3.0f, -5, 3.0f, -7, 9.5f, -10, 9.5f }, true },          // grip
    };
    for (const Part& pt : parts)
    {
        ImVec2 q[4];
        for (int i = 0; i < 4; i++)
        {
            const float lx = pt.p[i * 2], ly = pt.p[i * 2 + 1];
            q[i] = P(cx + lx * cs - ly * sn, cy + lx * sn + ly * cs);
        }
        Poly(q, 4, pt.isWood ? wood : metal);
    }
}

void DrawFigure(float a)
{
    const float cx = 777;
    const ImU32 skin = C(Hex(0xC9A48E), a), skinD = C(Hex(0xB48F7A), a), cloth = C(Hex(0x6F6A62), a);
    DL->AddEllipseFilled(P(cx, 579), ImVec2(S(48), S(6)), C(Hex(0x000000), 0.28f * a));
    for (int s = -1; s <= 1; s += 2)
    {
        Limb(cx + s * 13, 392, cx + s * 16, 478, 13.0f, 9.0f, skinD);       // thigh
        Limb(cx + s * 16, 478, cx + s * 19, 560, 9.0f, 5.5f, skinD);        // calf
        Limb(cx + s * 19, 566, cx + s * 23, 574, 6.0f, 4.5f, skinD);        // foot
        Limb(cx + s * 38, 297, cx + s * 55, 345, 8.5f, 6.5f, skinD);        // upper arm
        Limb(cx + s * 55, 345, cx + s * 68, 388, 6.5f, 5.0f, skinD);        // forearm
        Limb(cx + s * 68, 388, cx + s * 71, 398, 5.0f, 4.0f, skinD);        // hand
    }
    static const float torso[] = { 740, 286, 814, 286, 820, 298, 800, 352, 803, 382, 751, 382, 754, 352, 734, 298 };
    PolyD(torso, 8, skin);
    static const float shorts[] = { 751, 362, 803, 362, 807, 410, 782, 412, 777, 400, 772, 412, 747, 410 };
    PolyD(shorts, 7, cloth);
    Limb(cx, 262, cx, 284, 7.0f, 8.5f, skin);                                // neck
    DL->AddEllipseFilled(P(cx, 246), ImVec2(S(15.5f), S(20.5f)), skin);      // head
}

void DrawPreview()
{
    std::vector<Item>& it = g_sec[0].tabs[0].items;
    const float en = it[0].anim;
    const ImVec4 white = Hex(0xFFFFFF);

    float a = F(G.contentT, 0.05f);
    Txt(568, 161 + (1.0f - a) * 8.0f, "ESP Preview", T(cText, a));

    a = F(G.contentT, 0.10f);
    Box(897, 154, 987, 188, T(cField, a), 17);
    Icon(icList, 915, 171, T(cText, a));
    Txt(930, 171, "Items", T(cText, a));
    if (Tap(P(888, 146), P(996, 196)))
        G.showItems = !G.showItems;
    G.itemsAnim = Approach(G.itemsAnim, G.showItems ? 1.0f : 0.0f, 14.0f, G.dt);

    a = F(G.contentT, 0.16f);
    const float saveOy = G.oy;
    G.oy += S((1.0f - a) * 16.0f);
    DrawFigure(a);
    G.oy = saveOy;

    // overlays, each one fades in after the body
    float e = F(G.contentT, 0.34f) * en;
    if (it[1].anim > 0.01f)
        DL->AddRect(P(703, 220), P(851, 581), C(white, e * it[1].anim), 0.0f, ImDrawFlags_None, S(1.5f));
    if (it[8].anim > 0.01f)
    {
        Box(694, 220, 698, 581, C(Hex(0x000000), 0.55f * e * it[8].anim), 2);
        Box(694, 290, 698, 581, C(Hex(0x6BE38A), e * it[8].anim), 2);
    }
    if (it[5].anim > 0.01f)
        Line(777, 581, 777, 648, C(white, e * it[5].anim), 1.5f);
    if (it[3].anim > 0.01f)
    {
        const ImU32 w = C(white, e * it[3].anim);
        Line(777, 264, 777, 372, w, 2.0f);
        for (int s = -1; s <= 1; s += 2)
        {
            Line(777, 282, 777 + s * 35, 298, w, 2.0f);
            Line(777 + s * 35, 298, 777 + s * 54, 345, w, 2.0f);
            Line(777 + s * 54, 345, 777 + s * 68, 390, w, 2.0f);
            Line(777, 372, 777 + s * 19, 381, w, 2.0f);
            Line(777 + s * 19, 381, 777 + s * 17, 478, w, 2.0f);
            Line(777 + s * 17, 478, 777 + s * 20, 572, w, 2.0f);
        }
    }
    if (it[12].anim > 0.01f)
    {
        Dot(777, 260, 4.2f, C(white, e * it[12].anim));
        Dot(777, 260, 1.9f, C(Hex(0x1C1F26), e * it[12].anim));
    }

    e = F(G.contentT, 0.42f) * en;
    const float w1 = TxtW("Player ", 11.0f), w2 = TxtW("[28m]", 11.0f), tx = 777 - (w1 + w2) * 0.5f;
    Txt(tx, 194, "Player", T(cText, e * it[6].anim), 11.0f);
    Txt(tx + w1, 194, "[28m]", T(cText, e * it[7].anim), 11.0f);

    e = F(G.contentT, 0.50f) * en * it[9].anim * G.itemsAnim;
    if (e > 0.01f)
    {
        Txt(638, 246, "Automatic Rifle", T(cText, e), 10.0f, 0.5f);
        DrawRifle(658, 277, e);
    }
}

// ------------------------------------------------------------------ palette popup (opened by the gear)
void DrawPalette()
{
    ImGuiIO& io = ImGui::GetIO();
    const float e = EaseOut(G.palAnim);
    const float x0 = 742, y0 = 90, w = 308, h = 246;
    const float saveOy = G.oy, saveAlpha = G.alpha;
    G.oy -= S((1.0f - e) * 12.0f);
    G.alpha *= e;

    for (int k = 1; k <= 4; k++)
        Box(x0 - k * 3, y0 - k * 3 + 5, x0 + w + k * 3, y0 + h + k * 3 + 5, C(Hex(0x000000), 0.07f), 18 + k * 3.0f);
    ImVec4 bg = G.c[cSidebar];
    bg.w = 1.0f;
    Box(x0, y0, x0 + w, y0 + h, C(bg), 18);
    DL->AddRect(P(x0, y0), P(x0 + w, y0 + h), T(cLine, 2.0f), S(18), ImDrawFlags_None, 1.0f);

    Txt(x0 + 18, y0 + 27, "Palette", T(cText));
    Txt(x0 + 18, y0 + 56, "Theme", T(cDim), 11.0f);
    for (int i = 0; i < kThemeCount; i++)
    {
        const float a = F(G.palAnim * 0.5f, 0.03f * i);
        const float bx = x0 + 18 + (i % 2) * 142.0f, by = y0 + 70 + (i / 2) * 52.0f;
        const bool sel = (i == G.theme);
        Box(bx, by, bx + 130, by + 42, T(sel ? cActive : cCard, a), 12);
        if (sel)
            DL->AddRect(P(bx, by), P(bx + 130, by + 42), Acc(a), S(12), ImDrawFlags_None, S(1.5f));
        ImVec4 pc = kThemes[i].c[cWindow];
        pc.w = 1.0f;
        Dot(bx + 21, by + 21, 9.0f, C(pc, a));
        Circ(bx + 21, by + 21, 9.0f, T(cDim, 0.7f * a), 1.2f);
        Txt(bx + 40, by + 21, kThemes[i].name, T(sel ? cText : cDim, a));
        if (Tap(P(bx, by), P(bx + 130, by + 42), 1))
            G.theme = i;
    }
    Txt(x0 + 18, y0 + 186, "Accent", T(cDim), 11.0f);
    for (int i = 0; i < kAccentCount; i++)
    {
        const float a = F(G.palAnim * 0.5f, 0.10f + 0.02f * i);
        const float cx = x0 + 32 + i * 40.6f, cy = y0 + 214;
        Dot(cx, cy, 11.0f, C(kAccents[i], a));
        if (i == G.accentIdx)
            Circ(cx, cy, 15.0f, C(kAccents[i], a), 1.6f);
        if (Tap(P(cx - 19, cy - 19), P(cx + 19, cy + 19), 1))
            G.accentIdx = i;
    }

    // a tap anywhere outside closes the popup
    if (G.layer == 1 && io.MouseReleased[0] && !In(io.MouseClickedPos[0], P(x0, y0), P(x0 + w, y0 + h)))
        G.palette = false;

    G.oy = saveOy;
    G.alpha = saveAlpha;
}

// ------------------------------------------------------------------ main window (first screenshot)
void DrawMenu(float W, float H)
{
    const float e = EaseOut(G.openAnim);
    G.sc = G.base * (0.93f + 0.07f * e);
    G.ox = W * 0.5f - 540.0f * G.sc;
    G.oy = H * 0.5f - 348.5f * G.sc;
    if (G.openAnim >= 1.0f)
    {
        G.ox = floorf(G.ox);
        G.oy = floorf(G.oy);
    }
    G.alpha = G.open ? e : G.openAnim;

    Box(8, 18, 1064, 678, T(cWindow), 26);
    DL->AddRect(P(8, 18), P(1064, 678), T(cLine), S(26), ImDrawFlags_None, 1.0f);

    // --- sidebar
    float a = F(G.introT, 0.0f);
    Box(22, 32, 120, 664, T(cSidebar, a), 20);
    a = F(G.introT, 0.06f);
    Logo(71, 82 + (1.0f - a) * 12.0f, 56, a);
    a = F(G.introT, 0.10f);
    Line(56, 129, 86, 129, T(cDim, 0.35f * a), 1.5f);

    const float step = 79.6f;
    G.secY = Approach(G.secY, 189.0f + step * G.section, 16.0f, G.dt);
    a = F(G.introT, 0.14f);
    Box(42, G.secY - 29, 100, G.secY + 29, T(cActive, a), 14);
    for (int i = 0; i < 6; i++)
    {
        const float cy = 189.0f + step * i;
        a = F(G.introT, 0.12f + 0.045f * i);
        const float sel = 1.0f - Clamp01(fabsf(G.secY - cy) / step);
        Icon(i, 71, cy + (1.0f - a) * 14.0f, C(Mix(G.c[cDim], G.c[cText], sel), a));
        if (Tap(P(26, cy - 39), P(116, cy + 39)) && i != G.section)
        {
            G.section = i;
            G.tabsT = 0.0f;
            G.tabX = -1.0f;
            ResetContent(0.08f);
        }
    }

    // --- top bar
    a = F(G.introT, 0.10f);
    float dy = -(1.0f - a) * 12.0f;
    Icon(icSort, 157, 54 + dy, T(cDim, a));
    a = F(G.introT, 0.14f);
    dy = -(1.0f - a) * 12.0f;
    Box(196, 32 + dy, 550, 80 + dy, T(cField, a), 14);
    Icon(icSearch, 218, 55 + dy, T(cDim, a));
    Txt(243, 55 + dy, "Search element", T(cDim, a));
    a = F(G.introT, 0.18f);
    dy = -(1.0f - a) * 12.0f;
    Icon(icGear, 923, 54 + dy, C(Mix(Mix(G.c[cDim], G.c[cText], 0.35f), G.accent, EaseOut(G.palAnim)), a));
    if (Tap(P(896, 28), P(950, 82)))
        G.palette = true;
    a = F(G.introT, 0.22f);
    dy = -(1.0f - a) * 12.0f;
    Box(960, 32 + dy, 1050, 80 + dy, T(cField, a), 14);
    Txt(1005, 55 + dy, "Close", T(cText, a), 15.0f, 0.5f);
    if (Tap(P(954, 26), P(1056, 86)))
    {
        G.open = false;
        G.palette = false;
    }

    // --- tabs
    Section& sec = g_sec[G.section];
    float x = 163.0f, activeC = x;
    int tapped = -1;
    for (int i = 0; i < (int)sec.tabs.size(); i++)
    {
        const char* name = sec.tabs[i].name;
        const float w = TxtW(name), c = x + w * 0.5f;
        if (i == sec.tab)
            activeC = c;
        a = F(G.tabsT, 0.05f * i);
        const float sel = G.tabX < 0.0f ? (i == sec.tab ? 1.0f : 0.0f) : 1.0f - Clamp01(fabsf(G.tabX - c) / 70.0f);
        Txt(c, 115 + (1.0f - a) * 10.0f, name, C(Mix(G.c[cDim], G.c[cText], sel), a), 15.0f, 0.5f);
        if (Tap(P(x - 28, 90), P(x + w + 28, 142)))
            tapped = i;
        x += w + 62.0f;
    }
    G.tabX = G.tabX < 0.0f ? activeC : Approach(G.tabX, activeC, 18.0f, G.dt);
    a = F(G.tabsT, 0.10f);
    Box(G.tabX - 4.5f, 128.5f, G.tabX + 4.5f, 131.5f, Acc(a), 1.5f);
    if (tapped >= 0 && tapped != sec.tab)
    {
        sec.tab = tapped;
        ResetContent(0.0f);
    }

    // --- content
    Tab& tab = sec.tabs[sec.tab];
    a = F(G.contentT, 0.0f);
    Txt(137, 164 + (1.0f - a) * 8.0f, tab.group, T(cText, a));
    DrawList(tab);
    if (G.section == 0)
        DrawPreview();
    else
        DrawSecond(tab);
}

void DrawRipple()
{
    const float dur = 0.5f;
    if (G.rippleT >= dur)
        return;
    const float t = G.rippleT / dur;
    G.alpha = 1.0f;
    DL->AddCircle(G.ripplePos, G.base * (16.0f + 70.0f * EaseOut(t)), T(cText, 0.10f * (1.0f - t)), 48, G.base * 1.5f);
}

} // namespace

// ====================================================================== public API
void Menu::Init(float displayW, float displayH, const void* fontData, int fontDataSize)
{
    BuildData();
    ImGuiIO& io = ImGui::GetIO();
    float base = displayW / 1080.0f < displayH / 697.0f ? displayW / 1080.0f : displayH / 697.0f;
    if (base < 0.25f)
        base = 1.0f;

    G.font = G.fontS = nullptr;
    if (fontData && fontDataSize > 0)
    {
        ImFontConfig cfg;
        cfg.FontDataOwnedByAtlas = false;
        cfg.OversampleH = 2;
        cfg.OversampleV = 2;
        G.font = io.Fonts->AddFontFromMemoryTTF((void*)fontData, fontDataSize, floorf(15.0f * base + 0.5f), &cfg);
        G.fontS = io.Fonts->AddFontFromMemoryTTF((void*)fontData, fontDataSize, floorf(11.0f * base + 0.5f), &cfg);
    }
    if (!G.font)
    {
        ImFontConfig cfg;
        cfg.SizePixels = floorf(13.0f * base + 0.5f);
        G.font = G.fontS = io.Fonts->AddFontDefault(&cfg);
    }

    G.openAnim = 0.0f;                  // replay the intro whenever the surface is (re)created
    G.palette = false;
    G.palAnim = 0.0f;
    if (G.open)
        OpenMenu();
}

void Menu::Draw()
{
    BuildData();
    ImGuiIO& io = ImGui::GetIO();
    const float W = io.DisplaySize.x, H = io.DisplaySize.y;
    if (W <= 0.0f || H <= 0.0f)
        return;
    float dt = io.DeltaTime;
    if (dt > 0.05f)
        dt = 0.05f;
    G.dt = dt;
    G.time += dt;
    G.base = W / 1080.0f < H / 697.0f ? W / 1080.0f : H / 697.0f;
    DL = ImGui::GetBackgroundDrawList();

    // smooth theme / accent cross-fade
    const float k = G.colorsInit ? 1.0f - expf(-10.0f * dt) : 1.0f;
    for (int i = 0; i < cCount; i++)
        G.c[i] = Mix(G.c[i], kThemes[G.theme].c[i], k);
    G.accent = Mix(G.accent, kAccents[G.accentIdx], k);
    G.colorsInit = true;

    // timelines
    G.openAnim = Clamp01(G.openAnim + (G.open ? dt / 0.30f : -dt / 0.18f));
    if (G.open)
    {
        G.introT += dt;
        G.tabsT += dt;
        G.contentT += dt;
    }
    G.palAnim = Clamp01(G.palAnim + (G.palette ? dt / 0.22f : -dt / 0.15f));
    G.layer = G.palette ? 1 : 0;
    G.interactive = G.open && G.openAnim > 0.6f;
    for (Section& s : g_sec)
        for (Tab& t : s.tabs)
        {
            for (Item& it : t.items)
                it.anim = Approach(it.anim, it.on ? 1.0f : 0.0f, 14.0f, dt);
            for (Item& it : t.items2)
                it.anim = Approach(it.anim, it.on ? 1.0f : 0.0f, 14.0f, dt);
        }
    if (io.MouseClicked[0])
    {
        G.ripplePos = io.MousePos;
        G.rippleT = 0.0f;
    }
    G.rippleT += dt;

    DrawBackground(W, H);
    DrawHud(W, 1.0f - EaseOut(G.openAnim));
    if (G.openAnim > 0.001f)
    {
        DrawMenu(W, H);
        if (G.palAnim > 0.001f)
            DrawPalette();
    }
    DrawRipple();
}
