// O HUD do jogo e um filme Scaleform (AS3). Dentro da metade de cada jogador (top.left e top.right, em ui_i_FightHUD_Health)
// criamos novas copias das pecas que o jogo ja carregou: barra de vida, textos e medidor de folego. Quem desenha e o jogo, e as
// pecas herdam posicao, espelhamento, animacao de entrada e sumico da barra original. A barra da reserva fica logo abaixo da original;
// folego, icone, variacao e nome originais descem alguns pontos enquanto houver dupla e voltam ao lugar quando nao houver.
//
// Threads: o filme so pode ser tocado dentro de EnqueueDeferredScaleformWork, a fila que o proprio jogo usa. A thread do jogo monta
// uma copia dos dados (Snap); a funcao da fila le so essa copia e o filme. Nenhum objeto do jogo e guardado entre quadros.
#include "hud_native.h"
#include "support.h"
#include "tagview.h"
#include <cstddef>
#include <cstring>
#include <cwchar>

namespace hud {
namespace {
struct Team {
    wchar_t line[72], assist[32];                        // nome e variacao da reserva; assistencia ou aviso da dupla
    int life, pulse, meter;                              // quadros das barras: 1 = cheia
    unsigned flash, ready;                               // mudam a cada Tag Cancel e a cada assistencia pronta
    int on, meterOn, dim, tone, pop;                     // dim e tone: opacidade em % da dupla e da assistencia; pop: tamanho do aviso em %
};
struct Snap { Team team[2]; };
struct Job { void* const* vt; Obj* movie; Snap snap; bool full; volatile LONG busy; int age; };
struct Fn { void* space[3]; Job* impl; };                // std::function<void()> do MSVC 2012
static_assert(offsetof(Fn, impl) == 0x18, "layout de std::function");

volatile LONG gOff;
void Kill(const char* where, unsigned code) { if (!InterlockedExchange(&gOff, 1)) Log("ERRO no HUD, %s (%08X): HUD da dupla desligado; o Tag continua", where, code); }

// ---------------------------------------------------------------- Scaleform::GFx::Value e a interface AS3, por deslocamento na tabela virtual
template <class R, class... A> R Call(Obj* o, size_t slot, A... a) { return reinterpret_cast<R (*)(Obj*, A...)>(o->at<void**>(0)[slot / 8])(o, a...); }
struct Val {
    uint64_t link[2]; Obj* api; unsigned type, pad; void* data; uint64_t aux;
    Val() { memset(this, 0, sizeof *this); }
    ~Val() { if ((type & 0x40) && api) Call<void, Val*, void*>(api, 0x10, this, data); }
    Val(const Val&) = delete; Val& operator=(const Val&) = delete;
    bool clip() const { return (type & 0x8F) == 0xA && api && data; }
};
static_assert(sizeof(Val) == 0x30, "layout do PDB");
struct alignas(16) Display {                             // Value::DisplayInfo; so os campos marcados em set sao aplicados
    double x, y, rotation, sx, sy, alpha, rest[6]; float m34[12], m44[16]; int aa; unsigned short set; bool visible; char pad[9];
};
static_assert(sizeof(Display) == 0xE0 && offsetof(Display, m44) == 0x90 && offsetof(Display, set) == 0xD4 && offsetof(Display, visible) == 0xD6, "layout do PDB");
enum { kX = 1, kY = 2, kSX = 8, kSY = 0x10, kAlpha = 0x20, kVisible = 0x40, kPlace = kX | kY | kSX | kSY };

bool Child(const Val& p, const char* name, Val& out) { return Call<bool, void*, const char*, Val*, bool>(p.api, 0x20, p.data, name, &out, true) && out.clip(); }
bool Path(const Val& p, const char* const* names, int n, Val& out) {
    if (n == 1) return Child(p, names[0], out);
    Val v; return Child(p, names[0], v) && Path(v, names + 1, n - 1, out);
}
bool Frame(const Val& v, int frame) { return Call<bool, void*, unsigned, bool>(v.api, 0x130, v.data, static_cast<unsigned>(frame), true); }
bool Label(const Val& v, const char* label, bool stop) { return Call<bool, void*, const char*, bool>(v.api, 0x138, v.data, label, stop); }
bool Show(const Val& v, unsigned short set, double x, double y, double sx, double sy, double alpha, bool visible) {
    Display d; memset(&d, 0, sizeof d);
    d.m34[0] = d.m34[5] = d.m34[10] = 1.f; d.m44[0] = d.m44[5] = d.m44[10] = d.m44[15] = 1.f;       // como nos ajustes do proprio jogo
    if (!Call<bool, void*, Display*>(v.api, 0xC0, v.data, &d)) return false;
    d.set |= set;
    if (set & kX) d.x = x;
    if (set & kY) d.y = y;
    if (set & kSX) d.sx = sx * 100.;
    if (set & kSY) d.sy = sy * 100.;
    if (set & kAlpha) d.alpha = alpha;
    if (set & kVisible) d.visible = visible;
    return Call<bool, void*, Display*>(v.api, 0xC8, v.data, &d);
}
bool Place(const Val& v, double x, double y, double sx, double sy) { return Show(v, kPlace, x, y, sx, sy, 0, false); }
bool Fade(const Val& v, double alpha) { return Show(v, kAlpha, 0, 0, 0, 0, alpha, false); }
bool Visible(const Val& v, bool on) { return Show(v, kVisible, 0, 0, 0, 0, 0, on); }
bool Text(const Val& box, const char* piece, const wchar_t* text) {
    const char* const at[] = { piece, "text" }; Val t;
    return Path(box, at, 2, t) && Call<bool, void*, const wchar_t*, bool>(t.api, 0x110, t.data, text, false);
}

// ---------------------------------------------------------------- montagem
// Medidas de HUDTopSide, em unidades do proprio filme: o jogo as adapta a resolucao, a proporcao e a area util da tela.
// x cresce do centro para a borda nos dois lados; o lado do P1 e o espelho do lado do P2. Barra original: x de 1 a 886, corpo ate y = 14.
#define PIECE(c) "ui_i_FightHUD_Health_fla." c
struct Piece { const char *cls, *name; double x, y, sx, sy; bool text; };
constexpr double Right(double edge, double scale) { return edge - 621.85 * scale; }                 // borda externa do texto
constexpr double Middle(double y, double scale) { return y - 187.9 * scale; }                       // meio das letras de TraitNameText
constexpr double kBarX = .975, kBarY = .72, kTextOut = 861.5, kLine = .85, kNoteOut = 422., kNoteY = 60., kNote = .72;
constexpr Piece kPieces[] = {
    { PIECE("HealthBar_4"),      "vida",    886. - 888. * kBarX,    15.5,                kBarX, kBarY, false },   // mesma borda externa da original
    { PIECE("TraitNameText_32"), "linha",   Right(kTextOut, kLine), Middle(117., kLine), kLine, kLine, true },
    { PIECE("StaminaBarVis_48"), "recarga", 290.,                   31.,                 .60,   .60,   false },
    { PIECE("TraitNameText_32"), "assist",  Right(kNoteOut, kNote), Middle(kNoteY, kNote), kNote, kNote, true },
};
constexpr char kBox[] = "mkxtag";
constexpr double kGap = 4., kDrop = 12., kRow = 24.;     // vao entre as barras nestas medidas; quanto as pecas originais descem; linha da reserva
// Altura original das pecas do jogo que descem. Valores do filme, para que repetir o ajuste nunca acumule.
struct Native { const char* name; double y, more; };
constexpr Native kNative[] = { { "stamina", 15., 0. }, { "traitName", -150.45, 0. }, { "trait", 5.05, 0. }, { "playerName", -122.45, 0. },
                               { "modifiers", 44.55, 0. }, { "wins", 36.6, 0. }, { "winLoss", 94.55, kRow } };
constexpr double kInteractY = 35.5;
void Shift(Obj* movie, const Val& half, int side, bool down) {
    const double by = down ? kDrop + gCfg.hudGap : 0.;
    for (const Native& n : kNative) { Val v; if (Child(half, n.name, v)) Show(v, kY, 0, n.y + (down ? by + n.more : 0.), 0, 0, 0, false); }
    Val v; if (nat::GfxGetVariable()(movie, &v, side ? "_root.top.interactRight" : "_root.top.interactLeft") && v.clip()) Show(v, kY, 0, kInteractY + by, 0, 0, 0, false);
}

bool Build(const Val& half, Val& box, int side) {
    if (!Call<bool, void*, Val*, const char*, int>(half.api, 0x120, half.data, &box, kBox, -1) || !box.clip()) return false;
    if (!Place(box, 0, gCfg.hudGap - kGap, 1, 1)) return false;
    for (const Piece& p : kPieces) {
        Val v;
        if (!Call<bool, void*, Val*, const char*, const char*, int, const void*>(box.api, 0x128, box.data, &v, p.cls, p.name, -1, nullptr) || !v.clip()) return false;
        if (!Place(v, p.x, p.y, p.sx, p.sy)) return false;
        if (p.text && !Label(v, side ? "RightPos" : "LeftPos", true)) return false;                // a mesma troca que o filme faz nos textos dele
    }
    return true;
}
struct Shown { Obj* movie; Team t; };                    // ultimo valor aceito pelo filme; so a fila mexe aqui
Shown gShown[2]; int gMiss[2]; constexpr int kMissLog = 10;
bool Put(const Val& box, Team& s, const Team& t, bool full) {
    static const char* const kLife[] = { "vida", "showHealth" }, * const kGhost[] = { "vida", "showHealth", "phantomHealth" }, * const kBody[] = { "vida", "showHealth", "physicalHealth" };
    static const char* const kCap[] = { "vida", "showHealth", "endCap" }, * const kHit[] = { "vida", "showHealth", "physicalHealth", "hitFlash" };
    static const char* const kVis[] = { "recarga", "vis" }, * const kMeter[] = { "recarga", "vis", "flash" };
    bool ok = true; auto same = [&](bool x) { ok = ok && x; return x; };
    if ((full || s.dim != t.dim) && same(Fade(box, t.dim))) s.dim = t.dim;
    if ((full || wcscmp(s.line, t.line)) && same(Text(box, "linha", t.line))) wcscpy_s(s.line, t.line);
    if ((full || wcscmp(s.assist, t.assist)) && same(Text(box, "assist", t.assist))) wcscpy_s(s.assist, t.assist);
    if (full || s.life != t.life) { Val a, b; if (same(Path(box, kLife, 2, a) && Path(box, kGhost, 3, b) && Frame(a, t.life) && Frame(b, t.life))) s.life = t.life; }
    if (s.pulse != t.pulse) {
        static const char* const k[] = { "NoPulse", "SlowPulse", "FastPulse" }; Val a, b;
        if (same(Path(box, kBody, 3, a) && Path(box, kCap, 3, b) && (t.pulse ? Label(a, k[t.pulse], false) : Frame(a, 1)) && Label(b, k[t.pulse], false))) s.pulse = t.pulse;
    }
    if (full || s.meterOn != t.meterOn) { Val v; if (same(Child(box, "recarga", v) && Visible(v, t.meterOn != 0))) s.meterOn = t.meterOn; }
    if (full || s.meter != t.meter) { Val v; if (same(Path(box, kMeter, 3, v) && Frame(v, t.meter))) s.meter = t.meter; }
    if (full || s.tone != t.tone) { Val a, b; if (same(Child(box, "recarga", a) && Child(box, "assist", b) && Fade(a, t.tone) && Fade(b, t.tone))) s.tone = t.tone; }
    if (full || s.pop != t.pop) { Val v; const double k = kNote * t.pop / 100.; if (same(Child(box, "assist", v) && Place(v, Right(kNoteOut, k), Middle(kNoteY, k), k, k))) s.pop = t.pop; }
    if (s.ready != t.ready) { Val v; if (same(Path(box, kVis, 2, v) && Label(v, "FlashFilled", false))) s.ready = t.ready; }
    if (s.flash != t.flash) { Val v; if (same(Path(box, kHit, 4, v) && Label(v, "Trigger", false))) s.flash = t.flash; }
    return ok;
}
void Apply(const Job& j) {
    static const char* const kHalf[2] = { "_root.top.left", "_root.top.right" };          // o jogo da a UIScreen o nome "_root" e monta os caminhos a partir dele
    for (int i = 0; i < 2; ++i) {
        const Team& t = j.snap.team[i]; Shown& s = gShown[i]; Val half, box;
        if (!nat::GfxGetVariable()(j.movie, &half, kHalf[i]) || !half.clip()) {      // o jogo ainda esta montando a tela
            if (t.on && ++gMiss[i] == kMissLog) Log("HUD nativo: metade do P%d nao encontrada na interface do jogo", i + 1);
            continue;
        }
        bool full = j.full;
        if (!Child(half, kBox, box)) {
            if (!t.on) { s = {}; continue; }
            Val made;
            if (!Build(half, made, i)) { if (made.clip()) Visible(made, false); Kill("pecas nativas nao criadas", i); return; }
            Log("HUD nativo: pecas da dupla do P%d criadas na interface do jogo", i + 1);
            s = {}; s.movie = j.movie; s.t.flash = t.flash; s.t.ready = t.ready; s.t.on = 1; gMiss[i] = 0; Shift(j.movie, half, i, true); Put(made, s.t, t, true); continue;
        }
        if (s.movie != j.movie) { s = {}; s.movie = j.movie; s.t.flash = t.flash; s.t.ready = t.ready; s.t.on = -1; full = true; }
        if ((full || s.t.on != t.on) && Visible(box, t.on != 0)) { s.t.on = t.on; Shift(j.movie, half, i, t.on != 0); }
        if (t.on) Put(box, s.t, t, full);
    }
}
void Run(Job* j) {
    if (!gOff) __try { Apply(*j); } __except (EXCEPTION_EXECUTE_HANDLER) { Kill("fila do Scaleform", GetExceptionCode()); }
    InterlockedExchange(&j->busy, 0);
}
// Tabela de um std::function<void()>: copiar devolve o proprio objeto, que e estatico; nada e alocado nem liberado.
void* Same(Job* j, void*) { return j; }
const void* None(Job*) { return nullptr; }
void Keep(Job*, bool) {}
void* const kVt[] = { reinterpret_cast<void*>(&Same), reinterpret_cast<void*>(&Same), reinterpret_cast<void*>(&Run), reinterpret_cast<void*>(&None), reinterpret_cast<void*>(&Keep), reinterpret_cast<void*>(&None) };

// ---------------------------------------------------------------- thread do jogo
constexpr int kPop = 96, kSwapFade = 12, kNoScreen = 600; // ticks: aviso de assistencia pronta; entrada da nova reserva; luta sem achar a tela
constexpr int kMessage = 100, kBeat = 30, kLost = 120;   // ticks: aviso na tela; reenvio completo; trabalho que a fila descartou
struct Memo { unsigned cancels, duos, swaps; ui::AssistState assist; unsigned ready; int left, pop, fade; wchar_t text[32]; bool on; };
Job gJobs[4]; Memo gMemo[2]; ui::FightHud gView; Snap gSent; Obj* gSentTo; int gAge, gNoMovie; bool gAny;

int Frames(float full, int last) { const int f = 1 + static_cast<int>((1.f - full) * (last - 1) + .5f); return f < 1 ? 1 : f > last ? last : f; }
void Fill(Team& o, const ui::TeamHud& t, Memo& m) {
    if (!t.on) { m = {}; return; }
    if (!m.on) { m.on = true; m.cancels = t.cancels; m.duos = t.duos; m.swaps = t.swaps; m.assist = t.assist; }
    if (m.cancels != t.cancels) { m.cancels = t.cancels; m.left = kMessage; wcscpy_s(m.text, L"TAG CANCEL"); }
    if (m.duos != t.duos) { m.duos = t.duos; if (t.duoHits > 1) { m.left = kMessage; swprintf_s(m.text, L"%d ACERTOS EM DUPLA", t.duoHits); } }
    if (m.swaps != t.swaps) { m.swaps = t.swaps; m.fade = kSwapFade; }
    if (m.assist != t.assist) { if (t.assist == ui::kAssistReady) { ++m.ready; m.pop = kPop; } m.assist = t.assist; }
    if (m.left > 0) --m.left; else if (m.pop > 0) --m.pop;                          // o aviso espera a mensagem da dupla sair
    if (m.fade > 0) --m.fade;
    const bool down = t.state == ui::kDown, ready = t.assist == ui::kAssistReady;
    o.on = 1; wcscpy_s(o.line, t.bench);
    const wchar_t* extra = down ? L"NOCAUTE" : t.trait;
    if (*extra && wcslen(t.bench) + wcslen(extra) <= 40) { wcscat_s(o.line, L" - "); wcscat_s(o.line, extra); }        // 43 letras cabem na caixa; o nome tem prioridade
    if (m.left > 0) wcscpy_s(o.assist, m.text);
    else switch (t.assist) {                                                       // derrotado: sem indicador
    case ui::kAssistReady: wcscpy_s(o.assist, L"ASSIST PRONTA"); break;
    case ui::kAssistWait: wcscpy_s(o.assist, L"ASSIST"); break;
    case ui::kAssistActive: wcscpy_s(o.assist, L"ATACANDO"); break;
    case ui::kAssistNone: wcscpy_s(o.assist, L"SEM ASSIST"); break;
    default: break;
    }
    o.life = Frames(t.life, 1000); o.pulse = down || t.life >= .25f ? 0 : t.life >= .1f ? 1 : 2;     // os mesmos limites do jogo
    o.meterOn = ready || t.assist == ui::kAssistWait || t.assist == ui::kAssistActive;
    const float charge = ready || t.assist == ui::kAssistActive ? 1.f : t.assist == ui::kAssistWait ? 1.f - t.assistWait : 0.f;
    o.meter = Frames(static_cast<int>(charge * 100.f) / 100.f, 400);                                // 100 passos: poucos envios
    o.dim = down ? 40 : 100 - (m.fade + 3) / 4 * 20;                                                // os dados mudam na hora; so a opacidade sobe aos poucos
    o.tone = ready || m.left > 0 ? 100 : 55;
    static const int kWave[8] = { 100, 104, 112, 119, 122, 119, 112, 104 };
    o.pop = ready && m.left <= 0 && m.pop > 0 ? kWave[(kPop - m.pop) / 4 & 7] : 100;                // tres pulsos
    o.flash = m.cancels; o.ready = m.ready;
}
Obj* Item(Obj* item) {                                                             // MKItem: objeto e numero de serie
    Obj* o = item->at<Obj*>(off::ItObject); const int id = item->at<int>(off::ItSerial);
    if (!o || id == -1) return nullptr;
    const int now = o->at<int>(off::ObjId);
    return !(now >> 30 & 1) && now == id ? o : nullptr;
}
Obj* MovieOf(int& immediate) {
    Obj *g = Global(kRvaGFG), *h = g ? nat::GetFightHUD()(g) : nullptr, *top = h ? Item(reinterpret_cast<Obj*>(&h->at<char>(off::UfHealthScreen))) : nullptr;
    Obj* screen = top ? nat::GetUIScreen()(top) : nullptr; if (!screen) return nullptr;
    Obj *own = nat::GetUIScreen()(h), *mv = own ? own->at<Obj*>(off::UsUiMovie) : nullptr;          // a mesma conta de UIFightHUD::SetPlayerName
    immediate = !(mv && mv->at<int>(off::FmBuffered));
    return screen->at<Obj*>(off::UsMovie);
}
void Step() {
    gView = {}; FightView(gView);
    for (Job& j : gJobs) if (j.busy && ++j.age > kLost) j.busy = 0;
    if (!gView.show && !gAny) return;                                              // Versus normal ou fora de luta: custo zero
    static Snap s; memset(&s, 0, sizeof s);
    for (int i = 0; i < 2; ++i) Fill(s.team[i], gView.team[i], gMemo[i]);
    int immediate = 0; Obj* movie = MovieOf(immediate);
    if (!movie) {
        if (gView.show && ++gNoMovie == kNoScreen) Log("HUD nativo: tela de luta do jogo nao encontrada");
        gSentTo = nullptr; gAny = false; return;
    }
    gNoMovie = 0;
    const bool beat = ++gAge >= kBeat || movie != gSentTo;
    if (!beat && !memcmp(&s, &gSent, sizeof s)) return;
    for (Job& j : gJobs) if (!j.busy) {
        j.vt = kVt; j.movie = movie; j.snap = s; j.full = beat; j.age = 0; j.busy = 1;
        gSent = s; gSentTo = movie; gAny = gView.show; if (beat) gAge = 0;
        Fn f{ {}, &j }; nat::EnqueueScaleform()(&f, immediate);
        return;
    }
}
}
const ui::FightHud& View() { return gView; }
bool Dead() { return gOff != 0; }
void Tick() {
    if (gOff) return;
    __try { Step(); } __except (EXCEPTION_EXECUTE_HANDLER) { gView = {}; Kill("leitura", GetExceptionCode()); }
}
}
