// Desenho do painel de selecao de duplas (o HUD da luta e nativo, em hud_native.cpp): transforma um Frame em triangulos. Nao conhece o jogo nem a placa de video.
// Medidas em pixels de uma tela 1920x1080; Pen converte para a tela real.
#include "ui.h"
#include "support.h"
#include <cmath>
#include <cstring>
#include <cwchar>

namespace ui {
namespace {
constexpr uint32_t rgb(int r, int g, int b) { return static_cast<uint32_t>(r | g << 8 | b << 16) | 0xFF000000u; }
constexpr uint32_t kInk = rgb(14, 13, 13), kPlate = rgb(27, 25, 25), kLine = rgb(74, 68, 64), kBone = rgb(236, 229, 214), kAsh = rgb(166, 157, 145);
constexpr uint32_t kGold = rgb(233, 184, 76), kBlood = rgb(150, 28, 24), kWhite = rgb(255, 255, 255), kLow = rgb(214, 62, 40);
constexpr uint32_t kTeam[2] = { rgb(224, 98, 44), rgb(78, 166, 206) };             // brasa e gelo
uint32_t Fade(uint32_t c, float a) { a = a < 0 ? 0 : a > 1 ? 1 : a; return (c & 0xFFFFFF) | static_cast<uint32_t>((c >> 24) * a + .5f) << 24; }
uint32_t Mix(uint32_t a, uint32_t b, float t) {
    uint32_t o = 0;
    for (int i = 0; i < 32; i += 8) { const float x = float(a >> i & 255), y = float(b >> i & 255); o |= static_cast<uint32_t>(x + (y - x) * t + .5f) << i; }
    return o;
}
struct P { float x, y; };

struct Pen {
    Canvas& c; float s, ox, oy, a; bool mirror;                                    // a = opacidade; mirror = lado do P2
    P at(float x, float y) const { return { ox + (mirror ? 1920.f - x : x) * s, oy + y * s }; }
    void vtx(P p, float u, float v, uint32_t col) { c.v[c.n++] = { p.x * 2.f / c.w - 1.f, 1.f - p.y * 2.f / c.h, u, v, col }; }
    void tri(P p, P q, P r, uint32_t a0, uint32_t b0, uint32_t c0) {
        if (c.n + 3 > c.cap) return;
        const float w = 1.f / c.atlas->size;                                       // o atlas comeca com um bloco branco
        vtx(p, w, w, a0); vtx(q, w, w, b0); vtx(r, w, w, c0);
    }
    // Poligono convexo com borda suavizada de 1 pixel. top/bottom: degrade vertical.
    void poly(const P* in, int n, uint32_t top, uint32_t bottom, float alpha = 1.f) {
        P p[8], d[8]; float y0 = 1e9f, y1 = -1e9f, area = 0; if (n > 8) return;
        for (int i = 0; i < n; ++i) { p[i] = at(in[i].x, in[i].y); if (p[i].y < y0) y0 = p[i].y; if (p[i].y > y1) y1 = p[i].y; }
        for (int i = 0; i < n; ++i) { const P &u = p[i], &v = p[(i + 1) % n]; area += u.x * v.y - v.x * u.y; }
        const float turn = area > 0 ? 1.f : -1.f;
        for (int i = 0; i < n; ++i) {                                              // normal media em cada vertice
            const P &q = p[(i + n - 1) % n], &u = p[i], &v = p[(i + 1) % n];
            float ax = u.y - q.y, ay = q.x - u.x, bx = v.y - u.y, by = u.x - v.x;
            const float la = std::sqrt(ax * ax + ay * ay) + 1e-6f, lb = std::sqrt(bx * bx + by * by) + 1e-6f;
            ax /= la; ay /= la; bx /= lb; by /= lb;
            float mx = (ax + bx) * .5f, my = (ay + by) * .5f, m = mx * mx + my * my; if (m < .25f) m = .25f;
            d[i] = { mx / m * .5f * turn, my / m * .5f * turn };
        }
        auto col = [&](int i) { return Fade(Mix(top, bottom, y1 > y0 ? (p[i].y - y0) / (y1 - y0) : 0), a * alpha); };
        P in_[8], out[8];
        for (int i = 0; i < n; ++i) { in_[i] = { p[i].x - d[i].x, p[i].y - d[i].y }; out[i] = { p[i].x + d[i].x, p[i].y + d[i].y }; }
        for (int i = 2; i < n; ++i) tri(in_[0], in_[i - 1], in_[i], col(0), col(i - 1), col(i));
        for (int i = 0; i < n; ++i) {
            const int j = (i + 1) % n; const uint32_t u = col(i), v = col(j);
            tri(in_[i], in_[j], out[j], u, v, v & 0xFFFFFF); tri(in_[i], out[j], out[i], u, v & 0xFFFFFF, u & 0xFFFFFF);
        }
    }
    // Faixa inclinada: o topo avanca k pixels em relacao a base.
    void slab(float x, float y, float w, float h, float k, uint32_t top, uint32_t bottom, float alpha = 1.f) {
        const P q[4] = { { x + k, y }, { x + w + k, y }, { x + w, y + h }, { x, y + h } }; poly(q, 4, top, bottom, alpha);
    }
    float width(const wchar_t* t, int f, float track) const {
        const Font& F = c.atlas->font[f]; float w = 0;
        for (; *t; ++t) { const int g = GlyphIndex(*t); w += F.g[g < 0 ? GlyphIndex(L'?') : g].adv + track * s; }
        return w > 0 ? w - track * s : 0;
    }
    // x em medida de referencia; anchor 0 = borda externa do lado do jogador, 1 = interna, .5 = centro. maxw encolhe nomes longos.
    void text(float x, float y, const wchar_t* t, int f, uint32_t col, float anchor = 0, float track = 0, float maxw = 0, float alpha = 1.f) {
        const Font& F = c.atlas->font[f]; const float w = width(t, f, track), lim = maxw * s, z = lim > 0 && w > lim ? lim / w : 1.f;
        P o = at(x, y); o.x -= w * z * (mirror ? 1.f - anchor : anchor);
        const uint32_t k = Fade(col, a * alpha); const float iw = 1.f / c.atlas->size; float px = std::floor(o.x + .5f); const float py = std::floor(o.y + F.ascent + .5f);
        for (; *t; ++t) {
            int i = GlyphIndex(*t); if (i < 0) i = GlyphIndex(L'?');
            const Glyph& g = F.g[i];
            if (g.w && c.n + 6 <= c.cap) {
                const float l = px + g.ox * z, r = l + g.w * z, tp = py - g.oy, b = tp + g.h, u0 = g.x * iw, u1 = (g.x + g.w) * iw, v0 = g.y * iw, v1 = (g.y + g.h) * iw;
                vtx({ l, tp }, u0, v0, k); vtx({ r, tp }, u1, v0, k); vtx({ r, b }, u1, v1, k); vtx({ l, tp }, u0, v0, k); vtx({ r, b }, u1, v1, k); vtx({ l, b }, u0, v1, k);
            }
            px += (g.adv + track * s) * z;
        }
    }
    void arrow(float x, float y, float w, float h, uint32_t col, float alpha = 1.f) {   // w < 0 aponta para o outro lado
        const P q[3] = { { x, y - h / 2 }, { x + w, y }, { x, y + h / 2 } }; poly(q, 3, col, col, alpha);
    }
};
float Ease(float t) { t = t < 0 ? 0 : t > 1 ? 1 : t; return 1.f - (1.f - t) * (1.f - t) * (1.f - t); }
float Toward(float v, float goal, float step) { return v < goal ? (v + step > goal ? goal : v + step) : (v - step < goal ? goal : v - step); }

struct MenuAnim { float open = 0, show = 0; double moveAt = -9; unsigned moves = 0; PanelView last{}; };
MenuAnim gMenu[2]; double gThen;

void KeyCap(Pen& p, float x, float y, const wchar_t* t, uint32_t edge) {            // tecla com o nome dentro
    p.slab(x, y, 24, 24, 0, edge, edge); p.slab(x + 1.5f, y + 1.5f, 21, 21, 0, kInk, kInk); p.text(x + 12, y + 2, t, kSmall, kBone, .5f);
}
void DrawPanel(Pen& p, const PanelView& v, MenuAnim& m, int side, double now, float dt) {
    m.show = Toward(m.show, v.show ? 1.f : 0.f, dt * 6.f); m.open = Toward(m.open, v.show && v.open ? 1.f : 0.f, dt * 6.5f);
    if (v.show) m.last = v;
    if (m.show <= 0) return;
    const PanelView& q = m.last; const float W = 456, x = gCfg.menuX, y = gCfg.menuY, base = p.a;
    if (q.moves != m.moves) { m.moves = q.moves; m.moveAt = now; }
    const uint32_t team = kTeam[q.open ? q.team : side]; const float e = Ease(m.open);
    p.a = base * Ease(m.show);
    // cabecalho: sempre visivel, diz se a partida sera Tag
    p.slab(x, y, W, 50, 10, kPlate, kInk, .93f); p.slab(x, y, 8, 50, 10, team, Mix(team, kInk, .35f));
    p.text(x + 32, y + 6, q.title, kMid, kBone, 0, 1.5f, 270);
    p.text(x + W - 12, y + 12, q.tag, kSmall, team, 1, 2.f, 130);
    if (m.open < 1.f) { const float o = p.a; p.a = o * (1.f - e); p.slab(x, y + 53, W, 34, 0, kInk, kInk, .84f); p.text(x + 20, y + 58, q.hint, kSmall, kAsh, 0, .4f, W - 36); p.a = o; }
    if (m.open <= 0) { p.a = base; return; }
    p.a *= e;
    float yy = y + 53, total = 44; for (int i = 0; i < q.rows; ++i) total += q.row[i].wheel ? 128.f : 58.f;
    p.slab(x, yy, W, total, 0, rgb(22, 20, 20), kInk, .95f);
    const float push = (1.f - Ease(float(now - m.moveAt) / .16f)) * 22.f * q.dir * (p.mirror ? -1.f : 1.f);
    // As setas e o nome ficam na mesma ordem da tela (esquerda/direita) nos dois lados.
    const float flip = p.mirror ? -1.f : 1.f;
    for (int i = 0; i < q.rows; ++i) {
        const Row& r = q.row[i]; const bool on = i == q.focus; const float h = r.wheel ? 128.f : 58.f, mid = yy + h / 2, cx = x + W / 2;
        const float dim = r.on ? 1.f : .35f;
        if (on) { p.slab(x, yy, W, h, 0, Mix(kInk, team, .30f), Mix(kInk, team, .14f)); p.slab(x, yy, 4, h, 0, team, team); }
        p.slab(x + 18, yy + h - 1, W - 36, 1, 0, kLine, kLine, .5f);
        p.text(x + 20, yy + 5, r.label, kSmall, on ? kBone : kAsh, 0, 1.6f, 0, dim);
        p.text(x + W - 20, yy + 5, r.count, kSmall, kAsh, 1, .5f, 0, dim);
        if (r.wheel) {                                                             // lista: anterior, atual, proximo
            p.text(cx, yy + 22, r.prev, kSmall, kAsh, .5f, 1.f, 300, .6f * dim); p.text(cx, yy + 94, r.next, kSmall, kAsh, .5f, 1.f, 300, .6f * dim);
            p.text(cx, mid - 22 + (on ? push * .5f * flip : 0), r.value, kBig, on ? kWhite : kBone, .5f, 1.5f, 340, dim);
        } else p.text(cx + (on ? push : 0), yy + 23, r.value, kMid, on ? kWhite : kBone, .5f, .8f, 340, dim);
        if (on && r.on) { const float ay = r.wheel ? mid : yy + 38; p.arrow(x + 32, ay, -12, 18, team); p.arrow(x + W - 32, ay, 12, 18, team); }
        yy += h;
    }
    // rodape: do lado do P2 a ordem na tela continua confirmar, cancelar
    const float f0 = p.mirror ? x + W - 40 : x + 18, step = p.mirror ? -1.f : 1.f; const wchar_t* t[2] = { L"CONFIRMAR", L"CANCELAR" };
    for (int i = 0; i < 2; ++i) {
        const float kx = f0 + step * i * 170.f; KeyCap(p, kx, yy + 10, i ? L"B" : L"A", i ? kLow : rgb(104, 164, 84));
        p.text(p.mirror ? kx - 8 : kx + 32, yy + 12, t[i], kSmall, kBone, p.mirror ? 1.f : 0.f, 1.2f);
    }
    p.a = base;
}
}

float ScaleFor(int w, int h) { const float a = w / 1920.f, b = h / 1080.f; return a < b ? a : b; }   // area 16:9 centralizada

void Paint(Canvas& c, const Frame& f, double now) {
    float dt = float(now - gThen); gThen = now; if (dt < 0 || dt > .1f) dt = .1f;
    const float s = ScaleFor(c.w, c.h), ox = (c.w - 1920.f * s) / 2, oy = (c.h - 1080.f * s) / 2;
    for (int i = 0; i < 2; ++i) {
        Pen p{ c, s, ox, oy, 1.f, i == 1 };
        DrawPanel(p, f.panel[i], gMenu[i], i, now, dt);
    }
}
}
