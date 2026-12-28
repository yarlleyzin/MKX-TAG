// Direct3D 11 e fonte. Uma textura, um estado, um buffer e uma chamada de desenho por quadro.
#include "perf.h"
#include "ui.h"
#include "support.h"
#include "tag.h"
#include <d3d11_1.h>
#include <cmath>
#include <cstring>
#include <cwchar>
#include "ui_vs.inc"
#include "ui_ps.inc"

#ifdef DEVTEST
void DevShot(ID3D11Device*, ID3D11DeviceContext*, ID3D11Texture2D*);
#endif
namespace ui {
// ---------------------------------------------------------------- ponte entre as threads
static SRWLOCK gLock = SRWLOCK_INIT; static Frame gFrame; static volatile LONG gDeadUi, gVisible, gDrew = 1;
void Publish(const Frame& f) { AcquireSRWLockExclusive(&gLock); gFrame = f; ReleaseSRWLockExclusive(&gLock); gVisible = f.panel[0].show || f.panel[1].show; }
bool Visible() { return gVisible || gDrew; }
Frame Latest() { AcquireSRWLockShared(&gLock); Frame f = gFrame; ReleaseSRWLockShared(&gLock); return f; }
bool Dead() { return gDeadUi != 0; }
void Kill(const char* where, unsigned code) { if (!InterlockedExchange(&gDeadUi, 1)) Log("ERRO na interface, %s (%08X): interface desligada; o Tag continua", where, code); }

// ---------------------------------------------------------------- fonte: gerada das fontes do Windows, nada e distribuido
int GlyphIndex(wchar_t c) {                                                        // latino e cirilico basicos
    if (c >= 0x20 && c < 0x180) return c - 0x20;
    if (c >= 0x400 && c < 0x4C0) return c - 0x400 + 0x160;
    return -1;
}
static wchar_t GlyphChar(int i) { return static_cast<wchar_t>(i < 0x160 ? i + 0x20 : i - 0x160 + 0x400); }
constexpr int kGlyphs = 0x220;
static HFONT MakeFont(HDC dc, int px) {
    static const struct { const wchar_t* face; int weight; } k[] = { { L"Bahnschrift SemiBold Condensed", FW_SEMIBOLD }, { L"Bahnschrift", FW_SEMIBOLD }, { L"Segoe UI Semibold", FW_SEMIBOLD }, { L"Arial", FW_BOLD } };
    for (auto& f : k) {
        HFONT h = CreateFontW(-px, 0, 0, 0, f.weight, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, 0, ANTIALIASED_QUALITY, 0, f.face);
        wchar_t got[LF_FACESIZE] = L""; HGDIOBJ old = SelectObject(dc, h); GetTextFaceW(dc, LF_FACESIZE, got);
        if (!_wcsicmp(got, f.face) || &f == &k[3]) return h;
        SelectObject(dc, old); DeleteObject(h);
    }
    return nullptr;
}
bool BuildAtlas(Atlas& a, float scale) {
    static const float kPx[kFonts] = { 36.f, 26.f, 17.f };
    for (int size = 512; size <= 4096; size *= 2) {
        uint8_t* px = static_cast<uint8_t*>(VirtualAlloc(nullptr, size_t(size) * size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        HDC dc = CreateCompatibleDC(nullptr);
        if (!px || !dc) { if (px) VirtualFree(px, 0, MEM_RELEASE); if (dc) DeleteDC(dc); return false; }
        for (int y = 0; y < 4; ++y) memset(px + y * size, 255, 4);
        int x = 6, y = 1, row = 4; bool fits = true; static uint8_t bits[1 << 18];
        for (int f = 0; f < kFonts && fits; ++f) {
            Font& F = a.font[f]; const int h = static_cast<int>(kPx[f] * scale + .5f);
            HFONT font = MakeFont(dc, h < 9 ? 9 : h); TEXTMETRICW tm{}; GetTextMetricsW(dc, &tm); F.height = tm.tmHeight; F.ascent = tm.tmAscent;
            for (int i = 0; i < kGlyphs && fits; ++i) {
                Glyph& g = F.g[i]; g = {}; GLYPHMETRICS m{}; const MAT2 id{ { 0, 1 }, {}, {}, { 0, 1 } };
                WORD gi = 0; const wchar_t ch = GlyphChar(i); if (GetGlyphIndicesW(dc, &ch, 1, &gi, GGI_MARK_NONEXISTING_GLYPHS) != 1 || gi == 0xFFFF) continue;
                INT adv = 0; GetCharWidth32W(dc, ch, ch, &adv); g.adv = short(adv);
                const DWORD n = GetGlyphOutlineW(dc, ch, GGO_GRAY8_BITMAP, &m, sizeof bits, bits, &id);
                if (n == GDI_ERROR || !n) continue;                                // espaco: so o avanco
                const int w = m.gmBlackBoxX, hh = m.gmBlackBoxY, pitch = (w + 3) & ~3;
                if (x + w + 1 > size) { x = 1; y += row + 1; row = 0; }
                if (y + hh + 1 > size) { fits = false; break; }
                for (int r = 0; r < hh; ++r) for (int c = 0; c < w; ++c) px[(y + r) * size + x + c] = static_cast<uint8_t>(bits[r * pitch + c] * 255 / 64);
                g.x = short(x); g.y = short(y); g.w = short(w); g.h = short(hh); g.ox = short(m.gmptGlyphOrigin.x); g.oy = short(m.gmptGlyphOrigin.y);
                x += w + 1; if (hh > row) row = hh;
            }
            SelectObject(dc, GetStockObject(SYSTEM_FONT)); if (font) DeleteObject(font);
        }
        DeleteDC(dc);
        if (fits) { a.size = size; a.px = px; return true; }
        VirtualFree(px, 0, MEM_RELEASE);
    }
    return false;
}

// ---------------------------------------------------------------- recursos, recriados se o dispositivo ou a escala mudar
constexpr int kMaxVtx = 18000;
template <class T> static void Drop(T*& p) { if (p) { p->Release(); p = nullptr; } }
static struct {
    ID3D11Device* dev; ID3D11Device1* dev1; ID3DDeviceContextState* state; ID3D11VertexShader* vs; ID3D11PixelShader* ps; ID3D11InputLayout* il;
    ID3D11Buffer* vb; ID3D11SamplerState* smp; ID3D11BlendState* blend; ID3D11RasterizerState* rs; ID3D11DepthStencilState* ds; ID3D11ShaderResourceView* tex;
    float scale; Atlas atlas;
} R;
static void Release() {
    Drop(R.tex); Drop(R.ds); Drop(R.rs); Drop(R.blend); Drop(R.smp); Drop(R.vb); Drop(R.il); Drop(R.ps); Drop(R.vs); Drop(R.state); Drop(R.dev1); Drop(R.dev); R.scale = 0;
}
static bool Create(ID3D11Device* d) {
    Release(); R.dev = d; d->AddRef();
    // Estado proprio e completo (Windows 8+): troca-se um pelo outro e o motor nunca ve diferenca.
    if (FAILED(d->QueryInterface(__uuidof(ID3D11Device1), reinterpret_cast<void**>(&R.dev1)))) return false;
    const D3D_FEATURE_LEVEL fl = d->GetFeatureLevel(); const UINT one = d->GetCreationFlags() & D3D11_CREATE_DEVICE_SINGLETHREADED ? D3D11_1_CREATE_DEVICE_CONTEXT_STATE_SINGLETHREADED : 0;
    if (FAILED(R.dev1->CreateDeviceContextState(one, &fl, 1, D3D11_SDK_VERSION, __uuidof(ID3D11Device), nullptr, &R.state))) return false;
    static const D3D11_INPUT_ELEMENT_DESC il[] = { { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 }, { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0 }, { "COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0 } };
    D3D11_BUFFER_DESC b{ kMaxVtx * sizeof(Vtx), D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 };
    D3D11_SAMPLER_DESC s{}; s.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR; s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP; s.MaxLOD = D3D11_FLOAT32_MAX;
    D3D11_BLEND_DESC bl{}; auto& t = bl.RenderTarget[0]; t.BlendEnable = TRUE; t.SrcBlend = D3D11_BLEND_SRC_ALPHA; t.DestBlend = D3D11_BLEND_INV_SRC_ALPHA; t.BlendOp = t.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    t.SrcBlendAlpha = D3D11_BLEND_ZERO; t.DestBlendAlpha = D3D11_BLEND_ONE; t.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
    D3D11_RASTERIZER_DESC rs{}; rs.FillMode = D3D11_FILL_SOLID; rs.CullMode = D3D11_CULL_NONE; rs.DepthClipEnable = TRUE;
    D3D11_DEPTH_STENCIL_DESC ds{}; ds.DepthFunc = D3D11_COMPARISON_ALWAYS;
    return SUCCEEDED(d->CreateVertexShader(ui_vs, sizeof ui_vs, nullptr, &R.vs)) && SUCCEEDED(d->CreatePixelShader(ui_ps, sizeof ui_ps, nullptr, &R.ps))
        && SUCCEEDED(d->CreateInputLayout(il, 3, ui_vs, sizeof ui_vs, &R.il)) && SUCCEEDED(d->CreateBuffer(&b, nullptr, &R.vb)) && SUCCEEDED(d->CreateSamplerState(&s, &R.smp))
        && SUCCEEDED(d->CreateBlendState(&bl, &R.blend)) && SUCCEEDED(d->CreateRasterizerState(&rs, &R.rs)) && SUCCEEDED(d->CreateDepthStencilState(&ds, &R.ds));
}
static bool Fonts(float scale) {
    if (R.tex && std::fabs(R.scale - scale) < .001f) return true;
    Drop(R.tex);
    if (!BuildAtlas(R.atlas, scale)) return false;
    const UINT n = R.atlas.size;
    D3D11_TEXTURE2D_DESC t{ n, n, 1, 1, DXGI_FORMAT_R8_UNORM, { 1, 0 }, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    D3D11_SUBRESOURCE_DATA d{ R.atlas.px, n, 0 }; ID3D11Texture2D* tex = nullptr;
    const bool ok = SUCCEEDED(R.dev->CreateTexture2D(&t, &d, &tex)) && SUCCEEDED(R.dev->CreateShaderResourceView(tex, nullptr, &R.tex));
    Drop(tex); VirtualFree(R.atlas.px, 0, MEM_RELEASE); R.atlas.px = nullptr; R.scale = scale;
    if (ok) Log("interface: fonte pronta para escala %.2f (atlas %u)", scale, n);
    return ok;
}
static DXGI_FORMAT Linear(DXGI_FORMAT f) {                                         // cores do painel ja estao em sRGB
    switch (f) {
    case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: case DXGI_FORMAT_R8G8B8A8_TYPELESS: return DXGI_FORMAT_R8G8B8A8_UNORM;
    case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: case DXGI_FORMAT_B8G8R8A8_TYPELESS: return DXGI_FORMAT_B8G8R8A8_UNORM;
    default: return f;
    }
}
void DrawTo(ID3D11Device* d, ID3D11DeviceContext* c, ID3D11Texture2D* target, double now) {
    D3D11_TEXTURE2D_DESC td; target->GetDesc(&td);
    if (d != R.dev && !Create(d)) { Release(); Kill("recursos graficos", 0); return; }
    if (!Fonts(ScaleFor(td.Width, td.Height))) { Kill("fonte", 0); return; }
    const Frame f = Latest();
    static Vtx v[kMaxVtx]; Canvas cv{ v, 0, kMaxVtx, static_cast<int>(td.Width), static_cast<int>(td.Height), &R.atlas };
    Paint(cv, f, now); gDrew = cv.n > 0; if (!gDrew) return;

    ID3D11DeviceContext1* c1 = nullptr; ID3D11RenderTargetView* rt = nullptr; ID3DDeviceContextState* saved = nullptr;
    // A vista do backbuffer vive so neste quadro: guarda-la impediria o jogo de mudar a resolucao.
    D3D11_RENDER_TARGET_VIEW_DESC rd{}; rd.Format = Linear(td.Format); rd.ViewDimension = td.SampleDesc.Count > 1 ? D3D11_RTV_DIMENSION_TEXTURE2DMS : D3D11_RTV_DIMENSION_TEXTURE2D;
    if (FAILED(c->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&c1))) || FAILED(d->CreateRenderTargetView(target, &rd, &rt))) { Drop(c1); Kill("alvo de desenho", td.Format); return; }
    D3D11_MAPPED_SUBRESOURCE m;
    if (SUCCEEDED(c1->Map(R.vb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        memcpy(m.pData, v, cv.n * sizeof(Vtx)); c1->Unmap(R.vb, 0);
        c1->SwapDeviceContextState(R.state, &saved);
        const UINT stride = sizeof(Vtx), zero = 0; const D3D11_VIEWPORT vp{ 0, 0, static_cast<float>(td.Width), static_cast<float>(td.Height), 0, 1 };
        c1->OMSetRenderTargets(1, &rt, nullptr); c1->OMSetBlendState(R.blend, nullptr, 0xFFFFFFFF); c1->OMSetDepthStencilState(R.ds, 0); c1->RSSetState(R.rs); c1->RSSetViewports(1, &vp);
        c1->IASetInputLayout(R.il); c1->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); c1->IASetVertexBuffers(0, 1, &R.vb, &stride, &zero);
        c1->VSSetShader(R.vs, nullptr, 0); c1->PSSetShader(R.ps, nullptr, 0); c1->PSSetShaderResources(0, 1, &R.tex); c1->PSSetSamplers(0, 1, &R.smp);
        c1->Draw(cv.n, 0);
        ID3D11RenderTargetView* none = nullptr; c1->OMSetRenderTargets(1, &none, nullptr);
        c1->SwapDeviceContextState(saved, nullptr);
    }
    Drop(saved); Drop(rt); Drop(c1);
}
static double Now() { static LARGE_INTEGER f; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER t; QueryPerformanceCounter(&t); return double(t.QuadPart) / double(f.QuadPart); }
static void Overlay(IDXGISwapChain* sc) {
    ID3D11Texture2D* back = nullptr; ID3D11Device* d = nullptr; ID3D11DeviceContext* c = nullptr;
    if (SUCCEEDED(sc->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&back))) && SUCCEEDED(sc->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&d)))) {
        d->GetImmediateContext(&c); DrawTo(d, c, back, Now());
#ifdef DEVTEST
        ::DevShot(d, c, back);
#endif
    }
    Drop(c); Drop(d); Drop(back);
}
}
// Unico chamador: FD3D11RHI::SwapBuffers, depois da copia da imagem pronta para a tela e na thread de desenho.
void hk::Present(Obj* vp, int vsync) {
    if (!ui::Dead() && ui::Visible()) __try {                                      // so na selecao de personagens; na luta, custo zero
        IDXGISwapChain* sc = vp->at<IDXGISwapChain*>(off::VpSwapChain);
        if (sc && !vp->at<int>(off::VpOccluded)) ui::Overlay(sc);
    } __except (EXCEPTION_EXECUTE_HANDLER) { ui::Kill("desenho", GetExceptionCode()); }
    nat::Present()(vp, vsync);
    perf::Frame();
}
