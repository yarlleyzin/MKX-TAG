// Selecao das duplas, na tela de personagens do Versus. O titular continua sendo escolhido na tela do jogo;
// aqui cada jogador escolhe a reserva (lutador, skin e variacao) e o P1 escolhe o modo.
// Roda na thread do jogo, logo depois da leitura dos controles e antes de os scripts usarem os botoes.
#include "ui.h"
#include "tagview.h"
#include "support.h"
#include "tag.h"
#include <cstring>
#include <cwchar>

namespace ui {
namespace {
enum { kFighters = 96, kSkins = 32, kTraits = 8 };
enum RowId { kMode, kTeamRow, kFighter, kSkin, kTrait };
struct Entry { const char* id; wchar_t name[32]; };
struct Draft {                                                                     // o que esta sendo editado, ainda sem efeito
    bool loaded, touched; int fighter, skin, trait, skins, traits;
    Entry skinList[kSkins], traitList[kTraits];
};
struct Panel {
    bool open, drain, keyWas; int team, row, mode, hold, heldBits, dir; unsigned prev, moves; Draft draft[2];
};
bool gAuto[2]; int gWait;                                                          // Luta em Duplas: o painel abre sozinho
Panel gPanel[2]; Entry gFighters[kFighters]; int gNumFighters, gScreens; Frame gOut; bool gShown; wchar_t gReserveName[2][32];

int ModeNow() { return !gCfg.tagOn ? 2 : gCfg.twoVsTwo ? 0 : 1; }
// Contra a CPU so ha um controle, que o jogo pode ligar a um lado, ao outro ou aos dois: ele sempre comanda o painel do P1.
Obj* PadFor(int owner) {
    Obj *a = PhysicalPad(0), *b = PhysicalPad(1);
    return owner == 0 ? a ? a : b : a && b && a != b ? b : nullptr;
}
bool HasPad(int owner) { return PadFor(owner) != nullptr; }
bool Single(int owner) { return owner == 0 && !HasPad(1); }                        // o P1 monta as duas duplas

void LoadRoster() {
    const char* id[kFighters]; gNumFighters = 0;
    const int n = ListFighters(id, kFighters);
    for (int i = 0; i < n; ++i) {                                                  // ordem alfabetica pelo nome exibido
        Entry e{ id[i], L"" }; DisplayName(id[i], e.name); int k = gNumFighters++;
        for (; k > 0 && _wcsicmp(gFighters[k - 1].name, e.name) > 0; --k) gFighters[k] = gFighters[k - 1];
        gFighters[k] = e;
    }
}
// Skins e variacoes do lutador atual. Mantem a variacao se a skin nova tambem a tiver.
void LoadTraits(Draft& d, const char* keep) {
    const char* id[kTraits]; d.trait = 0;
    d.traits = d.skins ? ListTraits(d.skinList[d.skin].id, gFighters[d.fighter].id, id, kTraits) : 0;
    for (int i = 0; i < d.traits; ++i) { d.traitList[i].id = id[i]; TraitName(id[i], d.traitList[i].name); if (keep && !_stricmp(id[i], keep)) d.trait = i; }
}
void LoadSkins(Draft& d, const char* skin, const char* trait) {
    const char* id[kSkins]; d.skin = 0;
    d.skins = gNumFighters ? ListCostumes(gFighters[d.fighter].id, id, kSkins) : 0;
    for (int i = 0; i < d.skins; ++i) { d.skinList[i].id = id[i]; CostumeName(id[i], i + 1, d.skinList[i].name); if (skin && !_stricmp(id[i], skin)) d.skin = i; }
    LoadTraits(d, trait);
}
void Load(int team, Draft& d) {
    d = {}; d.loaded = true; const TeamCfg& t = gCfg.team[team]; const char* root = FighterOf(t.reserve);
    for (int i = 0; i < gNumFighters; ++i) if (!_stricmp(gFighters[i].id, root)) d.fighter = i;
    LoadSkins(d, t.reserve, t.trait);
}
void Names() { for (int i = 0; i < 2; ++i) DisplayName(gCfg.team[i].reserve, gReserveName[i]); }

int Rows(const Panel& p, int owner, RowId (&r)[5]) {
    int n = 0;
    if (owner == 0 && !gCfg.nativeMenu) r[n++] = kMode;                            // com o menu nativo, o modo ja foi escolhido la
    if (p.mode == 2) return n;
    if (Single(owner) && p.mode == 0) r[n++] = kTeamRow;
    r[n++] = kFighter; r[n++] = kSkin; r[n++] = kTrait;
    return n;
}
void Focus(Panel& p, int owner, RowId id) { RowId r[5]; const int n = Rows(p, owner, r); p.row = 0; for (int i = 0; i < n; ++i) if (r[i] == id) p.row = i; }

void Open(int owner, int team) {
    LoadRoster();
    if (!gNumFighters) { Log("selecao: nenhum lutador liberado encontrado"); return; }
    Panel& p = gPanel[owner]; const unsigned prev = p.prev, moves = p.moves; const bool key = p.keyWas;
    p = {}; p.prev = prev; p.moves = moves; p.keyWas = key; p.open = true; p.team = team; p.mode = ModeNow();
    for (int i = 0; i < 2; ++i) if (i == team || Single(owner)) Load(i, p.draft[i]);
    Focus(p, owner, p.mode == 2 ? kMode : kFighter);
    Log("selecao: P%d abriu o painel (%d lutadores liberados)", owner + 1, gNumFighters);
}
void Close(int owner, bool keep) {
    Panel& p = gPanel[owner]; p.open = false; p.drain = true;
    if (!keep) { Log("selecao: P%d cancelou", owner + 1); return; }
    if (owner == 0) { gCfg.tagOn = p.mode != 2; if (p.mode != 2) gCfg.twoVsTwo = p.mode == 0; }
    bool changed = false;
    for (int i = 0; i < 2; ++i) {
        const Draft& d = p.draft[i]; if (!d.touched || !d.skins) continue;         // sem mudanca, o INI continua valendo
        TeamCfg& t = gCfg.team[i];
        strncpy_s(t.reserve, d.skinList[d.skin].id, _TRUNCATE); strncpy_s(t.trait, d.traits ? d.traitList[d.trait].id : "", _TRUNCATE); t.chosen = changed = true;
        Log("selecao: reserva do P%d = %s / %s", i + 1, t.reserve, *t.trait ? t.trait : "sem variacao");
    }
    Log("selecao: P%d confirmou; modo %s", owner + 1, !gCfg.tagOn ? "normal" : gCfg.twoVsTwo ? "2v2" : "2v1");
    if (changed) SaveTeams();
    Names();
}
int Wrap(int v, int d, int n) { return n > 0 ? (v + d + n) % n : 0; }
void Change(int owner, int dir) {
    Panel& p = gPanel[owner]; RowId r[5]; const int n = Rows(p, owner, r); if (p.row >= n) return;
    Draft& d = p.draft[p.team];
    switch (r[p.row]) {
    case kMode: p.mode = Wrap(p.mode, dir, 3); if (p.mode != 0) p.team = 0; if (!p.draft[p.team].loaded) Load(p.team, p.draft[p.team]); Focus(p, owner, kMode); break;
    case kTeamRow: p.team ^= 1; break;
    case kFighter: { d.fighter = Wrap(d.fighter, dir, gNumFighters); d.touched = true; LoadSkins(d, nullptr, nullptr); break; }
    case kSkin: { if (d.skins < 2) return; const char* t = d.traits ? d.traitList[d.trait].id : nullptr; d.skin = Wrap(d.skin, dir, d.skins); d.touched = true; LoadTraits(d, t); break; }
    case kTrait: if (d.traits < 2) return; d.trait = Wrap(d.trait, dir, d.traits); d.touched = true; break;
    }
    p.dir = dir; ++p.moves;
}
// Botao novo ou segurado: repete depois de 0,35 s, a cada 0,1 s.
unsigned Repeat(Panel& p, unsigned now, unsigned edge) {
    const int nav = now & (kPadUp | kPadDown | kPadLeft | kPadRight);
    if (nav != p.heldBits) { p.heldBits = nav; p.hold = 0; return edge; }
    if (nav && ++p.hold >= 21) { p.hold = 15; return edge | nav; }
    return edge;
}
// Enquanto o painel esta aberto, e ate os botoes serem soltos depois de fechar, o jogo nao recebe nada deste controle.
void Mute(Obj* pad) { for (int i = 0; i < 4; ++i) pad->at<unsigned>(off::GpButtons + i * 4) = 0; }

void Input(int owner) {
    Panel& p = gPanel[owner]; Obj* pad = PadFor(owner);
    const bool key = SwapInputDown(owner), tap = key && !p.keyWas; p.keyWas = key;
    const unsigned now = pad ? pad->at<unsigned>(off::GpButtons) : 0, edge = now & ~p.prev; p.prev = now;
    if (gAuto[owner] && gWait >= 20 && pad && !p.open) { gAuto[owner] = false; if (owner == 0 || ModeNow() == 0) Open(owner, owner); }
    else if (tap && !p.open) {
        // F7 com o P2 na CPU abre o painel do P1 ja na equipe do P2.
        const int o = owner == 1 && !pad ? 0 : owner;
        if (!gPanel[o].open && HasPad(o) && (owner == 0 || ModeNow() == 0)) Open(o, owner);
    } else if (p.open && !pad) Close(owner, false);                                // controle desligado
    else if (p.open) {
        const unsigned e = Repeat(p, now, edge); RowId r[5]; const int n = Rows(p, owner, r);
        if (edge & kPadCancel) Close(owner, false);
        else if (edge & kPadAccept || tap) Close(owner, true);
        else if (e & kPadUp) p.row = Wrap(p.row, -1, n);
        else if (e & kPadDown) p.row = Wrap(p.row, 1, n);
        else if (e & kPadLeft) Change(owner, -1);
        else if (e & kPadRight) Change(owner, 1);
    }
    if (!pad) { p.drain = false; return; }
    if (p.open) Mute(pad);
    else if (p.drain) { if (now || key) Mute(pad); else p.drain = false; }
}

void Put(Row& r, const wchar_t* label, const wchar_t* value, int i, int n) {
    r = {}; r.on = n > 0; wcscpy_s(r.label, label); wcsncpy_s(r.value, n > 0 ? value : L"INDISPON\u00CDVEL", _TRUNCATE);
    if (n > 0) swprintf_s(r.count, L"%d/%d", i + 1, n);
}
void View(int owner, PanelView& v) {
    static const wchar_t* const kName[3] = { L"TAG 2 CONTRA 2", L"TAG 2 CONTRA 1", L"VERSUS NORMAL" };
    static const wchar_t* const kTag[3] = { L"TAG 2X2", L"TAG 2X1", L"NORMAL" };
    const Panel& p = gPanel[owner]; const int mode = p.open ? p.mode : ModeNow(); v = {};
    v.show = owner == 0 || (mode == 0 && HasPad(1)) || (mode == 0 && !gPanel[0].open); v.open = p.open; v.team = p.team; v.moves = p.moves; v.dir = p.dir;
    swprintf_s(v.title, L"DUPLA DO P%d", (p.open ? p.team : owner) + 1); wcscpy_s(v.tag, kTag[mode]);
    if (owner == 0 && mode == 2) wcscpy_s(v.hint, L"TAG DESLIGADO");
    else swprintf_s(v.hint, L"RESERVA: %s", gReserveName[owner]);
    const int k = gCfg.team[owner].key; wchar_t how[48] = L"";
    if (gCfg.padEnabled && gCfg.padButton == 0x80 && HasPad(owner)) wcscpy_s(how, L"R3");
    if (k >= 0x70 && k <= 0x7B) { wchar_t f[16]; swprintf_s(f, L"%sF%d", *how ? L" OU " : L"", k - 0x6F); wcscat_s(how, f); }
    if (*how) { wcsncat_s(v.hint, L"   \u00B7   ", _TRUNCATE); wcsncat_s(v.hint, how, _TRUNCATE); wcsncat_s(v.hint, L" MUDA", _TRUNCATE); }
    if (!p.open) return;
    RowId r[5]; v.rows = Rows(p, owner, r); v.focus = p.row < v.rows ? p.row : 0; const Draft& d = p.draft[p.team];
    for (int i = 0; i < v.rows; ++i) {
        Row& o = v.row[i];
        switch (r[i]) {
        case kMode: Put(o, L"MODO", kName[p.mode], p.mode, 3); break;
        case kTeamRow: Put(o, L"EQUIPE", p.team ? L"P2 (CPU)" : L"P1", p.team, 2); break;
        case kFighter: Put(o, L"RESERVA", gFighters[d.fighter].name, d.fighter, gNumFighters); o.wheel = true;
            if (gNumFighters > 1) { wcscpy_s(o.prev, gFighters[Wrap(d.fighter, -1, gNumFighters)].name); wcscpy_s(o.next, gFighters[Wrap(d.fighter, 1, gNumFighters)].name); } break;
        case kSkin: Put(o, L"SKIN", d.skins ? d.skinList[d.skin].name : L"", d.skin, d.skins); break;
        case kTrait: Put(o, L"VARIA\u00C7\u00C3O", d.traits ? d.traitList[d.trait].name : L"", d.trait, d.traits); break;
        }
    }
}
void Step() {
    const bool here = gCfg.menu && gScreens > 0 && VersusMenuAllowed() && (gCfg.tagOn || !gCfg.nativeMenu);
    if (here && !gShown) { ForgetLeads(); Names(); for (Panel& p : gPanel) { p = {}; p.keyWas = true; } gAuto[0] = gAuto[1] = gCfg.nativeMenu; gWait = 0; }
    if (!here && gShown) for (Panel& p : gPanel) p.open = false;                   // saiu da tela: descarta o que nao foi confirmado
    gShown = here;
    if (here && ++gWait > 180) gAuto[0] = gAuto[1] = false;                       // controle ligado so depois: usa o botao
    for (int i = 0; i < 2; ++i) { if (here) Input(i); gOut.panel[i].show = gOut.panel[i].open = false; }
    if (here) for (int i = 0; i < 2; ++i) View(i, gOut.panel[i]);
    Publish(gOut);
}
}
void ScreenOpened() { ++gScreens; }
void ScreenClosed() { if (gScreens > 0) --gScreens; }
void Tick() {
    if (Dead()) return;
    __try { Step(); } __except (EXCEPTION_EXECUTE_HANDLER) { Publish(Frame{}); Kill("selecao", GetExceptionCode()); }
}
}
#ifdef DEVTEST
void DevTick();
void hk::UpdateControllers() { nat::UpdateControllers()(); DevTick(); ui::Tick(); }
#else
void hk::UpdateControllers() { nat::UpdateControllers()(); ui::Tick(); }
#endif
Obj* hk::ScreenCtor(Obj* self, void* nav, int a, int b) { Obj* r = nat::ScreenCtor()(self, nav, a, b); ui::ScreenOpened(); return r; }
void hk::ScreenDtor(Obj* self) { ui::ScreenClosed(); nat::ScreenDtor()(self); }
