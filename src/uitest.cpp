// Bancada visual: desenha a interface em uma textura com o rasterizador por software (WARP) e grava a imagem crua.
#include "support.h"
#include "ui.h"
#include <d3d11_1.h>
#include <dxgi1_2.h>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <initializer_list>
Config gCfg; uintptr_t gBase;
void Log(const char* f, ...) { puts(f); }
static ui::Frame F;
static void row(ui::Row& r, const wchar_t* l, const wchar_t* v, const wchar_t* c, bool on = true, const wchar_t* p = nullptr, const wchar_t* n = nullptr) {
    r = {}; r.on = on; wcscpy_s(r.label, l); wcscpy_s(r.value, v); wcscpy_s(r.count, c); if (p) { r.wheel = true; wcscpy_s(r.prev, p); wcscpy_s(r.next, n); }
}
int wmain(int n, wchar_t** a) {                                               // saida largura altura cena
    if (n < 5) return 2;
    const int W = _wtoi(a[2]), H = _wtoi(a[3]), scene = _wtoi(a[4]);
    gCfg.menuX = 48; gCfg.menuY = 150;
    ID3D11Device* d; ID3D11DeviceContext* c; if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &d, nullptr, &c))) return 3;
    D3D11_TEXTURE2D_DESC t{ (UINT)W, (UINT)H, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0 };
    ID3D11Texture2D *rt, *st; d->CreateTexture2D(&t, nullptr, &rt); t.Usage = D3D11_USAGE_STAGING; t.BindFlags = 0; t.CPUAccessFlags = D3D11_CPU_ACCESS_READ | D3D11_CPU_ACCESS_WRITE; d->CreateTexture2D(&t, nullptr, &st);
    // fundo ficticio: penumbra e, no topo, blocos no lugar aproximado das barras originais
    D3D11_MAPPED_SUBRESOURCE m; c->Map(st, 0, D3D11_MAP_WRITE, 0, &m); const float s = ui::ScaleFor(W, H);
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        BYTE* p = (BYTE*)m.pData + y * m.RowPitch + x * 4; const float rx = (x - (W - 1920 * s) / 2) / s, ry = (y - (H - 1080 * s) / 2) / s; const int g = 40 + int(60.f * (1 - ry / 1080)) + ((x / 64 + y / 64) & 1) * 10;
        p[0] = BYTE(g + 14); p[1] = BYTE(g); p[2] = BYTE(g - 8); p[3] = 255; const float q = rx > 960 ? 1920 - rx : rx;
        if (scene < 10 && ry > 62 && ry < 98 && q > 96 && q < 860) { p[0] = 190; p[1] = 60; p[2] = 40; }
        if (scene < 10 && ry > 50 && ry < 130 && q > 900) p[0] = p[1] = p[2] = 210;
        if (scene < 10 && ry > 984 && ry < 1010 && q > 96 && q < 520) { p[0] = 60; p[1] = 120; p[2] = 190; }
    }
    c->Unmap(st, 0); c->CopyResource(rt, st);
    double now = 100; auto go = [&](double secs) { ui::Publish(F); for (double e = now + secs; now < e; now += 1 / 60.) { if (e - now <= 1 / 60.) c->CopyResource(rt, st); ui::DrawTo(d, c, rt, now); } };
    if (scene >= 10) for (int i = 0; i < 2; ++i) {
        auto& p = F.panel[i]; p.show = true; p.team = i; swprintf_s(p.title, L"DUPLA DO P%d", i + 1); wcscpy_s(p.tag, L"TAG 2X2"); swprintf_s(p.hint, L"RESERVA: %s   \u00B7   R3 OU F%d MUDA", i ? L"RAIDEN" : L"SUB-ZERO", 6 + i);
        if (scene >= 11) {
            p.open = true; int r = 0; if (!i) row(p.row[r++], L"MODO", L"TAG 2 CONTRA 2", L"1/3");
            if (scene == 12 && !i) row(p.row[r++], L"EQUIPE", L"P1", L"1/2");
            row(p.row[r++], L"RESERVA", i ? L"RAIDEN" : L"SUB-ZERO", i ? L"24/33" : L"28/33", true, i ? L"QUAN CHI" : L"SONYA BLADE", i ? L"REPTILE" : L"TAKEDA TAKAHASHI");
            row(p.row[r++], L"SKIN", i ? L"SKIN 3" : L"KLASSIC SUB-ZERO", i ? L"3/6" : L"2/9"); row(p.row[r++], L"VARIAÇÃO", i ? L"DEUS DO TROVÃO" : L"MESTRE DO GELO", L"1/3"); p.rows = r; p.focus = i ? 1 : r - 3;
        }
    }
    if (scene >= 10) go(1);
    if (scene == 99) {                                                        // estado do motor, troca de dispositivo e de resolucao
        for (auto& p : F.panel) p.show = true; ui::Publish(F); int bad = 0; auto ck = [&](const char* w, bool ok) { bad += !ok; printf("%s %s\n", ok ? "PASS" : "FAIL", w); };
        D3D11_VIEWPORT vp{ 3, 4, 50, 60, 0, 1 }, v2[1]; UINT nv = 1; D3D11_RECT sc{ 1, 2, 3, 4 }, s2[1]; UINT ns = 1; ID3D11RenderTargetView *rv, *r2; d->CreateRenderTargetView(rt, nullptr, &rv);
        c->RSSetViewports(1, &vp); c->RSSetScissorRects(1, &sc); c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP); c->OMSetRenderTargets(1, &rv, nullptr);
        c->CopyResource(rt, st); ui::DrawTo(d, c, rt, now += 1);
        D3D11_PRIMITIVE_TOPOLOGY tp; ID3D11VertexShader* vs; ID3D11ShaderResourceView* sr; c->RSGetViewports(&nv, v2); c->RSGetScissorRects(&ns, s2); c->IAGetPrimitiveTopology(&tp); c->OMGetRenderTargets(1, &r2, nullptr); c->VSGetShader(&vs, nullptr, nullptr); c->PSGetShaderResources(0, 1, &sr);
        ck("estado do motor devolvido por inteiro", !memcmp(&vp, v2, sizeof vp) && !memcmp(&sc, s2, sizeof sc) && tp == D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP && r2 == rv && !vs && !sr);
        IDXGIDevice* xd; IDXGIAdapter* ad; IDXGIFactory2* fa; d->QueryInterface(&xd); xd->GetAdapter(&ad); ad->GetParent(__uuidof(IDXGIFactory2), (void**)&fa);
        DXGI_SWAP_CHAIN_DESC1 sd{}; sd.Width = 1280; sd.Height = 720; sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM; sd.SampleDesc.Count = 1; sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; sd.BufferCount = 2; sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        IDXGISwapChain1* sw = nullptr; HRESULT hr = fa->CreateSwapChainForComposition(d, &sd, nullptr, &sw); bool ok = SUCCEEDED(hr);
        for (UINT h : { 720u, 1080u, 1440u, 2160u, 720u }) if (ok) {
            ok = SUCCEEDED(sw->ResizeBuffers(0, h * 16 / 9, h, DXGI_FORMAT_UNKNOWN, 0)); ID3D11Texture2D* b = nullptr; if (ok) { sw->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&b); ui::DrawTo(d, c, b, now += 1); b->Release(); c->ClearState(); c->Flush(); }
        }
        ck("mudancas de resolucao aceitas com a interface desenhando", ok && !ui::Dead());
        ID3D11Device* e; ID3D11DeviceContext* ec; ID3D11Texture2D* et; D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_SINGLETHREADED, nullptr, 0, D3D11_SDK_VERSION, &e, nullptr, &ec);
        t.Usage = D3D11_USAGE_DEFAULT; t.CPUAccessFlags = 0; t.BindFlags = D3D11_BIND_RENDER_TARGET; t.Format = DXGI_FORMAT_R10G10B10A2_UNORM; e->CreateTexture2D(&t, nullptr, &et); ui::DrawTo(e, ec, et, now += 1); ck("dispositivo novo: recursos recriados", !ui::Dead());
        printf("falhas: %d\n", bad); return bad;
    }
    LARGE_INTEGER f, x, y; QueryPerformanceFrequency(&f); static ui::Vtx v[18000]; static ui::Atlas at; QueryPerformanceCounter(&x); ui::BuildAtlas(at, ui::ScaleFor(W, H)); QueryPerformanceCounter(&y);
    ui::Canvas cv{ v, 0, 18000, W, H, &at }; const double build = (y.QuadPart - x.QuadPart) * 1e3 / f.QuadPart; QueryPerformanceCounter(&x); for (int i = 0; i < 1000; ++i) { cv.n = 0; ui::Paint(cv, F, now += 1 / 60.); } QueryPerformanceCounter(&y);
    printf("atlas %d em %.1f ms; %d triangulos; geometria %.1f us por quadro; interface morta=%d\n", at.size, build, cv.n / 3, (y.QuadPart - x.QuadPart) * 1e3 / f.QuadPart, ui::Dead());
    c->CopyResource(st, rt); c->Map(st, 0, D3D11_MAP_READ, 0, &m); FILE* o = _wfopen(a[1], L"wb"); for (int r = 0; r < H; ++r) fwrite((BYTE*)m.pData + r * m.RowPitch, 4, W, o); fclose(o);
    return 0;
}
