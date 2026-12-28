// Teste de bancada: aplica os ganchos sobre uma COPIA DE DADOS da imagem. Nenhum codigo do jogo e executado.
#include "support.h"
#include "assist_moves.h"
#include "tag.h"
#include "rules.h"
#include "tagview.h"
#include "cpu.h"
#include "perf.h"
#include "hud_native.h"
#include <string>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <cstdlib>
#include <initializer_list>
static int bad;
static void ck(const char* n, bool ok) { bad += !ok; printf("%s %s\n", ok ? "PASS" : "FAIL", n); }
static BYTE* target(uint32_t site) { BYTE* c = (BYTE*)gBase + site; return c + 5 + *(int32_t*)(c + 1); }
// Escolha da reserva: rotinas nativas trocadas por versoes falsas, gravadas na copia de dados.
static CharItem gList[5]; static char gNames[5][64]; static const char* gNameTab[5]; static bool gLocked[5], gMissing[5];
static BYTE gMission[0x400], gGfg[0x2000], gInfo[0x200], gNet[0x100], gP1[0x400], gP2[0x400];
static FStr gTeam[2], gFoe[2];
static void put(uint32_t rva, void* fn) { BYTE* t = (BYTE*)gBase + rva; t[0] = 0x48; t[1] = 0xB8; memcpy(t + 2, &fn, 8); t[10] = 0xFF; t[11] = 0xE0; }
static Obj* fMission() { return (Obj*)gMission; }
static unsigned fFight(unsigned a) { return a; }
static int fUnlocked(void* c, int) { return !gLocked[(CharItem*)c - gList]; }
static int fInstalled(const char* n) { for (int i = 0; i < 5; ++i) if (!_stricmp(gNameTab[i] + 0x10, n)) return !gMissing[i]; return 0; }
static int fTrait(Obj*, const char*, const char*) { return 0; }
static int gAlloc;
static int fAdd(TArr* a, const FStr* v) { if (!a->data) { a->data = (FStr*)calloc(a->max = 16, sizeof(FStr)); ++gAlloc; } ++gAlloc; a->data[a->num].data = _strdup(v->data); a->data[a->num].num = v->num; return a->num++; }
static FStr S(const char* s) { int n = (int)strlen(s) + 1; return { (char*)s, n, n }; }
static bool pick(const char* lead, const char* foe, const char* want) {
    static int id; Obj* m = (Obj*)gMission; gTeam[0] = S(lead); gTeam[1] = {}; gFoe[0] = S(foe); gFoe[1] = {};
    m->at<int>(off::ObjId) = ++id; m->at<TArr>(off::MiPlayers) = { gTeam, 1, 2 }; m->at<TArr>(off::MiEnemies) = { gFoe, 1, 2 };
    if (hk::SetupFight(7) != 7) return false;
    const int n = m->at<TArr>(off::MiPlayers).num;
    return want ? n == 2 && !strcmp(gTeam[1].data, want) : n == 1;
}
static void Reserve() {
    const char* N[5] = { "None", "CHAR_SubZero_B", "CHAR_SubZero_A", "CHAR_Scorpion_A", "CHAR_Raiden_A" };
    for (int i = 0; i < 5; ++i) { strcpy_s(gNames[i] + 0x10, 48, N[i]); gNameTab[i] = gNames[i]; gList[i].name = { i, 0 }; }
    gList[2].parent = { 1, 0 };
    *(TArr*)(gBase + kRvaCharList) = { (FStr*)gList, 5, 5 }; *(TArr*)(gBase + kRvaNames) = { (FStr*)gNameTab, 5, 5 };
    *(void**)(gBase + kRvaGFG) = gGfg; *(void**)(gBase + kRvaGGameInfo) = gInfo; *(void**)(gBase + kRvaGOnline) = gNet;
    ((Obj*)gGfg)->at<void*>(off::GfgPlayers) = gP1; ((Obj*)gGfg)->at<void*>(off::GfgPlayers + 8) = gP2; ((Obj*)gGfg)->at<int>(off::GfgMode) = kModeVersus;
    put(nat::GetMission_rva, (void*)&fMission); put(nat::SetupFight_rva, (void*)&fFight); put(nat::IsUnlocked_rva, (void*)&fUnlocked);
    put(nat::IsAssetInstalled_rva, (void*)&fInstalled); put(nat::IsValidTrait_rva, (void*)&fTrait); put(nat::ArrAddCopy_rva, (void*)&fAdd);
    ck("reserva do INI liberada", pick("CHAR_Raiden_A", "CHAR_Scorpion_A", "CHAR_SubZero_B"));
    ck("revanche iniciada com a reserva traz o titular", pick("CHAR_SubZero_B", "CHAR_Scorpion_A", "CHAR_Raiden_A"));
    gLocked[1] = true; ck("traje bloqueado: usa outro liberado", pick("CHAR_Raiden_A", "CHAR_Scorpion_A", "CHAR_SubZero_A"));
    gMissing[2] = true; ck("lutador indisponivel: usa a alternativa", pick("CHAR_Raiden_A", "CHAR_SubZero_B", "CHAR_Scorpion_A"));
    gLocked[3] = true; ck("INI todo indisponivel: usa o rival", pick("CHAR_Raiden_A", "CHAR_Scorpion_A", "CHAR_Scorpion_A"));
    ck("rival igual ao titular: sem reserva", pick("CHAR_Raiden_A", "CHAR_Raiden_A", nullptr));
    ((Obj*)gInfo)->at<int>(off::GiOnline) = 1; gLocked[1] = gLocked[3] = false;
    ck("online: nunca prepara", pick("CHAR_Raiden_A", "CHAR_Scorpion_A", nullptr));
}
// ---- regras puras
static void Rules() {
    using namespace rules;
    const Member full{ true, 1.f, 1.f, false }, half{ true, .5f, 1.f, false }, big{ true, 1.f, 2.f, false }, none{}, ko{ true, kKoLife, 1.f, true }, zero{ true, 0.f, 1.f, false };
    ck("regra: primeiro KO nao decide", ByKnockout({ ko, full }, { half, none }) == kNobody && NeedsSubstitute({ ko, full }));
    ck("regra: dois KOs decidem para o P2", ByKnockout({ zero, ko }, { half, none }) == kSide2 && !NeedsSubstitute({ zero, ko }));
    ck("regra: KO do P2 decide para o P1", ByKnockout({ ko, full }, { zero, none }) == kSide1);
    ck("regra: ultimo membro pode morrer, o primeiro nao", HoldDeath(full) && !HoldDeath(ko) && !HoldDeath(none));
    ck("regra: tempo usa a soma da equipe", ByTime({ half, half }, { { true, .6f, 1.f, false }, none }) == kSide2 && ByTime({ full, half }, { { true, .6f, 1.f, false }, none }) == kSide1);
    ck("regra: tempo normaliza pela capacidade", ByTime({ big, none }, { half, none }) == kTieGame && ByTime({ big, full }, { { true, .6f, 1.f, false }, none }) == kSide1);
    ck("regra: abatido conta zero", ByTime({ full, ko }, { half, none }) == kTieGame && ByTime({ full, full }, { full, none }) == kTieGame);
    ck("regra: vale para 2 contra 2", ByKnockout({ ko, full }, { ko, half }) == kNobody && ByKnockout({ ko, full }, { ko, zero }) == kSide1 && ByKnockout({ zero, ko }, { zero, ko }) == kTieGame);
}
// ---- luta simulada: as rotinas nativas usadas pelo mod trocadas por versoes falsas com o efeito minimo
extern bool gFakeKey[2];
static BYTE gA[0xA000], gB[0xA000], gE[0xA000]; static bool gCan, gSwapped, gNoProc; static int gProcs, gSwaps, gNative, gEnds, gEnabled; static unsigned gRand;
static BYTE gD[0xA000]; static bool gHasD, gHasB = true, gHasE = true, gSwapped2, gFibers; static int gSwaps2, gTick, gLastSwapTick[2];
static void (*gProc)(); static void (*gProc2)(); static void (*gProc3)();
static Obj* D = (Obj*)gD;
static Obj *A = (Obj*)gA, *B = (Obj*)gB, *E = (Obj*)gE, *G = (Obj*)gGfg;
static float& life(Obj* c) { return c->at<float>(off::ChLife); }
static int& hold(Obj* c) { return c->at<int>(off::ChShouldRestore); }
static int f0(Obj*) { return 0; }
static int gCine; static int fCine() { return gCine; }
static void fTick() {}
static Obj* fActive(Obj* p, int) { return p == (Obj*)gP1 ? gSwapped ? B : A : !gHasE ? nullptr : gSwapped2 ? D : E; }
static Obj* fBackup(Obj* p, int) { return p == (Obj*)gP1 ? !gHasB ? nullptr : gSwapped ? A : B : !gHasD ? nullptr : gSwapped2 ? E : D; }
static int fCan(Obj*) { return gCan; }
static void* fProc(void (*f)(), int, unsigned, const char*, int) { ++gProcs; if (!gNoProc) (!gProc ? gProc : !gProc2 ? gProc2 : gProc3) = f; return gA; }
static struct { int side; wchar_t who[64], trait[64]; } gHudName; static int gHudCalls;
static void fHudName(int side, const wchar_t* w, const wchar_t* t) { ++gHudCalls; gHudName.side = side; wcscpy_s(gHudName.who, w); wcscpy_s(gHudName.trait, t); }
static const wchar_t* fWide(const char*, const char* k) { static wchar_t b[2][64]; static int i; wchar_t* o = b[i ^= 1]; int n = 0; for (; k[n]; ++n) o[n] = (unsigned char)k[n]; o[n] = 0; return o; }
static const char* piTrait(int i) { Obj* p = (Obj*)(i ? gP2 : gP1); return p->at<int>(off::PiNumTraits) == 1 ? p->at<TraitDef>(off::PiTrait0).name.data : "-"; }
static void fAddTrait(Obj* p, const char*, const char* n, unsigned) { int& k = p->at<int>(off::PiNumTraits); if (*n && k < 5) { char* t = _strdup(n); _strlwr_s(t, strlen(t) + 1); (&p->at<TraitDef>(off::PiTrait0))[k++].name = { t, (int)strlen(t) + 1, 99 }; } }
static void named(int side, const char* n) { ((Obj*)(side ? gP2 : gP1))->at<FStr>(off::PiCharName) = S(n); }
static void fTagSwap(int side, Obj*, unsigned, unsigned) {
    // Como no jogo: HUD com o personagem antigo, depois o novo em PLAYER_INFO, sem variacao.
    Obj* pi = (Obj*)(side ? gP2 : gP1); const FStr old = pi->at<FStr>(off::PiCharName); const FStr* team = side ? gFoe : gTeam; const FStr now = team[!(side ? gSwapped2 : gSwapped)];
    if (old.data) fHudName(!side, fWide("", old.data), *piTrait(side) == '-' ? L"" : fWide("", piTrait(side)));
    if (now.data) pi->at<FStr>(off::PiCharName) = now;
    pi->at<int>(off::PiNumTraits) = 0;
    if (side) { gSwapped2 = !gSwapped2; ++gSwaps2; } else { gSwapped = !gSwapped; ++gSwaps; }
    gLastSwapTick[side] = gTick; fActive((Obj*)(side ? gP2 : gP1), 0)->at<unsigned>(off::ChState) = gFibers ? kStTransition : 0;
}
static void fSetLife(Obj* c, float v) { life(c) = v; }
static void fHealth(Obj* c, void*) { c->at<float>(off::ChMaxLife) = 1.f; life(c) = 1.f; }
static void fEnable(Obj*) { ++gEnabled; }
static void fInvul(Obj* c, int n) { c->at<int>(0xA88) = n; }
static void fRing(Obj* c, unsigned on, unsigned i) { c->at<unsigned>(0xF20 + i * 8) = on ? 1u << 18 : 0; }
static void fVec(Vec3* v, Obj*) { *v = { 1.f, 2.f, 3.f }; }
static void fLoc(Obj*, Vec3* v) { *v = { 1.f, 2.f, 3.f }; }
static int fIndex(Obj*, unsigned, int) { return 1; }
static Obj* fScript(Obj*) { return A; }
static void fTie(Obj*) {}
static unsigned fRand(unsigned) { return gRand; }
static void fEnd(int, int, Obj*, Obj*, int, int, Obj*, Obj*) { ++gEnds; }
static void fNop(Obj*, unsigned, unsigned) {}
// Com gFibers cada processo roda numa fibra, como um MKProc: as duas trocas se intercalam de verdade.
static void* gMain; static struct Fib { void* h; int wake; bool end; void (*f)(); } gFib[6]; static Fib* gCur;
static void fSleep(int n) { if (gCur) { gCur->wake = n; SwitchToFiber(gMain); } }
static void WINAPI body(void* p) { Fib* f = (Fib*)p; f->f(); f->end = true; SwitchToFiber(gMain); }
static void spawn(void (*f)()) { for (Fib& x : gFib) if (!x.h) { x = { CreateFiber(0, body, &x), 0, false, f }; return; } ck("fibra livre", false); }
static int fWinner() { ++gNative; const bool x = life(fActive((Obj*)gP1, 0)) == 0.f, y = life(fActive((Obj*)gP2, 0)) == 0.f; return x && y ? 3 : x ? 2 : y ? 1 : 0; }
static void tick(int n = 1) {
    while (n--) {
        ++gTick; hk::MKProcDispatch();
        for (auto q : { &gProc, &gProc2, &gProc3 }) if (*q) { auto f = *q; *q = nullptr; if (gFibers) spawn(f); else f(); }
        for (Fib& x : gFib) if (x.h && --x.wake <= 0) { gCur = &x; SwitchToFiber(x.h); gCur = nullptr; if (x.end) { DeleteFiber(x.h); x = {}; } }
    }
}
static void hit(Obj* c, float d) { float& v = life(c); v -= d; if (v <= rules::kDeadLine) v = hold(c) ? c->at<float>(off::ChRestoreLife) : 0.f; }  // AdjustLifePrivate
struct Blow { float dmg; bool blocked; }; static int gCleans; static bool gHoldIn;
static int fReact(Obj* v, Obj*, void* p) { const Blow& b = *(const Blow*)p; gHoldIn = hold(v) != 0; hit(v, b.dmg); if (!b.blocked) { Obj* o = v->at<Obj*>(off::ChOwner); ++o->at<int>(off::PiComboHits); o->at<float>(off::PiComboDamage) += b.dmg; v->at<int>(off::ChReacting) = 1; } return 1; }
static void fDamage(Obj* v, float, float d, Obj*, int, unsigned, int, void*, int) { hit(v, d); }
static Obj* gPinned; static int gHeldTicks, gHolds; static bool gHeldOk;
static void fHoldV(Obj* c, int layer, int ticks, float f) { gPinned = c; gHeldTicks = ticks; ++gHolds; gHeldOk = layer == 0 && f > 0.f && f < .001f; }
static void fClean(Obj*, int, Obj*) { ++gCleans; }
static void strike(Obj* by, Obj* v, float d, bool blocked = false) { Blow b{ d, blocked }; hk::ReactionXfer(v, by, &b); }
static void calm() { for (Obj* c : { A, B, E, D }) c->at<int>(off::ChReacting) = 0; for (BYTE* p : { gP1, gP2 }) ((Obj*)p)->at<int>(off::PiComboHits) = 0; }
static int winner() { return hk::CheckForWinner(); }
static void round() {
    G->at<unsigned>(off::GfgFlags) = 0; G->at<int>(off::GfgTimer) = 90; G->at<int>(off::GfgAllowTie) = 0; gCan = true; gCine = 0; gNoProc = false;
    hk::SetupHealthA(A, nullptr); hk::SetupHealthB(E, nullptr); tick(500);                  // introducao: a luta ainda nao comecou
    G->at<unsigned>(off::GfgFlags) = kFightOn;
}
static void fight() { gSwapped = false; memset(gA, 0, sizeof gA); memset(gB, 0, sizeof gB); memset(gE, 0, sizeof gE); A->at<Obj*>(off::ChOwner) = B->at<Obj*>(off::ChOwner) = (Obj*)gP1; E->at<Obj*>(off::ChOwner) = (Obj*)gP2; pick("CHAR_Raiden_A", "CHAR_Scorpion_A", nullptr); round(); }
static bool press() { const int n = gSwaps; gFakeKey[0] = true; tick(125); return gSwaps == n + 1; }
static BYTE gDrone[0x200]; static int gResets, gHush; static Obj *gResetCh, *gHushCh;
static void level(float v) { ((Obj*)gDrone)->at<float>(off::DrLevel) = v; ((Obj*)gDrone)->at<float>(off::DrLevelOverride) = 3.4e38f; }
static Obj* fDrone(Obj*) { return (Obj*)gDrone; }
static void fReset(Obj* c) { ++gResets; gResetCh = c; }
static Obj* fEngine() { return G; }
static void fHush(Obj*, Obj* c) { ++gHush; gHushCh = c; }
static void Match() {
    put(nat::GetAIDrone_rva, (void*)&fDrone); put(nat::ResetDrone_rva, (void*)&fReset); put(nat::GetSoundEngine_rva, (void*)&fEngine); put(nat::CleanupSounds_rva, (void*)&fHush); level(15.f);
    ((Obj*)gInfo)->at<int>(off::GiOnline) = 0; G->at<int>(off::GfgState) = kStatePlay;
    put(nat::IsGamePaused_rva, (void*)&f0); put(nat::IsRoundOver_rva, (void*)&f0); put(nat::GetActive_rva, (void*)&fActive); put(nat::GetBackup_rva, (void*)&fBackup);
    put(nat::HasActiveAttack_rva, (void*)&f0); put(nat::ReactionXfer_rva, (void*)&fReact); put(nat::DamageMe_rva, (void*)&fDamage); put(nat::CleanupMoveObjects_rva, (void*)&fClean); put(nat::SetTimeDilation_rva, (void*)&fHoldV); put(nat::CanTagSwap_rva, (void*)&fCan); put(nat::ProcCreate_rva, (void*)&fProc); put(nat::MKProcDispatch_rva, (void*)&fTick);
    put(nat::AnyTwoPlayerAnim_rva, (void*)&fCine); put(nat::AnyCinema_rva, (void*)&fCine); put(nat::TagSwap_rva, (void*)&fTagSwap); put(nat::SetLife_rva, (void*)&fSetLife);
    put(nat::SetupHealth_rva, (void*)&fHealth); put(nat::EnableAllCommands_rva, (void*)&fEnable); put(nat::SetInvulnerable_rva, (void*)&fInvul); put(nat::SetRingOuts_rva, (void*)&fRing);
    put(nat::OffScreenPos_rva, (void*)&fVec); put(nat::GetLocation_rva, (void*)&fLoc); put(nat::GetFunctionIndex_rva, (void*)&fIndex); put(nat::FightEngineScript_rva, (void*)&fScript);
    put(nat::CheckForTie_rva, (void*)&fTie); put(nat::RandU0_rva, (void*)&fRand); put(nat::HandleEndOfRound_rva, (void*)&fEnd); put(nat::CheckForWinner_rva, (void*)&fWinner);
    put(nat::ProcSleep_rva, (void*)&fSleep); put(nat::MKString_rva, (void*)&fWide); put(nat::HudPlayerName_rva, (void*)&fHudName); put(nat::AddTrait_rva, (void*)&fAddTrait);
    for (uint32_t r : { nat::SetHidden_rva, nat::SetCollisions_rva, nat::SetOutOfPlayfield_rva, nat::SetFaceDirection_rva, nat::SetLocation_rva, nat::DisableAttacks_rva, nat::DisableMoveset_rva, nat::DisablePowerAttacks_rva }) put(r, (void*)&fNop);

    fight(); gFakeKey[0] = true; tick(59); ck("espera 1 s contado do inicio real da luta", gSwaps == 0);
    tick(1); ck("troca liberada em 60 ticks", gSwaps == 1);
    gFakeKey[0] = true; tick(47); ck("intervalo de 0,8 s", gSwaps == 1); tick(1); ck("nova troca em 48 ticks", gSwaps == 2);
    gCan = false; gFakeKey[0] = true; tick(119); gCan = true; const int s0 = gSwaps; tick(5); ck("pedido guardado por 2 s", gSwaps == s0 + 1);
    gCan = false; gFakeKey[0] = true; tick(130); gCan = true; const int s1 = gSwaps; tick(60); ck("pedido vencido nao dispara depois", gSwaps == s1);

    fight(); tick(60); life(B) = .7f; A->at<unsigned>(off::ChFlags) |= kMatchPoint; hit(A, 2.f);
    ck("KO do primeiro: sem morte nativa, sem fim de round", life(A) > 0.f && winner() == 0);
    gCan = false; int n = gSwaps; tick(100); ck("espera a reacao terminar; abatido intocavel", gSwaps == n && A->at<int>(0xA88) > 0 && winner() == 0);
    gFakeKey[0] = true; tick(5); gCan = true; tick(3);
    ck("parceiro entra uma unica vez e mantem a vida", gSwaps == n + 1 && gSwapped && life(B) == .7f);
    ck("protecao termina com o controle", B->at<int>(0xA88) == 0 && A->at<int>(0xA88) > 0);
    ck("marca de ultimo round e barra de vida acompanham", (B->at<unsigned>(off::ChFlags) & kMatchPoint) && !(A->at<unsigned>(off::ChFlags) & kMatchPoint) && B->at<float>(off::ChPrevLife) < 0.f);
    ck("troca manual para o abatido e bloqueada", !press() && gSwapped);
    ck("sobrevivente volta as regras de morte do jogo", !hold(B)); hit(B, 2.f); tick();
    ck("segundo KO encerra o round para o P2", life(B) == 0.f && winner() == 2 && winner() == 2);
    n = gSwaps; tick(300); ck("round encerrado: nenhuma troca", gSwaps == n);
    B->at<int>(off::ChRoundsLost) = 1; round();
    ck("round novo: vida cheia, ninguem abatido, derrotas da equipe", life(A) == 1.f && life(B) == 1.f && hold(A) && hold(B) && A->at<int>(off::ChRoundsLost) == 1);
    tick(60); ck("abatido volta a ser elegivel no round seguinte", press() && !gSwapped);

    fight(); tick(60); hit(A, 2.f); tick(5); n = gSwaps; const int e = gEnabled; hit(E, 2.f); gCan = false;
    ck("P2 cai: P1 vence", winner() == 1 && !hold(A) && !hold(B)); (void)e; tick(200); ck("sem troca depois da vitoria", gSwaps == n);
    fight(); tick(60); gCan = false; hit(A, 2.f); tick(5); hit(E, 2.f); n = gEnabled;
    ck("P2 cai antes da entrada: cancela e devolve o controle", winner() == 1 && gEnabled == n + 1 && A->at<int>(0xA88) == 0);

    fight(); tick(60); gCan = false; hit(A, 2.f); tick(600); ck("entrada impossivel: ainda esperando no limite", winner() == 0);
    tick(5); ck("limite estourado: round termina, sem travar", life(A) == 0.f && winner() == 2);
    fight(); tick(60); gCan = false; gCine = 1; hit(A, 2.f); tick(1500); ck("X-Ray longo nao consome o limite curto", winner() == 0);
    gCine = 0; gCan = true; n = gSwaps; tick(2); ck("entra assim que o X-Ray acaba", gSwaps == n + 1);
    fight(); tick(60); gNoProc = true; hit(A, 2.f); n = gProcs; tick(100); ck("processo perdido nao duplica a entrada", gProcs == n + 1);
    gNoProc = false; n = gSwaps; tick(400); ck("e a entrada e refeita uma vez", gSwaps == n + 1);
    fight(); tick(60); life(A) = 0.f; ck("vida zerada por script tambem chama o parceiro", winner() == 0 && life(A) > 0.f); n = gSwaps; tick(2); ck("e ele entra", gSwaps == n + 1);

    fight(); tick(60); life(A) = .2f; life(B) = 1.f; life(E) = .5f; G->at<int>(off::GfgTimer) = 0; n = gNative;
    ck("tempo: equipe 60% vence P2 50% mesmo com o ativo pior", winner() == 1 && life(E) == 0.f && gNative == n);
    fight(); tick(60); life(A) = .8f; life(B) = .1f; life(E) = .5f; G->at<int>(off::GfgTimer) = 0; ck("tempo: equipe 45% perde", winner() == 2 && life(A) == 0.f);
    fight(); tick(60); life(E) = 1.f; G->at<int>(off::GfgTimer) = 0; gRand = 1; ck("tempo: empate sorteia como o original (P2)", winner() == 2 && life(A) == 0.f);
    fight(); tick(60); G->at<int>(off::GfgTimer) = 0; gRand = 0; ck("tempo: empate sorteia como o original (P1)", winner() == 1 && life(E) == 0.f);
    fight(); tick(60); G->at<int>(off::GfgTimer) = 0; G->at<int>(off::GfgAllowTie) = 1; ck("tempo: round empatado quando o jogo permite", winner() == 3 && life(A) == 1.f && life(E) == 1.f);
    fight(); tick(60); life(E) = .4f; gCan = false; hit(A, 2.f); G->at<int>(off::GfgTimer) = 0; tick(3); ck("tempo acaba durante a entrada: espera", winner() == 0);
    gCan = true; tick(30); ck("e decide depois dela", gSwapped && winner() == 1);
    fight(); tick(60); G->at<unsigned>(off::GfgFlags) |= kTimerOff; G->at<int>(off::GfgTimer) = 0; ck("tempo infinito nunca decide", winner() == 0);

    static const BYTE stub[] = { 0x48,0x83,0xEC,0x78, 0x48,0x89,0x4C,0x24,0x60, 0x48,0x89,0x54,0x24,0x68, 0x41,0xFF,0xD0, 0x48,0x8B,0x44,0x24,0x68, 0x48,0x83,0xC4,0x78, 0xC3 };
    BYTE* x = (BYTE*)gBase + 0x1000; memcpy(x, stub, sizeof stub); auto frame = (Obj * (*)(Obj*, Obj*, void*)) x; void* via = target(0x498724);
    fight(); tick(60); ck("pilha de RunSubMission: sem troca, nada muda", frame(E, A, via) == A); press();
    ck("pilha: depois da troca aponta para o ativo", gSwapped && frame(E, A, via) == B);
    ck("pilha com conteudo desconhecido nao e tocada", frame(E, G, via) == G && frame(A, A, via) == A);
    n = gEnds; hk::HandleEndOfRound(1, 1, (Obj*)gP2, (Obj*)gP1, 0, 0, nullptr, nullptr); ck("fim da partida nao traz o abatido de volta", gEnds == n);
    hk::HandleEndOfRound(0, 0, (Obj*)gP2, (Obj*)gP1, 0, 0, nullptr, nullptr); ck("fim de round comum segue nativo", gEnds == n + 1);

    fight(); tick(60); gCan = false; hit(A, 2.f); tick(5); fight();
    ck("revanche zera KO, espera e pedidos", winner() == 0 && life(A) == 1.f && hold(A) && A->at<int>(0xA88) == 0); n = gSwaps; tick(200); ck("e nao ha troca herdada", gSwaps == n);
    fight(); G->at<int>(off::GfgMode) = 5; n = gNative; hk::SetupHealthA(A, nullptr); life(A) = 0.f; ck("outros modos: decisao nativa intacta", winner() == 2 && gNative == n + 1);
    n = gEnds; hk::HandleEndOfRound(1, 1, nullptr, nullptr, 0, 0, nullptr, nullptr); ck("outros modos: fim de partida nativo", gEnds == n + 1); G->at<int>(off::GfgMode) = kModeVersus;
}
// ---------------------------------------------------------------- 2 contra 2
static BYTE gBuckets[4][0x40]; static int gNumB; static bool gOrphan;
static char gSlotName[8][64]; static int gSlotFiles[8], gUnload[8], gFrees, gInit, gPoll; static bool gNoCreate, gTraits; static char gSeen[2][64];
static void fHeap(void*) { *(int*)(gBase + kRvaCharBlocks) = 3; }
static void addB(unsigned slot) { Obj* b = (Obj*)gBuckets[gNumB++]; memset(b, 0, 0x40); b->at<unsigned>(off::BuSlot) = slot; }
static void fPre(Obj*) { gNumB = 0; addB(2); addB(3); addB(6); }
static void* fBNew(unsigned n, unsigned, void*) { return n == 0x30 ? gBuckets[3] : nullptr; }
static Obj* fBInit(void* p, unsigned slot) { memset(p, 0, 0x40); ((Obj*)p)->at<unsigned>(off::BuSlot) = slot; return (Obj*)p; }
static void fBAdd(void* list, Obj*) { gOrphan = list != gGfg + off::GfgBuckets; ++gNumB; }
static Obj* fNext(Obj*, int pl) {                                              // preferido 2/3, senao o primeiro livre
    for (int pass = 0; pass < 2; ++pass) for (int i = 0; i < gNumB; ++i) { Obj* b = (Obj*)gBuckets[i]; if (!b->at<int>(off::BuInUse) && (pass || b->at<unsigned>(off::BuSlot) == 2u + pl)) return b; }
    return nullptr;
}
static unsigned take(int pl) { Obj* b = hk::NextBucket(G, pl); if (!b) return 0; b->at<int>(off::BuInUse) = 1; return b->at<unsigned>(off::BuSlot); }
static unsigned gSlotOf[4];                                                    // A, B, E, D
static void fStart1() { gPoll = 3; }
static int fTickCreate() { if (gPoll > 0 && --gPoll == 0 && !gNoCreate) { gSlotOf[1] = take(0); gHasB = gSlotOf[1] != 0; } return gPoll == 0; }
static void fInit() { ++gInit; }
static void fUnload(void*, unsigned slot) { ++gUnload[slot]; }
static void fDeclare(void*, unsigned slot, TArr* f, int a, int b, int c) { strcpy_s(gSlotName[slot], f->data[0].data); gSlotFiles[slot] = a == 1 && b == 0 && c == -1 ? f->num : -1; }
static FStr dup(const char* t) { ++gAlloc; const int n = (int)strlen(t) + 1; return { _strdup(t), n, n }; }
static FStr* fSA(FStr* o, const FStr* n) { char b[96]; sprintf_s(b, "%s_ScriptAssets", n->data); *o = dup(b); return o; }
static int fMove(TArr* a, FStr* v) { a->data[a->num] = *v; *v = {}; return a->num++; }
static TArr* fDis(TArr* a, const FStr*) { ++gAlloc; *a = { (FStr*)calloc(1, sizeof(FStr)), 1, 1 }; a->data[0] = dup("Gore"); return a; }
static void fWeap(const char*, TArr* a) { FStr w = dup("Weapon"); fMove(a, &w); }
static void fFree(Obj*, void* p) { ++gFrees; free(p); }
static int fTraitOk(Obj*, const char*, const char*) { return gTraits; }
static void fSetTrait(TraitDef* t, const char* pk, const char* nm, unsigned) { t->package = { _strdup(pk), 9, 9 }; t->name = { _strdup(nm), 9, 9 }; }
static void fSeen(Obj* c) { Obj* o = c->at<Obj*>(off::ChOwner); strcpy_s(gSeen[o == (Obj*)gP2], o->at<int>(off::PiNumTraits) ? o->at<TraitDef>(off::PiTrait0).name.data : "-"); }
static BYTE gMgr[16];
// Repete a sequencia de SetupFight: reservas, buckets, titulares, pacotes, reserva do P2 e, no fim, InitFightEngine.
static void load(const char* lead, const char* foe) {
    static int id = 100000; Obj* m = (Obj*)gMission; gTeam[0] = S(lead); gFoe[0] = S(foe); gTeam[1] = gFoe[1] = {}; named(0, lead); named(1, foe);
    m->at<int>(off::ObjId) = ++id; m->at<TArr>(off::MiPlayers) = { gTeam, 1, 2 }; m->at<TArr>(off::MiEnemies) = { gFoe, 1, 2 };
    gSwapped = gSwapped2 = gHasB = gHasD = gHasE = false; memset(gSlotName, 0, sizeof gSlotName); memset(gSlotFiles, 0, sizeof gSlotFiles); memset(gSlotOf, 0, sizeof gSlotOf);
    for (BYTE* c : { gA, gB, gE, gD }) memset(c, 0, 0xA000);
    A->at<Obj*>(off::ChOwner) = B->at<Obj*>(off::ChOwner) = (Obj*)gP1; E->at<Obj*>(off::ChOwner) = D->at<Obj*>(off::ChOwner) = (Obj*)gP2; B->at<int>(off::ChIsBackup) = D->at<int>(off::ChIsBackup) = 1;
    hk::SetupFight(1); hk::GameInitPreLoad(G);
    const bool two = m->at<TArr>(off::MiEnemies).num > 1, one = m->at<TArr>(off::MiPlayers).num > 1;
    static FStr list[16]; TArr files{ list, 1, 16 }; list[0] = S(two ? gFoe[1].data : one ? gTeam[1].data : "");
    if (two || one) hk::DeclareSlotFiles(gMgr, 6, &files, 1, 0, -1);
    put(nat::GetActive_rva, (void*)+[](Obj*, int) -> Obj* { return nullptr; }); gSlotOf[0] = take(0); gSlotOf[2] = take(1);
    put(nat::GetActive_rva, (void*)&fActive); gHasE = true;
    if (two) { gSlotOf[3] = take(1); gHasD = gSlotOf[3] != 0; } else if (one) { gSlotOf[1] = take(0); gHasB = gSlotOf[1] != 0; }
    hk::InitFightEngine();
}
static void settle() {                                                         // solta quem esta na animacao de entrada
    for (Obj* c : { A, B, D, E }) if (c->at<unsigned>(off::ChState) == kStTransition) c->at<unsigned>(off::ChState) = 0;
}
static void run(int n) { while (n--) { tick(); if (n % 20 == 0) settle(); } }
static void go() { round(); run(60); gSwaps = gSwaps2 = 0; }
static void duo() { load("CHAR_Raiden_A", "CHAR_Scorpion_A"); go(); }
static int fWinsP(Obj* s) { return s->at<int>(off::SmPlayerWins); }
static int fWinsE(Obj* s) { return s->at<int>(off::SmEnemyWins); }
static bool wins(int p, int e, int wp, int we) {                               // como RunSubMission: le os dois no inicio da partida
    static BYTE sub[0x400]; Obj* s = (Obj*)sub; s->at<int>(off::SmPlayerWins) = p; s->at<int>(off::SmEnemyWins) = e; s->at<int>(0x258) = s->at<int>(0x25C) = 2;
    const int a = hk::PlayerWinsRequired(s), b = hk::EnemyWinsRequired(s);
    return a == wp && b == we && s->at<int>(off::SmPlayerWins) == wp && s->at<int>(off::SmEnemyWins) == we && s->at<int>(0x258) == 2 && s->at<int>(0x25C) == 2;
}
static unsigned gSkip, gSkipSys; static void fSkip(unsigned on, unsigned sys) { gSkip = on; gSkipSys = sys; }
static unsigned skip(unsigned on) { gSkip = 99; gSkipSys = 0; hk::FrameSkipping(on, 8); return gSkipSys == 8 ? gSkip : 99; }
static void Duo() {
    put(nat::FrameSkipping_rva, (void*)&fSkip);
    put(nat::PlayerWinsRequired_rva, (void*)&fWinsP); put(nat::EnemyWinsRequired_rva, (void*)&fWinsE);
    static void* vt[8] = { 0,0,0,0,0,0,(void*)&fFree,0 }; static void** mal = vt; *(void**)(gBase + kRvaGMalloc) = &mal;
    put(nat::SetHeapBlockCounts_rva, (void*)&fHeap); put(nat::GameInitPreLoad_rva, (void*)&fPre); put(nat::BucketNew_rva, (void*)&fBNew); put(nat::BucketInit_rva, (void*)&fBInit); put(nat::ListAdd_rva, (void*)&fBAdd);
    put(nat::NextBucket_rva, (void*)&fNext); put(nat::StartBackup1_rva, (void*)&fStart1); put(nat::TickCreate_rva, (void*)&fTickCreate); put(nat::InitFightEngine_rva, (void*)&fInit); put(nat::UnloadSlot_rva, (void*)&fUnload);
    put(nat::DeclareSlotFiles_rva, (void*)&fDeclare); put(nat::ScriptAssetName_rva, (void*)&fSA); put(nat::ArrAddMove_rva, (void*)&fMove); put(nat::DismemberNames_rva, (void*)&fDis); put(nat::GatherWeapons_rva, (void*)&fWeap);
    put(nat::IsValidTrait_rva, (void*)&fTraitOk); put(nat::SetTrait_rva, (void*)&fSetTrait); put(nat::SetupActiveTraits_rva, (void*)&fSeen);
    int& blocks = *(int*)(gBase + kRvaCharBlocks); int& online = ((Obj*)gInfo)->at<int>(off::GiOnline);
    gMissing[2] = gLocked[1] = gLocked[3] = false; for (int i = 0; i < 5; ++i) gLocked[i] = gMissing[i] = false; G->at<int>(off::GfgState) = kStatePlay;
    gMain = ConvertThreadToFiber(nullptr); gFibers = true;

    online = 0; const bool on60 = gCfg.xray60 && skip(1) == 0 && skip(0) == 0; gCfg.xray60 = 0; const bool on30 = skip(1) == 1; gCfg.xray60 = 1;
    online = 1; ck("X-Ray: 60 com a opcao, 30 sem ela e 30 online", on60 && on30 && skip(1) == 1); online = 0;
    hk::SetHeapBlockCounts(nullptr); ck("heap: 4 lutadores no 2v2", blocks == 4);
    gCfg.twoVsTwo = false; hk::SetHeapBlockCounts(nullptr); ck("heap: 2v1 mantem 3", blocks == 3); gCfg.twoVsTwo = true;
    online = 1; hk::SetHeapBlockCounts(nullptr); ck("heap: online mantem 3", blocks == 3);
    load("CHAR_Raiden_A", "CHAR_Scorpion_A"); ck("online: nenhuma equipe, nenhum bucket extra", !gTeam[1].data && !gFoe[1].data && gNumB == 3); online = 0;

    load("CHAR_Raiden_A", "CHAR_Scorpion_A"); ck("2v2: uma partida decide, rounds intactos (Finish Him)", wins(2, 2, 1, 1));
    G->at<int>(off::GfgMode) = 5; ck("outros modos: torre em fila mantem as partidas do jogo", wins(3, 1, 3, 1)); G->at<int>(off::GfgMode) = kModeVersus;
    gCfg.twoVsTwo = false; load("CHAR_Raiden_A", "CHAR_Scorpion_A"); ck("2v1: derrota do P1 tambem encerra a partida", wins(1, 2, 1, 1)); gCfg.twoVsTwo = true;
    gTraits = true; load("CHAR_Raiden_A", "CHAR_Scorpion_A");
    ck("equipes: reserva certa em cada lado", !strcmp(gTeam[1].data, "CHAR_SubZero_B") && !strcmp(gFoe[1].data, "CHAR_Raiden_A"));
    ck("quarto bucket entra na lista nativa", gNumB == 4 && !gOrphan);
    ck("quatro slots independentes: 2, 3, 6 e 4", gSlotOf[0] == 2 && gSlotOf[2] == 3 && gSlotOf[1] == 6 && gSlotOf[3] == 4);
    ck("cada slot recebe os pacotes do seu lutador", !strcmp(gSlotName[6], "CHAR_SubZero_B") && !strcmp(gSlotName[4], "CHAR_Raiden_A") && gSlotFiles[6] == 5 && gSlotFiles[4] == 5);
    TraitDef lead{ S("PK"), S("LEAD"), 0, 1 };
    for (BYTE* p : { gP1, gP2 }) { ((Obj*)p)->at<TraitDef>(off::PiTrait0) = lead; ((Obj*)p)->at<int>(off::PiNumTraits) = 1; }
    hk::SetupActiveTraits(D); hk::SetupActiveTraits(B); const bool tr = !strcmp(gSeen[0], "TRAIT_Subzero1") && !strcmp(gSeen[1], "TRAIT_Raiden1");
    hk::SetupActiveTraits(A); hk::SetupActiveTraits(E); ck("variacao de cada reserva sem afetar os titulares", tr && !strcmp(gSeen[0], "LEAD") && !strcmp(gSeen[1], "LEAD"));
    gTraits = false; { const int a = gAlloc, f = gFrees; load("CHAR_Raiden_A", "CHAR_Scorpion_A"); printf("     liberacoes: %d\n", gFrees - f); ck("lista propria de pacotes liberada (vetor, 4 textos e 2 vetores auxiliares)", gFrees - f == 7 && gAlloc - a > 7); }
    int u = gUnload[4]; hk::UnloadSlot(gMgr, 6); hk::UnloadSlot(gMgr, 6); ck("saida da luta libera o slot extra uma vez", gUnload[4] == u + 1);

    {
        auto hud = [](int side, const wchar_t* w, const wchar_t* t) { return gHudName.side == side && !wcscmp(gHudName.who, w) && !wcscmp(gHudName.trait, t); };
        for (BYTE* p : { gP1, gP2 }) ((Obj*)p)->at<int>(off::PiNumTraits) = 0;
        fAddTrait((Obj*)gP1, "", "TRAIT_Raiden3", 1); fAddTrait((Obj*)gP2, "", "TRAIT_Scorpion2", 1); gTraits = true; duo();
        gFakeKey[0] = true; run(60); ck("HUD do jogo: 1a troca mostra a reserva e a variacao dela", gSwaps == 1 && hud(1, L"CHAR_SubZero_B", L"trait_subzero1"));
        ck("e o jogador passa a ter essa variacao (lista de golpes)", !strcmp(piTrait(0), "trait_subzero1") && !strcmp(piTrait(1), "trait_scorpion2"));
        gFakeKey[0] = true; run(60); ck("HUD do jogo: volta mostra o titular e a variacao dele", gSwaps == 2 && hud(1, L"CHAR_Raiden_A", L"trait_raiden3") && !strcmp(piTrait(0), "trait_raiden3"));
        gFakeKey[0] = true; run(60); ck("HUD do jogo: 3a troca, de novo a reserva", gSwaps == 3 && hud(1, L"CHAR_SubZero_B", L"trait_subzero1"));
        hit(E, 2.f); run(90); ck("HUD do jogo: entrada automatica do P2, no lado do P2", gSwaps2 == 1 && hud(0, L"CHAR_Raiden_A", L"trait_raiden1") && !strcmp(piTrait(0), "trait_subzero1"));
        load("CHAR_SubZero_B", "CHAR_Scorpion_A"); ck("revanche com a reserva em campo: titular de volta como reserva", !strcmp(gTeam[1].data, "CHAR_Raiden_A")); go();
        gFakeKey[0] = true; run(60); const bool back = hud(1, L"CHAR_Raiden_A", L"trait_raiden3"); gFakeKey[0] = true; run(60); ck("e as duas variacoes seguem certas", back && hud(1, L"CHAR_SubZero_B", L"trait_subzero1"));
        for (BYTE* p : { gP1, gP2 }) ((Obj*)p)->at<int>(off::PiNumTraits) = 0;
        ForgetLeads(); gTraits = false; duo(); gFakeKey[0] = true; run(60); ck("sem variacao: so o nome, sem texto velho", hud(1, L"CHAR_SubZero_B", L"") && !strcmp(piTrait(0), "-"));
        ForgetLeads();
    }
    duo(); gFakeKey[0] = true; run(30); ck("comando do P1 troca so o P1", gSwaps == 1 && gSwaps2 == 0);
    run(60); gFakeKey[1] = true; run(30); ck("comando do P2 troca so o P2", gSwaps == 1 && gSwaps2 == 1);
    life(D) = .4f; life(E) = .7f; life(A) = .3f; life(B) = .9f; run(60); gFakeKey[1] = true; run(60); ck("vida individual preservada nas quatro trocas", gSwaps2 == 2 && life(D) == .4f && life(E) == .7f && life(A) == .3f && life(B) == .9f);
    for (int k = 0; k < 6; ++k) { duo(); if (k & 1) tick(); gFakeKey[0] = gFakeKey[1] = true; tick(3); const int both = gSwaps + gSwaps2; run(60); const int d = abs(gLastSwapTick[0] - gLastSwapTick[1]);
        if (k == 5 || both != 1 || gSwaps != 1 || gSwaps2 != 1 || d < 6 || d > 8) { ck("trocas simultaneas: as duas ocorrem, separadas por 6 ticks", both == 1 && gSwaps == 1 && gSwaps2 == 1 && d >= 6 && d <= 8); break; } }
    ck("e se intercalam: ambos os lutadores liberados", B->at<int>(0xA88) == 0 && D->at<int>(0xA88) == 0 && A->at<int>(0xA88) > 0 && E->at<int>(0xA88) > 0);

    BYTE p0[0x300]{}, p1[0x300]{}; int i = 0; for (BYTE* p : { p0, p1 }) { Obj* o = (Obj*)p; o->at<int>(0) = i++; for (int k = 0; k < 16; ++k) o->at<unsigned>(off::GpSwitchMap + k * 4) = 1u << k; }
    ((Obj*)gP1)->at<void*>(off::PiGamepad) = p0; ((Obj*)gP2)->at<void*>(off::PiGamepad) = p1; duo();
    ((Obj*)p1)->at<unsigned>(off::GpButtons) = 0x800; run(90); ck("R3 do controle do P2 troca so o P2, uma vez por aperto", gSwaps == 0 && gSwaps2 == 1);
    ((Obj*)p0)->at<unsigned>(off::GpButtons) = 0x400; run(30); ck("outro botao nao troca", gSwaps == 0); ((Obj*)p0)->at<unsigned>(off::GpButtons) = 0x800; run(30); ck("R3 do P1 troca so o P1", gSwaps == 1 && gSwaps2 == 1);
    ((Obj*)p0)->at<unsigned>(off::GpButtons) = ((Obj*)p1)->at<unsigned>(off::GpButtons) = 0;
    ((Obj*)p1)->at<int>(0) = 9; ((Obj*)p1)->at<unsigned>(off::GpFlags) = 8; duo(); life(E) = .2f; run(700); ck("CPU desligada por padrao: nao troca sozinha", gSwaps2 == 0);
    gCfg.cpuSwap = true; duo(); life(E) = .05f; gResets = 0; run(400); ck("CPU ligada: troca uma vez com pouca vida", gSwaps2 == 1 && gSwaps == 0); ck("e a CPU recebe os golpes de quem entrou", gResets == 1 && gResetCh == D);
    ((Obj*)p1)->at<int>(0) = 1; ((Obj*)p1)->at<unsigned>(off::GpFlags) = 1; duo(); life(E) = .2f; run(700); ck("jogador humano nunca e trocado pela CPU", gSwaps2 == 0); gCfg.cpuSwap = false;
    ((Obj*)gP1)->at<void*>(off::PiGamepad) = ((Obj*)gP2)->at<void*>(off::PiGamepad) = nullptr;

    duo(); hit(E, 2.f); ck("KO do primeiro do P2 nao encerra o round", winner() == 0 && life(E) > 0.f); run(60); ck("parceiro do P2 entra sozinho", gSwaps2 == 1 && gSwapped2 && gSwaps == 0);
    gFakeKey[1] = true; run(130); ck("P2 nao volta ao abatido", gSwaps2 == 1); gFakeKey[0] = true; run(60); ck("e o P1 continua trocando", gSwaps == 1);
    hit(D, 2.f); ck("segundo KO do P2: P1 vence", winner() == 1);
    duo(); hit(A, 2.f); hit(E, 2.f); ck("KO simultaneo dos primeiros: ninguem vence", winner() == 0); run(90); ck("e os dois parceiros entram", gSwaps == 1 && gSwaps2 == 1 && gSwapped && gSwapped2 && winner() == 0);
    hit(B, 2.f); hit(D, 2.f); ck("KO simultaneo dos ultimos: empate nativo", winner() == 3);
    duo(); gFakeKey[0] = true; tick(4); hit(E, 2.f); tick(3); ck("KO do P2 durante a entrada do P1: round segue", gSwaps == 1 && winner() == 0); run(90); ck("e as duas entradas terminam", gSwaps == 1 && gSwaps2 == 1 && B->at<int>(0xA88) == 0 && D->at<int>(0xA88) == 0);
    duo(); gFakeKey[1] = true; tick(4); hit(D, 2.f); ck("quem acabou de entrar tambem e protegido", winner() == 0 && life(D) > 0.f); run(200); ck("KO durante a propria entrada traz o parceiro de volta", gSwaps2 == 2 && !gSwapped2 && winner() == 0);
    duo(); hit(A, 2.f); run(90); gFakeKey[1] = true; tick(4); hit(B, 2.f); ck("round acaba durante a entrada do P2", winner() == 2); const int q = gSwaps + gSwaps2; run(200); ck("sem troca depois do fim", gSwaps + gSwaps2 == q && D->at<int>(0xA88) == 0);

    duo(); life(A) = 1.f; life(B) = .2f; life(E) = .5f; life(D) = .6f; G->at<int>(off::GfgTimer) = 0; ck("tempo: P1 60% vence P2 55%", winner() == 1 && life(E) == 0.f);
    duo(); life(A) = 1.f; life(B) = .2f; life(E) = .6f; life(D) = .7f; G->at<int>(off::GfgTimer) = 0; ck("tempo: P2 65% vence P1 60%", winner() == 2 && life(A) == 0.f);
    duo(); hit(E, 2.f); run(60); life(A) = life(B) = .45f; G->at<int>(off::GfgTimer) = 0; ck("tempo: abatido do P2 conta zero", winner() == 2); 
    duo(); hit(E, 2.f); run(60); hit(D, 2.f); winner(); D->at<int>(off::ChRoundsLost) = 1; round();
    ck("round novo: quatro com vida cheia e ninguem abatido", life(A) == 1.f && life(B) == 1.f && life(E) == 1.f && life(D) == 1.f && hold(A) && hold(B) && hold(E) && hold(D) && E->at<int>(off::ChRoundsLost) == 1 && A->at<int>(off::ChRoundsLost) == 0);
    gSwaps2 = 0; run(60); gFakeKey[1] = true; run(60); ck("abatido do P2 volta a ser elegivel", gSwaps2 == 1 && !gSwapped2);
    void* via = target(0x498724); auto frame = (Obj * (*)(Obj*, Obj*, void*)) ((BYTE*)gBase + 0x1000); duo(); gFakeKey[0] = gFakeKey[1] = true; run(60);
    ck("pilha de RunSubMission acompanha a troca do P1", gSwapped && gSwapped2 && frame(E, A, via) == B);
    BYTE* y = (BYTE*)gBase + 0x1040; memcpy(y, (BYTE*)gBase + 0x1000, 32); y[21] = 0x60; auto frame2 = (Obj * (*)(Obj*, Obj*, void*)) y;   // devolve o do P2
    ck("e a do P2", frame2(E, A, via) == D && frame2(D, B, via) == D);
    int n = gEnds; hk::HandleEndOfRound(1, 1, (Obj*)gP1, (Obj*)gP2, 0, 0, nullptr, nullptr); ck("fim da partida nao traz abatido do P2", gEnds == n);

    duo(); hit(A, 2.f); hit(E, 2.f); tick(2); for (Fib& x : gFib) if (x.h) { DeleteFiber(x.h); x = {}; } gProc = gProc2 = nullptr;
    load("CHAR_SubZero_B", "CHAR_Raiden_A"); ck("revanche iniciada com as reservas devolve os dois titulares", !strcmp(gTeam[1].data, "CHAR_Raiden_A") && !strcmp(gFoe[1].data, "CHAR_Scorpion_A"));
    go(); run(200); ck("e nao herda KO, pedido nem troca", gSwaps == 0 && gSwaps2 == 0 && winner() == 0 && life(A) == 1.f && life(E) == 1.f); gFakeKey[0] = gFakeKey[1] = true; run(60); ck("e as duas equipes trocam", gSwaps == 1 && gSwaps2 == 1);

    gNoCreate = true; n = gInit; load("CHAR_Raiden_A", "CHAR_Scorpion_A"); ck("falha ao criar a reserva do P1 nao trava o carregamento", gInit == n + 1 && !gHasB && gHasD); go(); gFakeKey[0] = gFakeKey[1] = true; run(60);
    ck("e so o P2 fica com dupla", gSwaps == 0 && gSwaps2 == 1); hit(A, 2.f); ck("e o KO do P1 encerra o round", winner() == 2); gNoCreate = false;

    duo(); u = gUnload[4]; gCfg.twoVsTwo = false; load("CHAR_Raiden_A", "CHAR_Scorpion_A");
    ck("2v2 para 2v1: slot extra liberado, reserva no slot nativo 6", gUnload[4] == u + 1 && gNumB == 3 && gSlotOf[1] == 6 && !gSlotOf[3] && !strcmp(gSlotName[6], "CHAR_SubZero_B") && !gSlotFiles[4] && !gFoe[1].data);
    go(); gFakeKey[0] = gFakeKey[1] = true; run(60); ck("2v1: F7 nao faz nada", gSwaps == 1 && gSwaps2 == 0); hit(E, 2.f); ck("2v1: KO do P2 encerra o round", winner() == 1);
    gCfg.twoVsTwo = true; gFibers = false;
}
// ---------------------------------------------------------------- interface
static const char* const kT[3][3] = { { "TRAIT_Subzero1", "TRAIT_Subzero2", "TRAIT_Subzero3" }, { "TRAIT_Scorpion1", "TRAIT_Scorpion2", "TRAIT_Scorpion3" }, { "TRAIT_Raiden1", "TRAIT_Raiden2", "TRAIT_Raiden3" } };
static unsigned fHas(const char* s, const char* k) { return !strcmp(s, "PlayerSelect") && (!strcmp(k, "CHAR_SubZero_B") || !strcmp(k, "CHAR_Scorpion_A") || !strcmp(k, "CHAR_Raiden_A") || !strcmp(k, "CHAR_SubZero_A") || !strcmp(k, "TRAIT_Raiden2")); }
static const wchar_t* fStr(const char*, const char* k) { return !strcmp(k, "CHAR_SubZero_B") ? L"Sub-Zero" : !strcmp(k, "CHAR_SubZero_A") ? L"Klassic" : !strcmp(k, "CHAR_Scorpion_A") ? L"Scorpion" : !strcmp(k, "TRAIT_Raiden2") ? L"Trov\u00E3o" : L"Raiden"; }
static const char* fCost(Obj*, int, const char* f, unsigned i, unsigned) { for (int k = 1; k < 5; ++k) if ((!strcmp(gNameTab[k] + 16, f) || (gList[k].parent.index > 0 && !strcmp(gNameTab[gList[k].parent.index] + 16, f))) && !gLocked[k] && !i--) return gNameTab[k] + 16; return nullptr; }
static unsigned fNumCost(Obj* g, int p, const char* f, unsigned u) { unsigned n = 0; while (fCost(g, p, f, n, u)) ++n; return n; }
static int fNoTrait(Obj*, const char*, const char* t) { return *t != 0; }
static BYTE gPad[2][0x300]; static unsigned gHeld[2];
static void fPads() { for (int i = 0; i < 2; ++i) for (int k = 0; k < 4; ++k) ((Obj*)gPad[i])->at<unsigned>(off::GpButtons + k * 4) = gHeld[i]; }
static unsigned seen(int i) { return ((Obj*)gPad[i])->at<unsigned>(off::GpButtons); }        // o que os scripts do jogo receberiam
static void frame(int n = 1) { while (n--) hk::UpdateControllers(); }
static void tap(int i, unsigned b) { gHeld[i] = b; frame(); gHeld[i] = 0; frame(2); }
static ui::PanelView view(int i) { return ui::Latest().panel[i]; }
static bool val(int i, int r, const wchar_t* w) { const auto v = view(i); return r < v.rows && !wcscmp(v.row[r].value, w); }
static Obj* fNav(Obj* s, void*, int, int) { return s; } static void fGone(Obj*) {}
// ---------------------------------------------------------------- HUD nativo: filme Scaleform de mentira, com a mesma tabela virtual
struct Node { char name[24], cls[64], label[24]; wchar_t text[32]; int parent, frame, plays; double x, y, sx, sy, alpha; bool visible, dead; };
static Node gN[256]; static int gNodes, gRefs, gCalls, gFailCls, gQueued, gRunNow; static void* gGfxVt[48]; static struct { void** vt; } gGfx; static bool gBoom, gHold; static Obj* gQ[8]; static BYTE gHudObj[0x1ac0], gTopObj[0x40], gScreen[2][0x160], gFgMovie[0x100], gMovieA[8], gMovieB[8]; static Obj* gLive;
struct GV { uint64_t l[2]; void* api; unsigned type, p; void* data; uint64_t aux; };
static int kid(int p, const char* n) { for (int i = 0; i < gNodes; ++i) if (!gN[i].dead && gN[i].parent == p && !strcmp(gN[i].name, n)) return i; return -1; }
static int node(int p, const char* n, const char* cls = "") { Node& o = gN[gNodes]; o = {}; strcpy_s(o.name, n); strcpy_s(o.cls, cls); o.parent = p; o.sx = o.sy = o.alpha = 100; o.visible = true; o.frame = 1; return gNodes++; }
static void grow(int p, const char* c) {                                       // filhos das pecas, como em ui_i_FightHUD_Health
    if (strstr(c, "HealthBar_4")) { const int s = node(p, "showHealth"); node(s, "phantomHealth"); node(node(s, "physicalHealth"), "hitFlash"); node(s, "endCap"); }
    else if (strstr(c, "Text_")) node(p, "text"); else if (strstr(c, "Stamina")) node(node(p, "vis"), "flash");
}
static bool give(GV* v, int i) { if (i < 0) { v->type = 0; return true; } v->api = &gGfx; v->type = 0x4A; v->data = &gN[i]; ++gRefs; return true; }
static int idx(void* d) { ++gCalls; return (int)((Node*)d - gN); }
static void xRel(void*, GV*, void*) { --gRefs; }
static bool xGet(void*, void* d, const char* n, GV* o, bool) { if (gBoom) *(volatile int*)8 = 1; return give(o, kid(idx(d), n)); }
static bool xInfoG(void*, void* d, BYTE* o) { Node& n = gN[idx(d)]; double* v = (double*)o; v[0] = n.x; v[1] = n.y; v[3] = n.sx; v[4] = n.sy; v[5] = n.alpha; o[0xD6] = n.visible; return ((float*)(o + 0x60))[0] == 1.f; }
static bool xInfoS(void*, void* d, BYTE* o) { Node& n = gN[idx(d)]; double* v = (double*)o; const unsigned f = *(unsigned short*)(o + 0xD4); if (f & 1) n.x = v[0]; if (f & 2) n.y = v[1]; if (f & 8) n.sx = v[3]; if (f & 16) n.sy = v[4]; if (f & 32) n.alpha = v[5]; if (f & 64) n.visible = o[0xD6] != 0; return true; }
static bool xText(void*, void* d, const wchar_t* t, bool html) { wcscpy_s(gN[idx(d)].text, t); return !html; }
static bool xEmpty(void*, void* d, GV* o, const char* n, int depth) { return depth == -1 && give(o, node(idx(d), n)); }
static bool xAttach(void*, void* d, GV* o, const char* c, const char* n, int depth, const void* init) { if (depth != -1 || init || (gFailCls && strstr(c, "Stamina"))) return false; const int i = node(idx(d), n, c); grow(i, c); return give(o, i); }
static bool xFrame(void*, void* d, unsigned f, bool stop) { gN[idx(d)].frame = (int)f; return stop; }
static bool xLabel(void*, void* d, const char* l, bool) { Node& n = gN[idx(d)]; strcpy_s(n.label, l); ++n.plays; return true; }
static bool fVar(Obj*, void* o, const char* path) { char b[64]; strcpy_s(b, path); int at = 0; char* c; char* t = strtok_s(b, ".", &c); if (!t || strcmp(t, "_root")) { ((GV*)o)->type = 0; return false; }   // como GetASVariableAtPath: sem a raiz no caminho nao acha
    for (t = strtok_s(nullptr, ".", &c); t && at >= 0; t = strtok_s(nullptr, ".", &c)) at = kid(at, t); return give((GV*)o, at); }
static void run1(Obj* impl) { ((void (*)(Obj*))impl->at<void**>(0)[2])(impl); ((void (*)(Obj*, bool))impl->at<void**>(0)[4])(impl, true); }
static void fQueue(void* fn, int now) { Obj* impl = ((Obj**)fn)[3]; if (now) { ++gRunNow; ((void (*)(Obj*))impl->at<void**>(0)[2])(impl); return; } Obj* c = ((Obj * (*)(Obj*, void*))impl->at<void**>(0)[0])(impl, nullptr); if (gQueued < 8) gQ[gQueued++] = c; }
static DWORD WINAPI worker(void*) { for (int i = 0; i < gQueued; ++i) run1(gQ[i]); gQueued = 0; return 0; }
static void flush() { HANDLE t = CreateThread(nullptr, 0, worker, nullptr, 0, nullptr); WaitForSingleObject(t, INFINITE); CloseHandle(t); }        // a fila do jogo tambem roda em outra thread
static void hrun(int n) { while (n--) { run(1); if (!gHold) flush(); } }
static void movie(BYTE* m) { gNodes = 0; const int t = node(node(-1, "root"), "top"); for (const char* h : { "left", "right" }) { const int p = node(t, h); static const struct { const char* n; double y; } k[] = { { "stamina", 15 }, { "traitName", -150.45 }, { "trait", 5.05 }, { "playerName", -122.45 }, { "modifiers", 44.55 }, { "wins", 36.6 }, { "winLoss", 94.55 } }; for (auto& e : k) gN[node(p, e.n)].y = e.y; }
    { const int l = node(t, "interactLeft"), r = node(t, "interactRight"); gN[l].y = gN[r].y = 35.5; } gN[node(t, "roundTimer")].y = -2; gLive = (Obj*)m; ((Obj*)gScreen[0])->at<Obj*>(off::UsMovie) = gLive; }
static int box(int side) { return kid(kid(kid(0, "top"), side ? "right" : "left"), "mkxtag"); }
static Node& at(int side, const char* path) { static Node none; char b[64]; strcpy_s(b, path); int i = box(side); char* c; for (char* t = strtok_s(b, ".", &c); t && i >= 0; t = strtok_s(nullptr, ".", &c)) i = kid(i, t); none = {}; return i < 0 ? none : gN[i]; }
static double natY(int side, const char* n) { return gN[kid(kid(kid(0, "top"), side ? "right" : "left"), n)].y; }
static bool moved(int side, double by) { return fabs(natY(side, "stamina") - 15 - by) < .01 && fabs(natY(side, "traitName") + 150.45 - by) < .01 && fabs(natY(side, "trait") - 5.05 - by) < .01 && fabs(natY(side, "playerName") + 122.45 - by) < .01 && fabs(gN[kid(kid(0, "top"), side ? "interactRight" : "interactLeft")].y - 35.5 - by) < .01 && gN[kid(kid(0, "top"), "roundTimer")].y == -2; }
static int copies(const char* n) { int c = 0; for (int i = 0; i < gNodes; ++i) c += !gN[i].dead && !strcmp(gN[i].name, n); return c; }
static bool has(int side, const wchar_t* t) { return wcsncmp(at(side, "linha.text").text, t, wcslen(t)) == 0; }
static Obj* fScr(Obj* o) { return o == (Obj*)gTopObj ? (Obj*)gScreen[0] : o == (Obj*)gHudObj ? (Obj*)gScreen[1] : nullptr; }
static ui::FightHud look() { ui::FightHud h{}; FightView(h); return h; }
static void NativeHud() {
    static const struct { int slot; void* f; } k[] = { { 0x10, (void*)&xRel }, { 0x20, (void*)&xGet }, { 0xC0, (void*)&xInfoG }, { 0xC8, (void*)&xInfoS }, { 0x110, (void*)&xText }, { 0x120, (void*)&xEmpty }, { 0x128, (void*)&xAttach }, { 0x130, (void*)&xFrame }, { 0x138, (void*)&xLabel } };
    for (auto& e : k) gGfxVt[e.slot / 8] = e.f; gGfx.vt = gGfxVt;
    put(nat::EnqueueScaleform_rva, (void*)&fQueue); put(nat::GfxGetVariable_rva, (void*)&fVar); put(nat::GetUIScreen_rva, (void*)&fScr); put(nat::GetFightHUD_rva, (void*)+[](Obj*) { return (Obj*)gHudObj; });
    Obj* H = (Obj*)gHudObj; H->at<Obj*>(off::UfHealthScreen + off::ItObject) = (Obj*)gTopObj; H->at<int>(off::UfHealthScreen + off::ItSerial) = 77; ((Obj*)gTopObj)->at<int>(8) = 77; ((Obj*)gScreen[1])->at<void*>(off::UsUiMovie) = gFgMovie; int& buffered = ((Obj*)gFgMovie)->at<int>(off::FmBuffered); buffered = 1;
    movie(gMovieA); hrun(3); const auto v = hud::View();
    ck("HUD nativo: pecas do jogo criadas dentro das duas metades", box(0) > 0 && box(1) > 0 && gRunNow == 0 && !strcmp(at(0, "vida").cls, "ui_i_FightHUD_Health_fla.HealthBar_4") && !strcmp(at(1, "linha").cls, "ui_i_FightHUD_Health_fla.TraitNameText_32") && !strcmp(at(0, "linha").label, "LeftPos") && !strcmp(at(1, "linha").label, "RightPos"));
    ck("HUD nativo: textos e vida das reservas", has(0, v.team[0].bench) && has(1, v.team[1].bench) && *v.team[0].bench && at(0, "vida.showHealth").frame == 1 && at(0, "vida.showHealth.phantomHealth").frame == 1 && gN[box(0)].visible && gN[box(0)].y == 0. && gN[box(0)].x == 0.);
    const Node bar = at(0, "vida"), bar2 = at(1, "vida"); const double outer = bar.x + 888 * bar.sx / 100, top = bar.y + 3.5 * bar.sy / 100, end = bar.y + 14 * bar.sy / 100;
    ck("HUD empilhado: mesma borda externa, quase a mesma largura, mais fina e abaixo da original", fabs(outer - 886) < .01 && bar.sx >= 95 && bar.sy < 80 && top > 14 && top < 22 && end < 30 && bar.x >= 1);
    ck("HUD empilhado: os dois lados com as mesmas medidas (o filme espelha o P1)", bar.x == bar2.x && bar.y == bar2.y && bar.sx == bar2.sx && bar.sy == bar2.sy);
    ck("HUD empilhado: pecas originais descem abaixo da barra nova e o cronometro nao muda", moved(0, 16) && moved(1, 16) && natY(0, "stamina") + .75 > end);
    const Node ln = at(0, "linha"), as = at(0, "assist"); ck("HUD empilhado: textos dentro da area livre", fabs(ln.x + 621.85 * ln.sx / 100 - 861.5) < .01 && ln.y + 204.2 * ln.sy / 100 + 19 < 150 && as.x + 621.85 * as.sx / 100 < 440);
    Obj* rb = fBackup((Obj*)gP1, 0); life(rb) = .5f; hrun(1); const bool f1 = at(0, "vida.showHealth").frame == 501 || at(0, "vida.showHealth").frame == 500; life(rb) = .2f; hrun(1); const bool f2 = !strcmp(at(0, "vida.showHealth.physicalHealth").label, "SlowPulse"); life(rb) = .05f; hrun(1); ck("HUD nativo: quadro da barra e pulso de vida baixa como no jogo", f1 && f2 && !strcmp(at(0, "vida.showHealth.endCap").label, "FastPulse")); life(rb) = .6f; hrun(1);
    ck("HUD nativo: pulso termina quando a vida volta", !strcmp(at(0, "vida.showHealth.endCap").label, "NoPulse") && at(0, "vida.showHealth.physicalHealth").frame == 1);
    hrun(40); int c0 = gCalls; hrun(25); const int idle = gCalls - c0; ck("HUD nativo: sem mudancas, quase nada e enviado", idle < 120); ck("HUD nativo: nenhuma referencia do Scaleform retida", gRefs == 0);
    const auto b0 = v.team[0]; gFakeKey[0] = true; hrun(3); const bool ent = has(0, b0.active) && gN[box(0)].alpha < 100; hrun(110); ck("HUD nativo: na troca o nome muda na hora e a barra clareia aos poucos", ent && gN[box(0)].alpha == 100 && has(0, b0.active) && has(1, v.team[1].bench));
    gN[box(1)].dead = true; hrun(35); ck("HUD nativo: peca apagada pelo filme e recriada", box(1) > 0 && has(1, v.team[1].bench));
    movie(gMovieB); hrun(3); ck("HUD nativo: revanche nao duplica pecas", copies("mkxtag") == 2 && copies("vida") == 2 && moved(0, 16)); ck("HUD nativo: filme novo (revanche) recebe tudo de novo", box(0) > 0 && box(1) > 0 && has(1, v.team[1].bench));
    buffered = 0; life(rb = fBackup((Obj*)gP1, 0)) = .3f; hrun(1); ck("HUD nativo: respeita o modo imediato do jogo", gRunNow == 1 && at(0, "vida.showHealth").frame > 650); buffered = 1;
    hit(fActive((Obj*)gP2, 0), 2.f); hrun(90); ck("HUD nativo: derrotado apagado, vida vazia e NOCAUTE", gN[box(1)].alpha == 40. && wcsstr(at(1, "linha.text").text, L" - NOCAUTE") && !at(1, "recarga").visible && !*at(1, "assist.text").text && at(1, "vida.showHealth").frame == 1000 && at(1, "vida.showHealth.phantomHealth").frame == 1000);
    gHold = true; for (int i = 0; i < 12; ++i) { life(fBackup((Obj*)gP1, 0)) = .9f - i * .02f; run(1); } ck("HUD nativo: fila parada nao acumula", gQueued == 4); gHold = false; flush(); hrun(3); ck("HUD nativo: e volta a valer o ultimo valor", at(0, "vida.showHealth").frame > 300 && at(0, "vida.showHealth").frame < 335);
    ((Obj*)gTopObj)->at<int>(8) = 78; c0 = gCalls; hrun(40); ck("HUD nativo: tela destruida nao e tocada", gCalls == c0); ((Obj*)gTopObj)->at<int>(8) = 77; hrun(2);
    int& state = G->at<int>(off::GfgState); state = 7; hrun(2); ck("HUD nativo: sem partida Tag fica escondido e as pecas originais voltam", !gN[box(0)].visible && !gN[box(1)].visible && moved(0, 0) && moved(1, 0) && natY(0, "winLoss") == 94.55); c0 = gCalls; hrun(60); ck("HUD nativo: e para de enviar", gCalls == c0); state = kStatePlay; round(); hrun(60); ck("HUD nativo: ajuste nao acumula", moved(0, 16) && moved(1, 16));
    ck("HUD nativo: volta no round seguinte", gN[box(0)].visible && gN[box(1)].visible && gN[box(1)].alpha == 100.);
}
// ---------------------------------------------------------------- menu nativo: copia da estrutura de MainMenu.mko
struct MMenu; struct MItem { const char* name; unsigned accept, localize, enabled, visible; unsigned long long cats; MMenu* menu; int index; unsigned installed; };
struct MMenu { MItem** table; int num; unsigned exit; MMenu* parent; MItem* from; int fromIndex, pad; }; struct MVar { void* data; unsigned hash, size, stride, pad; };
static unsigned hashOf(const char* t) { unsigned v = 0x811C9DC5; for (; *t; ++t) v = v * 0x1000193 ^ (BYTE)*t; return v; }
static MItem gMI[14]; static MItem* gMT[4][5]; static MMenu gMM[4]; static MVar gMV[32]; static MVar* gMVp[32]; static BYTE gMs[0x268]; static int gMode0, gBi; static const char* gBiName; static bool gNoScript; static const char* gLang = "por";
static void menuCtor(MMenu& m, MItem** t, int n, MItem* from) { m = { t, n, 7, from ? from->menu : nullptr, from, from ? from->index : -1, 0 }; for (int i = 0; i < n; ++i) { t[i]->menu = &m; t[i]->index = i; } }   // Menu::Menu
static void menus() {
    static const char* const N[14][3] = { { "SinglePlayer", "a", "SinglePlayerSubmenu" }, { "Versus", "b", "VersusSubmenu" }, { "Story", "c", "StorySubmenu" }, { "Towers", "d", "LadderSubmenu" }, { "SingleFight", "SingleFight", "GoingToSinglePlayerVersus" }, { "TestYourLuck", "e", "TestYourLuck1P" }, { "Training", "f", "SinglePlayerTrainingSubmenu" },
        { "PlayerVPlayerOffline", "Versus", "GoingToMultiplayerVersus" }, { "TestYourLuckVersus", "TestYourLuckVersus", "TestYourLuck2P" }, { "KustomKombat", "KustomKombat", "GoingToKustomKombat" }, { "TestYourMight", "TestYourMight", "GoingToTYMVersus" }, { "Practice", "Practice", "x" }, { "FatalityPractice", "g", "y" }, { "Tutorial", "h", "z" } };
    int k = 0; for (int i = 0; i < 14; ++i) { gMI[i] = { N[i][0], hashOf(N[i][2]), 1, 1, 1, 0, nullptr, -1, 1 }; gMV[k++] = { &gMI[i], hashOf(N[i][1]), 0x30, 0x30, 0 }; }
    const int from[4][2] = { { 0, 2 }, { 2, 5 }, { 7, 4 }, { 11, 3 } }; MItem* const p[4] = { nullptr, &gMI[0], &gMI[1], &gMI[6] };
    for (int m = 0; m < 4; ++m) { for (int i = 0; i < from[m][1]; ++i) gMT[m][i] = &gMI[from[m][0] + i]; menuCtor(gMM[m], gMT[m], from[m][1], p[m]); gMV[k++] = { &gMM[m], 100u + m, 0x28, 0x28, 0 }; gMV[k++] = { gMT[m], 200u + m, 0x28, 8, 0 }; }
    for (int i = 0; i < k; ++i) gMVp[i] = &gMV[i]; memset(gMs, 0, sizeof gMs); *(int*)(gMs + 0x5C) = k; *(MVar***)(gMs + 0x138) = gMVp;
}
static void* fFind(const FStr* n) { return gNoScript || strcmp(n->data, "MainMenu.mko") || n->num != 13 ? nullptr : gMs; }
static void fMode(Obj* g, int m, const char*) { g->at<int>(off::GfgMode) = m; ++gMode0; }
static void fBi(const char* n) { ++gBi; gBiName = n; }
static FStr* fLang(FStr* o) { o->data = _strdup(gLang); o->num = o->max = 4; return o; }
static void toMenu() { hk::SetGameMode(G, -1, "GM_MAINMENU"); G->at<int>(off::GfgState) = 0; }
static void accept(int m, int i, const char* mode) { MItem* it = gMM[m].table[i]; hk::MenuAccepted(it->name); if (it->accept == hashOf("GoingToSinglePlayerVersus") || it->accept == hashOf("GoingToMultiplayerVersus")) hk::SetGameMode(G, 1, mode); }
static bool sane(const MMenu& m) { for (int i = 0; i < m.num; ++i) if (m.table[i]->menu != &m || m.table[i]->index != i || !m.table[i]->enabled || !m.table[i]->visible || !m.table[i]->installed) return false; return true; }
static void NativeMenu() {
    static const char S[] = "GM_SINGLE_VERSUS_OFF", M[] = "GM_MULTI_VERSUS_OFF"; int& state = G->at<int>(off::GfgState);
    put(nat::FindScript_rva, (void*)&fFind); put(nat::SetGameMode_rva, (void*)&fMode); put(nat::MenuAccepted_rva, (void*)&fBi); put(nat::GameLanguage_rva, (void*)&fLang);
    gCfg.nativeMenu = true; gCfg.twoVsTwo = true; menus(); toMenu(); const MMenu &one = gMM[1], &two = gMM[2];
    ck("menu: Luta em Duplas logo abaixo de Luta Unica, nos dois menus", one.num == 6 && two.num == 5 && !strcmp(one.table[2]->name, "SingleFight") && !strcmp(one.table[3]->name, "LUTA EM DUPLAS") && !strcmp(two.table[0]->name, "SingleFight") && !strcmp(two.table[1]->name, "LUTA EM DUPLAS"));
    ck("menu: item novo usa texto proprio e a funcao original", !one.table[3]->localize && one.table[3]->accept == one.table[2]->accept && two.table[1]->accept == two.table[0]->accept && two.table[0]->localize);
    ck("menu: os demais itens continuam, na mesma ordem", !strcmp(one.table[0]->name, "Story") && !strcmp(one.table[4]->name, "TestYourLuck") && !strcmp(one.table[5]->name, "Training") && !strcmp(two.table[4]->name, "TestYourMight") && gMM[0].num == 2 && gMM[0].table == gMT[0]);
    ck("menu: posicoes coerentes, inclusive a volta do submenu Treino", sane(one) && sane(two) && gMM[3].fromIndex == 5 && gMM[1].fromIndex == 0 && gMM[2].fromIndex == 1);
    gMI[4].installed = 0; gMI[7].enabled = 0; hk::MKProcDispatch(); const bool lock = !one.table[3]->installed && !two.table[1]->enabled; gMI[4].installed = gMI[7].enabled = 1; hk::MKProcDispatch(); ck("menu: modo bloqueado pelo jogo bloqueia tambem o item novo", lock && one.table[3]->installed && two.table[1]->enabled);
    toMenu(); toMenu(); ck("menu: voltar ao menu nao duplica o item", one.num == 6 && two.num == 5 && sane(one));
    gLang = "eng"; menus(); toMenu(); ck("menu: em ingles e TAG TEAM; script recarregado recebe o item de novo", one.num == 6 && !strcmp(one.table[3]->name, "TAG TEAM") && gMM[3].fromIndex == 5); gLang = "por"; toMenu();
    // Luta Unica: nada do mod
    gBi = 0; accept(1, 2, S); state = 7; Obj scr; hk::ScreenCtor(&scr, nullptr, 0, 0); frame(60);
    ck("Luta Unica: sem painel e sem aviso, mesmo com R3 e F6", !view(0).show && !view(1).show && gBi == 1 && !strcmp(gBiName, "SingleFight")); tap(0, 0x800); gFakeKey[0] = true; frame(3); ck("Luta Unica: teclas do mod nao fazem nada", !view(0).show && !view(0).open);
    gHeld[0] = 0x800; frame(); ck("Luta Unica: os botoes chegam ao jogo", seen(0) == 0x800); gHeld[0] = 0; frame();
    state = kStatePlay; load("CHAR_Raiden_A", "CHAR_Scorpion_A"); ck("Luta Unica: 1 contra 1, sem reserva nem bucket", !gTeam[1].data && !gFoe[1].data && gNumB == 3); go(); frame(); ck("Luta Unica: sem barras a mais", !look().show);
    ck("Luta Unica: cinematicas como no original; XRay60=2 vale em todo modo", skip(1) == 1 && (gCfg.xray60 = 2, skip(1) == 0)); gCfg.xray60 = 1;
    hk::SetGameMode(G, 1, S); load("CHAR_Raiden_A", "CHAR_Scorpion_A"); ck("Luta Unica: a revanche continua original", !gTeam[1].data && !gCfg.tagOn);
    // Luta em Duplas
    toMenu(); gBi = 0; accept(1, 3, S); ck("Luta em Duplas: cinematicas em 60", skip(1) == 0); ck("Luta em Duplas: ligada pelo menu; o item do mod nao vai para a telemetria", gCfg.tagOn && gCfg.twoVsTwo && !gBi);
    state = 7; frame(10); const bool early = view(0).open; gHeld[0] = 0x20; frame(8); gHeld[0] = 0; frame(20);
    ck("Luta em Duplas: o painel abre sozinho, sem tecla especial", !early && view(0).open && view(1).open && view(0).rows == 3); tap(0, 0x20); tap(1, 0x20); frame(30); ck("Luta em Duplas: confirmado, nao reabre sozinho", !view(0).open && !view(1).open && view(0).show);
    tap(0, 0x800); ck("Luta em Duplas: R3 reabre, sem linha de modo", view(0).open && view(0).rows == 3); tap(0, 0x80);
    state = kStatePlay; load("CHAR_Raiden_A", "CHAR_Scorpion_A"); ck("Luta em Duplas: quatro lutadores", gTeam[1].data && gFoe[1].data);
    char keep[64]; strcpy_s(keep, gTeam[1].data); hk::SetGameMode(G, 1, S); load("CHAR_Raiden_A", "CHAR_Scorpion_A"); ck("Luta em Duplas: a revanche mantem modo e equipes", gCfg.tagOn && gTeam[1].data && !strcmp(gTeam[1].data, keep) && gFoe[1].data);
    toMenu(); ck("de volta ao menu: Tag desligado e partida esquecida", !gCfg.tagOn && !look().show); frame(3); ck("e sem painel", !view(0).show);
    accept(1, 2, S); state = 7; frame(40); ck("Luta em Duplas e depois Luta Unica: nada sobra", !gCfg.tagOn && !view(0).show); state = kStatePlay; load("CHAR_Raiden_A", "CHAR_Scorpion_A"); ck("e a partida e 1 contra 1", !gTeam[1].data && !gFoe[1].data);
    toMenu(); gBiName = nullptr; accept(2, 1, M); ck("dois jogadores: Luta em Duplas", gCfg.tagOn && !gBiName); toMenu(); accept(2, 0, M); ck("dois jogadores: Luta Unica, com o nome original na telemetria", !gCfg.tagOn && gBiName && !strcmp(gBiName, "PlayerVPlayerOffline"));
    toMenu(); hk::MenuAccepted(one.table[3]->name); hk::MenuAccepted(gMM[0].table[0]->name); hk::SetGameMode(G, 1, S); ck("aceite desfeito por outro item nao liga o Tag", !gCfg.tagOn);
    toMenu(); accept(1, 3, S); hk::SetGameMode(G, 3, "GM_LADDER"); ck("outro modo desliga o Tag", !gCfg.tagOn); hk::SetGameMode(G, 1, M); ck("demonstracao e atalhos ficam originais", !gCfg.tagOn);
    toMenu(); hk::MenuAccepted(one.table[3]->name); hk::SetGameMode(G, 1, S); state = 7; frame(200); hk::ScreenDtor(&scr); frame(); ck("sair da selecao fecha o painel", !view(0).open); toMenu(); ck("cancelar a selecao limpa o modo", !gCfg.tagOn);
    // estrutura diferente da esperada: nada e alterado
    menus(); gMI[4].accept ^= 1; gMI[8].menu = nullptr; toMenu(); ck("menu diferente do esperado: nenhum item criado, nada alterado", one.num == 5 && two.num == 4 && one.table == gMT[1] && !strcmp(two.table[0]->name, "PlayerVPlayerOffline"));
    accept(1, 2, S); ck("e a Luta Unica segue original", !gCfg.tagOn); gNoScript = true; menus(); toMenu(); ck("script nao encontrado: sem falha", one.num == 5); gNoScript = false;
    gCfg.nativeMenu = false; gCfg.tagOn = true; menus(); toMenu(); ck("NativeMenu=0: menu original e Tag como antes", one.num == 5 && gCfg.tagOn); G->at<int>(off::GfgMode) = kModeVersus;
}
static void Ready();
static void Interface() {
    put(nat::GetFightHUD_rva, (void*)+[](Obj*) { return (Obj*)nullptr; });
    static FStr tr[3][3]; for (int f = 0; f < 3; ++f) for (int k = 0; k < 3; ++k) tr[f][k] = S(kT[f][k]);
    gList[1].traits = gList[2].traits = { tr[0], 3, 3 }; gList[3].traits = { tr[1], 3, 3 }; gList[4].traits = { tr[2], 3, 3 };
    put(nat::HasMKString_rva, (void*)&fHas); put(nat::MKString_rva, (void*)&fStr); put(nat::GetCostume_rva, (void*)&fCost); put(nat::GetNumCostumes_rva, (void*)&fNumCost);
    put(nat::IsValidTrait_rva, (void*)&fNoTrait); put(nat::UpdateControllers_rva, (void*)&fPads); put(nat::ScreenCtor_rva, (void*)&fNav); put(nat::ScreenDtor_rva, (void*)&fGone);
    for (int i = 0; i < 2; ++i) { Obj* o = (Obj*)gPad[i]; o->at<int>(0) = i; for (int k = 0; k < 16; ++k) o->at<unsigned>(off::GpSwitchMap + k * 4) = 1u << k; ((Obj*)(i ? gP2 : gP1))->at<void*>(off::PiGamepad) = o; }
    gCfg.ui = gCfg.hud = gCfg.menu = true; int& state = G->at<int>(off::GfgState); int& mode = G->at<int>(off::GfgMode); int& online = ((Obj*)gInfo)->at<int>(off::GiOnline); state = 7;
    const unsigned R3 = 0x800, U = 1, DN = 2, L = 4, RT = 8, OK = 0x20, NO = 0x80;
    tap(0, R3); ck("sem a tela de selecao nada aparece nem captura", !view(0).show && !view(0).open);
    Obj scr; ck("tela criada pela rotina nativa", hk::ScreenCtor(&scr, nullptr, 0, 0) == &scr);
    mode = 5; tap(0, R3); ck("outros modos: nada", !view(0).show); mode = kModeVersus; online = 1; frame(); ck("online: nada", !view(0).show); online = 0;
    frame(2); ck("Versus: os dois avisos com o nome da reserva", view(0).show && view(1).show && !view(0).open && wcsstr(view(0).hint, L"SUB-ZERO") && wcsstr(view(1).hint, L"RAIDEN"));
    gHeld[0] = OK; frame(); ck("painel fechado: botoes chegam ao jogo", seen(0) == OK); gHeld[0] = 0; frame();
    gHeld[0] = R3; frame(); ck("R3 abre so o painel do P1", view(0).open && !view(1).open); gHeld[0] = 0; frame(2);
    ck("lista so os liberados, sem 'None' nem skins repetidas", !wcscmp(view(0).row[1].count, L"3/3") && val(0, 0, L"TAG 2 CONTRA 2") && val(0, 1, L"SUB-ZERO"));
    gHeld[0] = RT; gHeld[1] = RT; frame(); ck("aberto: o jogo nao recebe os botoes do P1, mas recebe os do P2", seen(0) == 0 && seen(1) == RT); gHeld[0] = gHeld[1] = 0; frame(2);
    ck("direita muda o lutador, com volta ao inicio", val(0, 1, L"RAIDEN") && !wcscmp(view(0).row[1].next, L"SCORPION") && !wcscmp(view(0).row[1].prev, L"SUB-ZERO"));
    tap(0, DN); tap(0, DN); tap(0, RT); ck("variacao com o nome do jogo", val(0, 3, L"TROV\u00C3O") && view(0).focus == 3);
    tap(0, NO); ck("cancelar nao muda nada", !view(0).open && !strcmp(gCfg.team[0].reserve, "CHAR_SubZero_B") && !gCfg.team[0].chosen);
    tap(0, R3); tap(0, DN); tap(0, RT); const bool sk = val(0, 2, L"KLASSIC") && !wcscmp(view(0).row[2].count, L"2/2"); tap(0, DN); tap(0, RT); tap(0, RT); const bool t3 = val(0, 3, L"SUBZERO3"); tap(0, U); tap(0, L); tap(0, L);
    ck("skin e variacao sao escolhas separadas; trocar a skin mantem a variacao", sk && t3 && val(0, 2, L"KLASSIC") && val(0, 3, L"SUBZERO3"));
    gHeld[0] = OK; frame(); const bool m1 = !view(0).open && seen(0) == 0; frame(5); const bool m2 = seen(0) == 0; gHeld[0] = 0; frame(2); gHeld[0] = OK; frame(); ck("o botao que confirma nao vaza para o jogo; o seguinte passa", m1 && m2 && seen(0) == OK); gHeld[0] = 0; frame();
    ck("confirmado: skin e variacao gravadas", !strcmp(gCfg.team[0].reserve, "CHAR_SubZero_A") && !strcmp(gCfg.team[0].trait, "TRAIT_Subzero3"));
    gHeld[0] = gHeld[1] = R3; frame(); gHeld[0] = gHeld[1] = 0; frame(2); const bool two = view(0).open && view(1).open; gHeld[0] = U; gHeld[1] = RT; frame(); gHeld[0] = gHeld[1] = 0; frame(2);
    ck("dois paineis ao mesmo tempo, sem interferencia", two && view(0).focus == 0 && val(0, 1, L"SUB-ZERO") && val(1, 0, L"SCORPION") && view(1).rows == 3); tap(1, OK); tap(0, NO);
    ck("P2 confirmou, P1 cancelou", !strcmp(gCfg.team[1].reserve, "CHAR_Scorpion_A") && !strcmp(gCfg.team[1].trait, "TRAIT_Scorpion1") && !strcmp(gCfg.team[0].reserve, "CHAR_SubZero_A"));
    tap(0, R3); gHeld[0] = RT; frame(20); const unsigned mv = view(0).moves; frame(19); ck("segurar repete sem disparar", view(0).moves - mv >= 2 && view(0).moves - mv <= 4); gHeld[0] = 0; frame(2); tap(0, NO);
    // a escolha chega a partida
    state = kStatePlay; frame(); ck("painel some fora da selecao", !view(0).show); load("CHAR_Raiden_A", "CHAR_Raiden_A");
    ck("partida recebe as escolhas", !strcmp(gTeam[1].data, "CHAR_SubZero_A") && !strcmp(gFoe[1].data, "CHAR_Scorpion_A"));
    load("CHAR_Raiden_A", "CHAR_Raiden_A"); ck("revanche mantem as equipes", !strcmp(gTeam[1].data, "CHAR_SubZero_A") && !strcmp(gFoe[1].data, "CHAR_Scorpion_A"));
    state = 7; frame(2); state = kStatePlay; load("CHAR_SubZero_A", "CHAR_Raiden_A"); ck("titular com a mesma skin da reserva: entra outra skin do lutador", !strcmp(gTeam[1].data, "CHAR_SubZero_B"));
    // CPU: um controle so
    state = 7; ((Obj*)gPad[1])->at<int>(0) = 9; frame(2); tap(0, R3); ck("contra a CPU aparece a linha EQUIPE", view(0).rows == 5 && val(0, 1, L"P1")); tap(0, U); tap(0, RT); ck("e ela mostra a dupla do P2", val(0, 1, L"P2 (CPU)") && val(0, 2, L"SCORPION") && view(0).team == 1);
    tap(0, DN); tap(0, L); tap(0, OK); ck("P1 define a reserva da CPU sem mexer na propria", !strcmp(gCfg.team[1].reserve, "CHAR_Raiden_A") && !strcmp(gCfg.team[0].reserve, "CHAR_SubZero_A"));
    gFakeKey[1] = true; frame(2); ck("F7 abre direto na equipe do P2", view(0).open && view(0).team == 1); tap(0, NO);
    ((Obj*)gP2)->at<void*>(off::PiGamepad) = gPad[0]; ((Obj*)gP1)->at<void*>(off::PiGamepad) = nullptr; frame(2); tap(0, R3); ck("controle ligado ao lado do P2 tambem comanda", view(0).open); tap(0, NO);
    ((Obj*)gP1)->at<void*>(off::PiGamepad) = gPad[0]; frame(2); tap(0, R3); ck("mesmo controle nos dois lados abre um painel so", view(0).open && !view(1).open); tap(0, NO);
    ((Obj*)gPad[1])->at<int>(0) = 1; ((Obj*)gP2)->at<void*>(off::PiGamepad) = gPad[1];
    // modos
    tap(0, R3); tap(0, U); tap(0, RT); ck("2 contra 1 esconde o P2 depois de confirmar", val(0, 0, L"TAG 2 CONTRA 1") && view(1).show); tap(0, OK); ck("2v1 ativo", gCfg.tagOn && !gCfg.twoVsTwo && !view(1).show);
    hk::SetHeapBlockCounts(nullptr); ck("heap pronto para 4 mesmo iniciando em 2v1", *(int*)(gBase + kRvaCharBlocks) == 4);
    state = kStatePlay; load("CHAR_Raiden_A", "CHAR_Scorpion_A"); ck("2v1: so o P1 tem dupla", gTeam[1].data && !gFoe[1].data); state = 7; frame(2);
    tap(0, R3); tap(0, U); tap(0, RT); ck("versus normal: so a linha de modo", view(0).rows == 1 && val(0, 0, L"VERSUS NORMAL")); tap(0, OK); state = kStatePlay; load("CHAR_Raiden_A", "CHAR_Scorpion_A");
    ck("versus normal: nenhuma reserva, nenhum bucket", !gTeam[1].data && !gFoe[1].data && gNumB == 3); go(); frame(); ck("e sem HUD", !look().show); state = 7; frame(2);
    tap(0, R3); tap(0, RT); tap(0, OK); ck("volta ao 2v2", gCfg.tagOn && gCfg.twoVsTwo);
    tap(0, R3); tap(0, RT); hk::ScreenDtor(&scr); frame(); ck("tela fechada com o painel aberto: some e libera o controle", !view(0).show && !view(0).open); gHeld[0] = RT; frame(3); ck("e os botoes voltam ao jogo", seen(0) == RT); gHeld[0] = 0; frame();
    ck("e nada foi confirmado", !strcmp(gCfg.team[0].reserve, "CHAR_SubZero_A") && gCfg.twoVsTwo);
    NativeMenu();
    // HUD
    state = kStatePlay; gFibers = true; duo(); life(A) = .9f; life(B) = .7f; life(E) = .5f; life(D) = .3f; frame(); auto h = look();
    ck("HUD: vida e nome reais das duas reservas", h.show && h.team[0].on && h.team[1].on && h.team[0].life == .7f && h.team[1].life == .3f && !wcscmp(h.team[0].bench, L"SUB-ZERO") && !wcscmp(h.team[1].active, L"SCORPION") && h.team[0].state == ui::kReady);
    gCan = false; frame(); ck("HUD: troca nao permitida agora", look().team[0].state == ui::kBlocked); gCan = true;
    const unsigned sw = h.team[0].swaps; gFakeKey[0] = true; tick(4); frame(); h = look(); ck("HUD: durante a troca", h.team[0].entering && h.team[0].swaps == sw + 1 && !h.team[1].entering);
    run(30); frame(); h = look(); ck("HUD: depois da troca a reserva e o antigo titular", h.team[0].life == .9f && !wcscmp(h.team[0].bench, L"RAIDEN") && !wcscmp(h.team[0].active, L"SUB-ZERO") && h.team[0].state == ui::kWait && h.team[0].wait > 0.f && h.team[0].wait <= 1.f && h.team[1].life == .3f);
    hit(E, 2.f); run(90); frame(); h = look(); ck("HUD: KO mostra o abatido com vida zero", h.team[1].state == ui::kDown && h.team[1].life == 0.f && !wcscmp(h.team[1].bench, L"SCORPION"));
    gCine = 1; ck("HUD: em cinematica os dados seguem; quem esconde e o jogo", look().show); gCine = 0;
    G->at<unsigned>(off::GfgFlags) = 0; frame(); ck("HUD: fora da luta nao promete troca", look().show && look().team[0].state == ui::kBlocked); round(); run(60); frame(); h = look(); ck("HUD: round novo com vida cheia", h.show && h.team[1].life == 1.f && h.team[0].life == 1.f && h.team[1].state == ui::kReady);
    NativeHud(); Ready();
    gCfg.hud = false; { const int c = gCalls; hrun(40); ck("HUD desligavel pelo INI", gCalls == c); } gCfg.hud = true;
    gBoom = true; hrun(40); gBoom = false; { const int c = gCalls, n = gSwaps; gFakeKey[0] = true; hrun(130); ck("HUD com falha: so ele e desligado; o Tag segue trocando", hud::Dead() && gCalls == c && gSwaps == n + 1 && !ui::Dead()); }
    ui::Kill("teste", 0); frame(); gFakeKey[1] = true; const int s2 = gSwaps2; run(30); ck("interface desligada por falha: o Tag segue trocando", ui::Dead() && gSwaps2 == s2 + 1);
    gFibers = false; ((Obj*)gP1)->at<void*>(off::PiGamepad) = ((Obj*)gP2)->at<void*>(off::PiGamepad) = nullptr;
}
// ---------------------------------------------------------------- assistencias
extern bool gFakeAssist[2];
static BYTE gCmd[6][0x200]; static int gCmds, gXfer, gRulesOk = 1, gDur = 20, gBenchCalls; static float gDmg = .1f; static Obj *gXferCh, *gXferCmd; static bool gBadArgs, gThrow; static BYTE* gWipe;
struct Sim { Obj* foe; int hidden, solid, end, hitAt; Vec3 pos; unsigned script; int face; };              // guardado no proprio lutador de mentira
static Sim& sim(Obj* c) { return c->at<Sim>(0x9F00); }
static void fHid(Obj* c, unsigned v, unsigned) { sim(c).hidden = v; }
static void fSolid(Obj* c, unsigned v, unsigned) { sim(c).solid = v; }
static void fGetL(Obj* c, Vec3* v) { *v = sim(c).pos; }
static void fSetL(Obj* c, const Vec3* v) { sim(c).pos = *v; }
static void fFace(Obj* c, int f) { sim(c).face = f; }
static void fFoe(Obj* c, Obj* f) { sim(c).foe = f; }
static void fAxis(Vec3* v) { *v = { 1.f, 0.f, 0.f }; }
static void fClamp(Vec3* v) { if (v->x < -500.f) v->x = -500.f; if (v->x > 500.f) v->x = 500.f; }
static int fRulesOk(Obj*, Obj*, Obj*) { return gRulesOk; }
static void fXfer(Obj* c, Obj* m, int super, float amount, int inv, int kind) {
    if (gThrow) *(volatile int*)8 = 1;
    if (gWipe) memset(gWipe, 0, kSwitchLogSize);
    ++gXfer; gXferCh = c; gXferCmd = m; gBadArgs |= super || amount != 0.f || inv || kind != 6; sim(c).end = gTick + gDur; sim(c).hitAt = gTick + 5;
}
static int fAtk(Obj* c) { Sim& s = sim(c); if (s.hitAt && gTick >= s.hitAt) { s.hitAt = 0; strike(c, s.foe, gDmg); calm(); } return gTick < s.end; }
static void fBench(Obj* c, Obj*, unsigned h, int mode) { ++gBenchCalls; Sim& s = sim(c); s.script = mode == 1 ? h : 0; s.end = s.hitAt = 0; }
static unsigned fnv(const char* t) { unsigned h = 0x811C9DC5u; for (; *t; ++t) h = h * 0x1000193u ^ (BYTE)*t; return h; }
static Obj* reg(Obj* c, const char* fn, unsigned type = 0, unsigned flags = 0x20003) {
    Obj* m = (Obj*)gCmd[gCmds++]; m->at<unsigned>(off::CmType) = type; m->at<unsigned>(off::CmFlags) = flags; m->at<unsigned>(off::CmFunction) = fnv(fn);
    unsigned& n = c->at<unsigned>(off::ChCommands + off::AcNum); c->at<Obj*>(off::ChCommands + 8 * n++) = m; return m;
}
static Obj *mIce, *mSlide, *mShock;
static void lineup() { gCmds = 0; load("CHAR_Raiden_A", "CHAR_Scorpion_A"); reg(B, "pFuncIceBall", 4); mIce = reg(B, "pFuncIceBall"); mSlide = reg(B, "pFuncSlide"); mShock = reg(D, "pFuncShockProjectile"); }
static int gLayer[3];
static void team() { lineup(); round(); memset(gLayer, 0, sizeof gLayer); for (Obj* c : { A, B, D, E }) { c->at<void*>(off::ChTimeLayers) = gLayer; c->at<int>(off::ChTimeLayers + 8) = 1; } for (Obj* c : { B, D }) { sim(c).hidden = 1; sim(c).solid = 0; } run(60); sim(A).pos = { -100.f, 0.f, 7.f }; sim(E).pos = { 100.f, 0.f, 7.f }; gSwaps = gSwaps2 = gXfer = gBenchCalls = 0; gDur = 20; gDmg = .1f; gRulesOk = 1; }
static bool benched(Obj* c) { const Sim& s = sim(c); return s.hidden == 1 && s.solid == 0 && s.script == kHashPlayerEntry && c->at<int>(0xA88) > 0; }
static void ask(int side) { gFakeAssist[side] = true; }
static void swing(Obj* c, int ticks) { sim(c).end = gTick + ticks; sim(c).hitAt = 0; }
static void Cpu() {                                                             // a CPU dentro da luta simulada
    static BYTE pad[0x300]; ((Obj*)pad)->at<int>(0) = 9; ((Obj*)pad)->at<unsigned>(off::GpFlags) = 8; ((Obj*)gP2)->at<void*>(off::PiGamepad) = pad; const Config keep = gCfg; gCfg.tagCancel = true; gDur = 20; gDmg = .01f; level(15.f);
    team(); run(1500); ck("CPU desligada: nenhuma acao", !gSwaps2 && !gXfer);
    gCfg.cpuAssist = true; team(); run(3600); ck("CPU chama a propria assistencia, com intervalo, sem mexer no P1", gXfer >= 2 && gXfer <= 7 && gXferCh == D && !gSwaps && !gSwaps2); gCfg.cpuAssist = false;
    gCfg.cpuCancel = true; int cut = 0, bad_ = 0; for (int k = 0; k < 40; ++k) { team(); swing(E, 60); strike(E, A, .02f); tick(12); cut += gSwaps2 == 1; bad_ += gSwaps2 > 1 || gSwaps; run(60); calm(); } ck("CPU usa Tag Cancel em parte dos acertos", cut > 2 && cut < 30 && !bad_);
    int blk = 0; for (int k = 0; k < 20; ++k) { team(); swing(E, 60); strike(E, A, .02f, true); run(100); blk += gSwaps2; calm(); } ck("CPU nao cancela golpe defendido, nem vira troca comum", !blk);
    gCfg.cpuCancel = false; gCfg.cpuSwap = true; team(); life(E) = .05f; life(D) = .9f; gCan = false; run(600); const bool held = !gSwaps2; gCan = true; ck("CPU obedece a mesma trava de troca", held); run(400); ck("e troca quando ela solta", gSwaps2 == 1);
    team(); gResets = 0; hit(E, 2.f); run(90); ck("KO da CPU: parceiro entra com a propria IA", gSwaps2 == 1 && gResets == 1 && gResetCh == D);
    team(); gResets = 0; gFakeKey[0] = true; run(30); ck("troca humana nao mexe na IA", gSwaps == 1 && !gResets);
    team(); hit(A, 2.f); hit(E, 2.f); run(120); ck("KO simultaneo: os dois parceiros entram", gSwaps == 1 && gSwaps2 == 1 && winner() == 0); hit(B, 2.f); hit(D, 2.f); ck("segundo KO simultaneo: empate", winner() == 3);
    gCfg.cpuSwap = gCfg.cpuAssist = gCfg.cpuCancel = true; int most = 0; for (int k = 0; k < 6; ++k) { team(); life(E) = .1f; life(D) = .6f; run(1800); if (gSwaps2 > most) most = gSwaps2; } ck("30 s com tudo ligado: sem ciclo de trocas", most >= 1 && most <= 3 && !gSwaps);
    ((Obj*)pad)->at<int>(0) = 1; ((Obj*)pad)->at<unsigned>(off::GpFlags) = 1; team(); life(E) = .05f; run(1800); ck("humano no P2: a CPU nunca age por ele", !gSwaps2 && !gXfer);
    gCfg = keep; ((Obj*)gP2)->at<void*>(off::PiGamepad) = nullptr;
    // entrada corpo a corpo
    auto enter = [](const char* fn, float ax, float ex) { gCmds = 0; load("CHAR_Raiden_A", "CHAR_Scorpion_A"); reg(B, fn); round(); run(60); sim(A).pos = { ax, 0.f, 7.f }; sim(E).pos = { ex, 0.f, 7.f }; gXfer = 0; ask(0); tick(2); const float x = gXfer == 1 ? sim(B).pos.x : 9999.f; run(60); return x; };
    ck("corpo a corpo de longe entra ate 90 a frente", enter("pFuncSlide", -100.f, 300.f) == -10.f); ck("de perto continua atras", enter("pFuncSlide", -20.f, 20.f) == -80.f || enter("pFuncSlide", -20.f, 20.f) == -90.f);
    ck("projetil sempre atras", enter("pFuncIceBall", -100.f, 300.f) == -160.f); gCfg.contactForward = 0; ck("AssistContactForward=0: como antes", enter("pFuncSlide", -100.f, 300.f) == -160.f); gCfg.contactForward = 90;
    // som, revanche e recarga
    team(); gHush = 0; gDur = 60; ask(0); tick(8); gCine = 1; tick(3); gCine = 0; ck("assistencia cortada cala os sons dela", gHush == 1 && gHushCh == B); team(); gHush = 0; gDur = 20; ask(0); run(60); ck("golpe completo mantem o som", !gHush);
    team(); swing(A, 60); gFakeKey[0] = true; tick(3); strike(A, E, .05f); gHush = 0; run(40); ck("Tag Cancel cala o golpe cortado", gSwaps == 1 && gHush == 1 && gHushCh == A); calm();
    team(); gDur = 200; ask(0); gFakeKey[1] = true; tick(3); for (Fib& x : gFib) if (x.h) { DeleteFiber(x.h); x = {}; } hk::SetupFight(1); hk::InitFightEngine(); G->at<unsigned>(off::GfgFlags) = 0; round(); run(60); for (Obj* c : { B, D }) sim(c).end = 0; gDur = 20; gXfer = 0; const int s2 = gSwaps2; ask(0); tick(3); gFakeKey[1] = true; run(60);
    ck("mesma partida recarregada: troca e assistencia voltam livres", gXfer == 1 && gSwaps2 == s2 + 1);
}
static void Cancels() {
    const bool keep = gCfg.tagCancel; gCfg.tagCancel = true; gCfg.cancelWindow = 20; gCfg.comboSwaps = 1; gCfg.cancelHold = 12;
    team(); swing(A, 60); gFakeKey[0] = true; tick(30); ck("golpe no vazio: a troca espera", gSwaps == 0); run(40); ck("e sai quando o golpe termina", gSwaps == 1); calm();
    team(); swing(A, 60); strike(A, E, .05f, true); gFakeKey[0] = true; tick(30); ck("golpe defendido nao cancela", gSwaps == 0); run(60); calm();
    team(); swing(A, 60); gFakeKey[0] = true; tick(5); const bool w = gSwaps == 0; strike(A, E, .05f); gCleans = gHolds = 0; tick(3); ck("acertou: troca na hora, com o pedido ja feito", w && gSwaps == 1 && gCleans == 1);
    ck("rival longe: entra mais a frente, com avanco limitado", sim(B).pos.x == -10.f); ck("so o rival fica preso, uma vez, 12 ticks", gHolds == 1 && gPinned == E && gHeldTicks == 12 && gHeldOk); run(48); ck("rival segue no combo e quem entrou fica normal", E->at<int>(off::ChReacting) == 1 && B->at<int>(0xA88) == 0 && sim(B).solid == 1);
    strike(B, E, .05f); swing(B, 60); gFakeKey[0] = true; tick(40); ck("limite: uma troca por combo", gSwaps == 1); calm(); run(80); ck("fim do combo libera", gSwaps == 2); calm();
    team(); swing(A, 60); strike(A, E, .05f); tick(25); gFakeKey[0] = true; tick(10); ck("acerto antigo nao cancela", gSwaps == 0); run(60); calm();
    team(); swing(A, 60); strike(B, E, .05f); gFakeKey[0] = true; tick(10); ck("acerto da reserva nao serve para cancelar o do titular", gSwaps == 0); run(60); calm();
    team(); swing(A, 60); strike(A, E, .05f); gCine = 1; gCan = false; gFakeKey[0] = true; tick(10); ck("cinematica: sem cancelamento", gSwaps == 0); gCine = 0; gCan = true; calm(); run(130);
    team(); swing(D, 60); swing(E, 60); strike(E, A, .05f); gFakeKey[1] = true; tick(4); ck("P2 cancela sozinho", gSwaps2 == 1 && gSwaps == 0); run(60); calm();
    team(); sim(A).pos.x = -600.f; sim(E).pos.x = -520.f; swing(A, 60); strike(A, E, .05f); gFakeKey[0] = true; tick(4); ck("no canto entra dentro da arena", gSwaps == 1 && sim(B).pos.x == -500.f); run(60); calm();
    team(); sim(E).pos.x = -10.f; swing(A, 60); strike(A, E, .05f); gFakeKey[0] = true; tick(4); ck("rival ao alcance: entra no lugar de quem bateu", gSwaps == 1 && sim(B).pos.x == -100.f); run(60); calm();
    team(); sim(A).pos.x = 100.f; sim(E).pos.x = -40.f; swing(A, 60); strike(A, E, .05f); gFakeKey[0] = true; tick(4); ck("lados trocados: aproxima para o lado certo", gSwaps == 1 && sim(B).pos.x == 70.f); run(60); calm();
    { int* layer = gLayer; team(); layer[0] = 1; layer[1] = G->at<int>(off::GfgTicks) + 7; swing(A, 60); strike(A, E, .05f); gFakeKey[0] = true; tick(4); ck("pausa do golpe em curso: soma o que falta", gHeldTicks == 19);
      run(60); calm(); layer[1] = G->at<int>(off::GfgTicks) + 5000; run(60); swing(B, 60); strike(B, E, .05f); gFakeKey[0] = true; tick(4); ck("prazo absurdo e ignorado", gHeldTicks == 12); run(60); calm(); }
    team(); gHolds = 0; E->at<void*>(off::ChTimeLayers) = nullptr; swing(A, 60); strike(A, E, .05f); gFakeKey[0] = true; tick(4); ck("sem a tabela nativa: troca, mas nao prende", gSwaps == 1 && gHolds == 0); run(60); calm();
    team(); gHolds = 0; gFakeKey[0] = true; run(60); ck("troca normal nao prende ninguem", gSwaps == 1 && gHolds == 0);
    gCfg.cancelHold = 0; team(); gHolds = 0; swing(A, 60); strike(A, E, .05f); gFakeKey[0] = true; tick(4); ck("0 no INI: troca sem prender", gSwaps == 1 && gHolds == 0); run(60); calm(); gCfg.cancelHold = 12;
    gCfg.tagCancel = false; team(); swing(A, 60); strike(A, E, .05f); gFakeKey[0] = true; tick(30); ck("desligado no INI: espera o golpe acabar", gSwaps == 0); run(60); calm(); gCfg.tagCancel = keep;
}
static const wchar_t* fLong(const char*, const char* k) { return strstr(k, "TRAIT_") ? L"VARIACAO COM NOME MUITO GRANDE" : L"LUTADOR DE NOME BEM EXTENSO"; }
static void Ready() {                                                           // aviso de assistencia pronta, com a assistencia de verdade
    gCfg.assists = true; team(); movie(gMovieB); hrun(200); const int filled = at(0, "recarga.vis").plays; bool dimmed = false, empty = false; double big = 0; int wait = 0, up = 0;
    ask(0); for (int i = 0; i < 900 && up < 40; ++i) {
        hrun(1); const auto a = hud::View().team[0].assist;
        if (a == ui::kAssistWait) { ++wait; dimmed = at(0, "assist").alpha == 55 && !wcscmp(at(0, "assist.text").text, L"ASSIST"); empty = empty || at(0, "recarga.vis.flash").frame > 200; }
        if (wait && a == ui::kAssistReady) { ++up; if (at(0, "assist").sx > big) big = at(0, "assist").sx; }
    }
    ck("HUD nativo: recarga da assistencia discreta e com a barra enchendo", wait > 300 && dimmed && empty);
    ck("HUD nativo: assistencia pronta avisa com texto, clarao e pulso", up == 40 && big > 86 && !wcscmp(at(0, "assist.text").text, L"ASSIST PRONTA") && at(0, "assist").alpha == 100 && at(0, "recarga.vis.flash").frame == 1 && at(0, "recarga.vis").plays == filled + 1 && !strcmp(at(0, "recarga.vis").label, "FlashFilled"));
    put(nat::HasMKString_rva, (void*)+[](const char*, const char*) { return 1u; }); put(nat::MKString_rva, (void*)&fLong); duo(); movie(gMovieA); hrun(5);
    ck("HUD nativo: nome e variacao extensos: fica so o nome, inteiro", !wcscmp(at(0, "linha.text").text, L"LUTADOR DE NOME BEM EXTENSO") && !wcscmp(at(1, "linha.text").text, L"LUTADOR DE NOME BEM EXTENSO"));
    put(nat::HasMKString_rva, (void*)&fHas); put(nat::MKString_rva, (void*)&fStr); team(); movie(gMovieB);
    hrun(120); ck("HUD nativo: e o pulso para sozinho", fabs(at(0, "assist").sx - 72) < .01); gCfg.assists = false;
}
static void Assists() {
    put(nat::XferToSpecialMove_rva, (void*)&fXfer); put(nat::HasActiveAttack_rva, (void*)&fAtk); put(nat::SetActiveOpponent_rva, (void*)&fFoe); put(nat::TransferToProc_rva, (void*)&fBench); put(nat::CheckRules_rva, (void*)&fRulesOk);
    put(nat::ArenaAxis_rva, (void*)&fAxis); put(nat::ClampToArena_rva, (void*)&fClamp); put(nat::GetLocation_rva, (void*)&fGetL); put(nat::SetLocation_rva, (void*)&fSetL);
    put(nat::SetHidden_rva, (void*)&fHid); put(nat::SetCollisions_rva, (void*)&fSolid); put(nat::SetFaceDirection_rva, (void*)&fFace);
    gFibers = true; gCfg.twoVsTwo = true; const bool shipped = gCfg.assists; gCfg.assists = true; ForgetLeads();

    ck("INI entregue: assistencias ligadas, F8, F9, L3, 8 s", shipped && gCfg.team[0].assistKey == 0x77 && gCfg.team[1].assistKey == 0x78 && gCfg.assistButton == 0x40 && gCfg.assistCooldown == 480 && gCfg.icon && gCfg.remember && gCfg.tagCancel && gCfg.cancelWindow == 20 && gCfg.comboSwaps == 1 && gCfg.cancelHold == 12);
    team(); ask(0); tick(2);
    ck("F8: a reserva real do P1 entra com o golpe registrado, nao o EX", gXfer == 1 && gXferCh == B && gXferCmd == mIce && !gBadArgs);
    ck("alvo e so o rival; visivel, com colisao, virada para ele", sim(B).foe == E && !sim(B).hidden && sim(B).solid == 1 && sim(B).face == kFaceOpponentNow);
    ck("entra atras do parceiro, no mesmo chao", sim(B).pos.x == -160.f && sim(B).pos.z == 7.f);
    ck("so a reserva fica protegida", B->at<int>(0xA88) > 0 && A->at<int>(0xA88) == 0 && !sim(A).script && sim(A).pos.x == -100.f);
    ask(0); tick(3); ask(0); tick(3); ck("apertos repetidos nao repetem", gXfer == 1);
    tick(30); ck("fim do golpe: volta ao banco, sem troca", benched(B) && gBenchCalls == 1 && gSwaps == 0 && !gSwapped);
    ck("dano passou pela vida do rival; vidas da equipe intactas", life(E) > .89f && life(E) < .91f && life(A) == 1.f && life(B) == 1.f && life(D) == 1.f);
    ask(0); tick(300); ck("intervalo bloqueia novo pedido", gXfer == 1); tick(200); ask(0); tick(3); ck("e libera depois de 8 s", gXfer == 2);

    team(); ask(1); tick(2); ck("F9: so a equipe do P2, contra o P1", gXfer == 1 && gXferCh == D && gXferCmd == mShock && sim(D).foe == A && sim(D).pos.x == 160.f && sim(B).hidden);
    ask(0); tick(2); ck("intervalos independentes: P1 chama durante o golpe do P2", gXfer == 2 && gXferCh == B); tick(40); ck("as duas voltam ao banco", benched(B) && benched(D) && gBenchCalls == 2);
    team(); ask(0); ask(1); tick(3); ck("assistencias simultaneas", gXfer == 2 && !sim(B).hidden && !sim(D).hidden); tick(40); ck("e as duas terminam", benched(B) && benched(D) && life(A) < 1.f && life(E) < 1.f);
    team(); sim(A).pos.x = -480.f; ask(0); tick(2); ck("no canto: posicao limitada pela arena", sim(B).pos.x == -500.f);
    team(); sim(A).pos.x = 200.f; ask(0); tick(2); ck("lados trocados: entra atras do parceiro", sim(B).pos.x == 260.f);
    team(); A->at<unsigned>(off::ChFlags) |= 8; sim(A).pos.z = 90.f; ask(0); tick(2); ck("parceiro no ar: entra na altura do rival no chao", gXfer == 1 && sim(B).pos.z == 7.f);

    team(); hit(A, 2.f); run(90); gFakeAssist[0] = true; run(130); ck("reserva derrotada: assistencia bloqueada", gSwapped && gXfer == 0);
    team(); A->at<int>(off::ChReacting) = 1; ask(0); tick(60); const bool w0 = gXfer == 0; A->at<int>(off::ChReacting) = 0; tick(2); ck("apanhando nao chama ajuda; pedido espera ate 2 s", w0 && gXfer == 1);
    team(); gCine = 1; ask(0); tick(130); gCine = 0; tick(60); ck("cinematica: pedido vence sem entrar", gXfer == 0);
    team(); gRulesOk = 0; ask(0); tick(3); ck("regra do proprio golpe recusa: nada muda", gXfer == 0 && sim(B).hidden == 1 && gBenchCalls == 0); gRulesOk = 1; tick(30); ask(0); tick(3); ck("e novo pedido funciona em seguida", gXfer == 1);
    team(); ask(0); tick(8); gCine = 1; tick(2); ck("X-Ray no meio: a reserva sai na hora", benched(B)); gCine = 0;
    team(); gDur = 9999; ask(0); tick(170); const bool in = !sim(B).hidden; tick(20); ck("golpe que nao termina: sai em 3 s", in && benched(B));
    team(); gDur = 0; gDmg = 0.f; ask(0); tick(8); ck("golpe que nao comeca: sai logo", gXfer == 1 && benched(B));

    // troca e assistencia
    team(); gDur = 40; ask(0); tick(3); gFakeKey[0] = true; tick(10); const bool held = gSwaps == 0; run(60); ck("troca pedida durante a assistencia espera e acontece", held && gSwaps == 1 && gSwapped && B->at<int>(0xA88) == 0);
    team(); reg(A, "pFuncShockProjectile"); gFakeKey[0] = true; tick(4); ask(0); tick(3); ck("assistencia pedida durante a troca espera", gXfer == 0 && gSwaps == 1); run(60); ck("e usa quem ficou no banco", gXfer == 1 && gXferCh == A && sim(A).foe == E);
    team(); gFakeKey[0] = true; ask(0); tick(3); ck("os dois juntos: a troca tem preferencia", gSwaps == 1 && gXfer == 0);
    team(); gDur = 60; ask(0); tick(5); gFakeKey[1] = true; tick(4); ck("rival troca no meio: o alvo passa a ser quem entrou", gSwaps2 == 1 && sim(B).foe == D); run(80); ck("e as duas acoes terminam", benched(B) && D->at<int>(0xA88) == 0);
    // KO
    team(); gDur = 60; ask(0); tick(3); hit(A, 2.f); ck("KO do principal durante a assistencia: round segue", winner() == 0); tick(3); const bool left = benched(B); run(90); ck("a reserva sai do golpe e entra como substituta, viva", left && gSwaps == 1 && gSwapped && life(B) == 1.f && B->at<int>(0xA88) == 0 && winner() == 0);
    team(); gDmg = 2.f; ask(0); tick(12); ck("assistencia pode nocautear o primeiro do rival", winner() == 0); run(90); ck("e o parceiro dele entra", gSwaps2 == 1 && gSwapped2 && benched(B));
    team(); hit(E, 2.f); run(90); gDmg = 2.f; ask(0); tick(12); ck("mas nunca o ultimo: o round fica para o principal", life(D) > rules::kDeadLine && life(D) <= rules::kAssistFloor && winner() == 0);
    run(100); ck("sem trava fora do golpe da reserva", !hold(D)); hit(D, 1.f); ck("o golpe do principal encerra o round", life(D) == 0.f && winner() == 1);
    team(); gDur = 60; hit(E, 2.f); run(90); ask(0); tick(3); const bool sh = !hold(D); life(D) = .3f; G->at<int>(off::GfgTimer) = 0; ck("tempo acaba durante a assistencia: decisao normal", sh && winner() == 1 && !hold(D) && life(D) == 0.f);
    G->at<unsigned>(off::GfgFlags) = 0; tick(3); ck("e a reserva sai da arena", benched(B));
    team(); gDur = 200; ask(0); ask(1); tick(5); G->at<unsigned>(off::GfgFlags) = 0; tick(2); ck("fim de round recolhe as duas", benched(B) && benched(D));
    team(); gDur = 200; ask(0); tick(5); const int bc = gBenchCalls; round(); ck("round novo com assistencia em curso: recolhida uma vez", benched(B) && gBenchCalls == bc + 1 && life(B) == 1.f); gDur = 20; run(60); ask(0); tick(3); ck("e o intervalo recomeca livre", gXfer == 2);
    team(); gDur = 200; ask(0); tick(5); lineup(); tick(3); ck("partida nova: processo antigo nao toca em ninguem", !sim(B).script && !sim(B).solid); for (Fib& x : gFib) if (x.h) { DeleteFiber(x.h); x = {}; }
    team(); gNoProc = true; ask(0); tick(3); ck("processo perdido: nada entra", gXfer == 0 && sim(B).hidden == 1); gNoProc = false; gFakeKey[0] = true; tick(230); ask(0); run(700); ask(0); tick(3); ck("e o vigia devolve as assistencias", gXfer >= 1);
    team(); G->at<int>(off::GfgMode) = 5; ask(0); tick(5); ck("outros modos: nenhuma assistencia", gXfer == 0); G->at<int>(off::GfgMode) = kModeVersus;
    team(); ((Obj*)gInfo)->at<int>(off::GiOnline) = 1; ask(0); tick(5); ck("online: nenhuma assistencia", gXfer == 0); ((Obj*)gInfo)->at<int>(off::GiOnline) = 0;
    team(); gCfg.assists = false; ask(0); tick(5); gFakeKey[0] = true; run(60); ck("desligada no INI: sem assistencia, trocas normais", gXfer == 0 && gSwaps == 1); gFakeAssist[0] = false; gCfg.assists = true;

    // 0.0.7: so o golpe da reserva tem piso; o do principal decide o round no mesmo instante
    team(); hit(E, 2.f); run(90); gDur = 60; ask(0); tick(3); strike(B, D, 5.f); const bool fl = gHoldIn && life(D) > rules::kDeadLine && !hold(D); strike(A, D, 5.f); ck("com a assistencia em campo, o golpe do principal finaliza", fl && !gHoldIn && life(D) == 0.f && winner() == 1);
    team(); hit(E, 2.f); run(90); hk::DamageMe(D, 5.f, 5.f, B, 0, 0, 0, nullptr, 0); const bool f1 = life(D) > rules::kDeadLine; hk::DamageMe(D, 5.f, 5.f, nullptr, 0, 0, 0, nullptr, 0); ck("dano por script: piso so para a reserva", f1 && life(D) == 0.f);
    team(); hit(A, 2.f); run(90); strike(D, B, 5.f); ck("vale para as duas equipes", life(B) > rules::kDeadLine); strike(E, B, 5.f); ck("e o principal do P2 finaliza", life(B) == 0.f && winner() == 2);
    // historico de botoes
    { static BYTE pad[0x300]; ((Obj*)pad)->at<int>(0) = 2; ((Obj*)gP1)->at<void*>(off::PiGamepad) = pad; BYTE* log = (BYTE*)gBase + kRvaSwitchLogs + 2 * kSwitchLogSize; memset(log, 0x5A, kSwitchLogSize); gWipe = log;
      team(); ask(0); tick(3); bool same = gXfer == 1; for (unsigned k = 0; k < kSwitchLogSize; ++k) same &= log[k] == 0x5A; ck("comandos do principal sobrevivem ao inicio da assistencia", same); gWipe = nullptr; ((Obj*)gP1)->at<void*>(off::PiGamepad) = nullptr; run(60); }
    team(); gCleans = 0; ask(0); tick(8); gCine = 1; tick(3); gCine = 0; const int cl = gCleans; ck("golpe interrompido limpa os objetos da reserva", cl == 1); team(); gCleans = 0; ask(0); run(60); ck("golpe concluido deixa o projetil seguir", gCleans == 0);
    Cancels();
    Cpu();

    // golpes
    gCmds = 0; load("CHAR_Raiden_A", "CHAR_Scorpion_A"); reg(B, "pFuncSlide"); reg(D, "pFuncFly"); go(); sim(A).pos = { -100, 0, 7 }; sim(E).pos = { 100, 0, 7 }; gXfer = 0; ask(0); ask(1); tick(3); ck("usa o segundo da lista se faltar o primeiro; sem golpe conhecido, nao entra", gXfer == 1 && gXferCh == B); run(60);
    gCfg.twoVsTwo = false; gCmds = 0; load("CHAR_Raiden_A", "CHAR_Scorpion_A"); reg(B, "pFuncIceBall"); round(); run(60); sim(A).pos = { -100, 0, 7 }; sim(E).pos = { 100, 0, 7 }; gXfer = 0; gDmg = 2.f; ask(0); ask(1); tick(12);
    ck("2v1: P1 tem assistencia, P2 nao; ela nao decide o round", gXfer == 1 && winner() == 0 && life(E) > rules::kDeadLine); run(100); ck("2v1: trava removida do rival", !hold(E)); hit(E, 2.f); ck("2v1: principal encerra", winner() == 1); gCfg.twoVsTwo = true; gDmg = .1f;

    // tabela: cada lutador (ou variacao) no banco usa o primeiro golpe da sua linha
    int okMoves = 0, rows = 0; gTraits = true;
    auto fromTable = [](const char* who, const char* moves) {
        char name[64], trait[64], fn[64]; strcpy_s(name, who); const size_t l = strlen(who); const bool var = isdigit((BYTE)who[l - 1]) != 0; if (var) name[l - 1] = 0;
        char ch[80]; sprintf_s(ch, "CHAR_%s_A", name); sprintf_s(trait, "TRAIT_%s", who); ForgetLeads(); for (BYTE* p : { gP1, gP2 }) ((Obj*)p)->at<int>(off::PiNumTraits) = 0;
        if (var) fAddTrait((Obj*)gP1, "", trait, 1);
        gCmds = 0; load(ch, "CHAR_Scorpion_A"); strcpy_s(fn, "pFunc"); strncat_s(fn, moves, strcspn(moves, ",")); Obj* m = reg(A, fn); go(); gFakeKey[0] = true; run(60);
        sim(A).pos = { -100, 0, 7 }; sim(B).pos = { -100, 0, 7 }; sim(E).pos = { 100, 0, 7 }; gXfer = 0; ask(0); tick(3); const bool r = gXfer == 1 && gXferCh == A && gXferCmd == m; run(60); return r;
    };
    for (const AssistMove& m : kAssistMoves) { ++rows; const bool r = fromTable(m.who, m.moves); okMoves += r; if (!r) printf("     sem golpe: %s\n", m.who); }
    ck("todas as linhas da tabela funcionam com o lutador no banco", okMoves == rows && rows == 37); ck("Jason usa Closeline; Ferra/Torr so na variacao Lackey", fromTable("Jason", "Closeline") && !fromTable("MasterMale", "TuckNCharge") && !fromTable("MasterMale1", "TuckNCharge") && fromTable("MasterMale3", "BowlGirlTrait"));
    gTraits = false; ForgetLeads(); for (BYTE* p : { gP1, gP2 }) ((Obj*)p)->at<int>(off::PiNumTraits) = 0;

    // controle
    BYTE p0[0x300]{}, p1[0x300]{}; int i = 0; for (BYTE* p : { p0, p1 }) { Obj* o = (Obj*)p; o->at<int>(0) = i++; for (int k = 0; k < 16; ++k) o->at<unsigned>(off::GpSwitchMap + k * 4) = 1u << k; }
    ((Obj*)gP1)->at<void*>(off::PiGamepad) = p0; ((Obj*)gP2)->at<void*>(off::PiGamepad) = p1; team();
    ((Obj*)p1)->at<unsigned>(off::GpButtons) = 0x400; run(30); ck("L3 do P2: assistencia so do P2, sem troca", gXfer == 1 && gXferCh == D && gSwaps2 == 0); ((Obj*)p0)->at<unsigned>(off::GpButtons) = 0x800; run(30); ck("R3 do P1: so troca", gXfer == 1 && gSwaps == 1);
    ((Obj*)gP1)->at<void*>(off::PiGamepad) = ((Obj*)gP2)->at<void*>(off::PiGamepad) = nullptr;
    // HUD
    gCfg.hud = true; auto hud = [](int k) { ui::FightHud h{}; FightView(h); return h.team[k]; };
    team(); const bool r0 = hud(0).assist == ui::kAssistReady && hud(1).assist == ui::kAssistReady; ask(0); tick(5); const bool r1 = hud(0).assist == ui::kAssistActive && hud(1).assist == ui::kAssistReady; run(40); const auto t = hud(0); ck("HUD: pronta, atacando e intervalo", r0 && r1 && t.assist == ui::kAssistWait && t.assistWait > .85f && t.assistWait < 1.f);
    hit(A, 2.f); run(90); ck("HUD: parceiro derrotado = fora", hud(0).assist == ui::kAssistDown); gCfg.assists = false; ck("HUD: sem a faixa quando desligada", hud(0).assist == ui::kAssistOff); gCfg.assists = true;
    gCmds = 0; load("CHAR_Raiden_A", "CHAR_Scorpion_A"); go(); ck("HUD: personagem sem golpe = indisponivel", hud(0).assist == ui::kAssistNone); gCfg.hud = false;
    // icone
    static char icon[128]; static Obj* who; put(nat::GetFightHUD_rva, (void*)+[](Obj*) { return G; }); put(nat::SetTraitImage_rva, (void*)+[](Obj*, Obj* c, const char* p) { who = c; strcpy_s(icon, p); });
    gTraits = true; ForgetLeads(); for (BYTE* p : { gP1, gP2 }) ((Obj*)p)->at<int>(off::PiNumTraits) = 0; fAddTrait((Obj*)gP1, "", "TRAIT_Raiden1", 1); team(); gFakeKey[0] = true; run(60);
    const bool ic = who == B && strstr(icon, "ui_lib_CharTraits/SubZero_"); gFakeKey[0] = true; run(60); ck("icone de variacao acompanha a troca, ida e volta", ic && who == A && strstr(icon, "Raiden_ThunderGod"));
    who = nullptr; gCfg.icon = false; gFakeKey[0] = true; run(60); ck("icone desligavel", !who && gSwaps == 3); gCfg.icon = true; gTraits = false; for (BYTE* p : { gP1, gP2 }) ((Obj*)p)->at<int>(off::PiNumTraits) = 0; ForgetLeads();
    gFibers = false;
}
static void Remember(const wchar_t* base) {                                    // duplas gravadas em arquivo do proprio mod
    wchar_t f[MAX_PATH]; swprintf_s(f, L"%s.duplas.ini", base); DeleteFileW(f); const Config keep = gCfg; gCfg.remember = true;
    LoadTeams(f); ck("sem arquivo de duplas: vale o INI", !gCfg.team[0].chosen && !strcmp(gCfg.team[0].reserve, "CHAR_SubZero_B"));
    strcpy_s(gCfg.team[1].reserve, "CHAR_Scorpion_A"); strcpy_s(gCfg.team[1].trait, "TRAIT_Scorpion2"); gCfg.team[1].chosen = true; SaveTeams();
    gCfg = keep; gCfg.remember = true; LoadTeams(f); ck("ultima dupla volta ao reabrir, so a que foi escolhida", gCfg.team[1].chosen && !strcmp(gCfg.team[1].reserve, "CHAR_Scorpion_A") && !strcmp(gCfg.team[1].trait, "TRAIT_Scorpion2") && !gCfg.team[0].chosen);
    WritePrivateProfileStringW(L"MKXTag", L"Reserve", L"..\\..\\x", f); gCfg = keep; gCfg.remember = true; LoadTeams(f); ck("nome invalido no arquivo e ignorado", !gCfg.team[0].chosen && !strcmp(gCfg.team[0].reserve, "CHAR_SubZero_B"));
    gCfg = keep; gCfg.remember = false; LoadTeams(f); ck("lembrar desligado: arquivo ignorado", !gCfg.team[1].chosen); gCfg = keep; DeleteFileW(f);
}
static void Brains() {                                                          // decisoes puras, um tick por chamada
    using namespace cpu; const Options all{ true, true, true };
    auto base = [](float me, float mate, float skill) { View v{}; v.own = { { true, me, 1.f, false }, { true, mate, 1.f, mate <= 0.f } }; v.skill = skill; v.gap = 300.f; v.swapReady = v.assistReady = true; return v; };
    struct Count { int swap, cancel, assist, gap; };
    auto play = [&](View v, Options o, int ticks, unsigned seed, bool flip = false) {
        Brain b{ seed }; Count c{ 0, 0, 0, 1 << 30 }; int last = -1;
        for (int t = 0; t < ticks; ++t) { const Act a = Step(b, v, o); if (a == kSwap || a == kCancel) { if (last >= 0 && t - last < c.gap) c.gap = t - last; last = t; if (flip) { const auto x = v.own.active; v.own.active = v.own.partner; v.own.partner = x; } } c.swap += a == kSwap; c.cancel += a == kCancel; c.assist += a == kAssist; }
        return c;
    };
    ck("CPU: niveis nativos viram 0% a 100%", Skill(2) == 0.f && Skill(15) == 1.f && Skill(7) > .3f && Skill(7) < .5f && Skill(-1.f) == Skill(3.f) && Skill(3.4e38f) == Skill(3.f));
    auto none = [&](View v, Options o) { int n = 0; for (unsigned k = 1; k <= 20; ++k) { const Count c = play(v, o, 1800, k * 7919); n += c.swap + c.cancel; } return n == 0; };
    ck("CPU: vida cheia nao troca", none(base(1.f, 1.f, 1.f), all)); ck("CPU: parceiro pior ou derrotado nao entra", none(base(.2f, .22f, 1.f), all) && none(base(.05f, 0.f, 1.f), all));
    { View v = base(.1f, .9f, 1.f); v.selfReacting = true; ck("CPU: apanhando nao pede nada", none(v, all) && play(v, all, 1800, 5).assist == 0); v.selfReacting = false; v.swapReady = v.assistReady = false; ck("CPU: respeita os intervalos do Tag", none(v, all) && play(v, all, 1800, 5).assist == 0); }
    { View v = base(.1f, .9f, 1.f); ck("CPU: opcoes desligadas no INI", none(v, { false, false, false }) && play(v, { false, false, false }, 1800, 5).assist == 0 && play(v, { false, false, true }, 3600, 5).assist > 0 && play(v, { true, false, false }, 290, 5).swap == 1); }
    { int easy = 0, hard = 0; for (unsigned k = 1; k <= 200; ++k) { easy += play(base(.2f, .9f, 0.f), { true, false, false }, 60, k * 104729).swap; hard += play(base(.2f, .9f, 1.f), { true, false, false }, 60, k * 104729).swap; } ck("CPU: mais dificil reage mais rapido", hard > easy * 2 && easy < 200); }
    { bool ok = true, varied = false; int first = 0; for (unsigned k = 1; k <= 50; ++k) { const Count c = play(base(.1f, .3f, 1.f), all, 7200, k * 31337); ok &= c.gap >= 300 && c.swap <= 15; if (k == 1) first = c.gap; else varied |= c.gap != first; } ck("CPU: trocas com 5 s ou mais entre elas, e intervalo variado", ok && varied); }
    { bool ok = true; for (unsigned k = 1; k <= 50; ++k) ok &= play(base(.1f, .9f, 1.f), all, 7200, k * 31337, true).swap == 1; ck("CPU: nao fica indo e voltando", ok); }
    { View v = base(1.f, 1.f, 1.f); v.landed = v.foeReacting = v.attacking = v.mayCancel = true; v.assistReady = false; int c1 = 0, c0 = 0, off = 0, once = 0;
      for (unsigned k = 1; k <= 300; ++k) { v.combo = 2; v.mayCancel = true; Count c = play(v, all, 60, k * 15485863); c1 += c.cancel; once += c.cancel > 1; off += play(v, { true, false, true }, 60, k * 15485863).cancel; v.mayCancel = false; c0 += play(v, all, 60, k * 15485863).cancel; }
      ck("CPU: Tag Cancel as vezes, uma vez por acerto, so quando a regra permite", c1 > 40 && c1 < 160 && !once && !c0 && !off); }
    { View v = base(1.f, 1.f, 1.f); v.contact = true; const int far_ = play(v, all, 7200, 9).assist; v.gap = 150.f; const int near_ = play(v, all, 7200, 9).assist; v.foeAir = true; const int air = play(v, all, 7200, 9).assist; ck("CPU: golpe corpo a corpo so de perto e com rival no chao", !far_ && near_ > 0 && !air); }
}
static void Perf(const wchar_t* base) {
    perf::Window w; for (int i = 0; i < 99; ++i) w.add(16.6, false); w.add(50.0, true);
    ck("diagnostico: contas", w.n == 100 && w.over20 == 1 && w.over33 == 1 && w.worst == 50.0 && w.worstAct == 50.0 && w.pct(.5) > 16.5 && w.pct(.5) <= 16.75 && w.pct(.99) <= 16.75);
    wchar_t f[MAX_PATH]; swprintf_s(f, L"%s_desempenho.csv", base); perf::Frame(); perf::Open(f); perf::Tick(true, true, 0, 0); for (int i = 0; i < 80; ++i) perf::Frame(); perf::Tick(true, true, 2, 1); perf::Frame(); perf::Tick(false, false, 2, 1); perf::Frame(); perf::Reset();
    char b[2048]{}; FILE* h = _wfopen(f, L"rb"); if (h) { fread(b, 1, sizeof b - 1, h); fclose(h); } const char* l = strchr(b, '\n'); int semi = 0, head = 0; for (const char* c = b; l && c < l; ++c) head += *c == ';'; for (const char* c = l; c && *c; ++c) semi += *c == ';';
    ck("diagnostico: uma linha de luta com todas as colunas", l && head == 16 && semi == 16 && strstr(l, ";luta;tag;80;") && strstr(l, ";2;1;")); DeleteFileW(f);
}
static void Failure() {                                                         // por ultimo: desativa o Tag ate o fim do processo
    gFibers = true; gCfg.twoVsTwo = true; gCfg.assists = true; team(); gThrow = true; ask(0); tick(3); gThrow = false;
    ck("excecao no golpe: reserva recolhida, trava solta, Tag desligado", sim(B).hidden == 1 && !hold(E) && !hold(A)); hit(E, 2.f); ck("e a luta segue pelas regras do jogo", winner() == 1); gFibers = false;
}
int wmain(int, wchar_t** v) {
    FILE* f = _wfopen(v[1], L"rb"); if (!f) return 2;
    fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
    BYTE* m = (BYTE*)VirtualAlloc(nullptr, n, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!m || fread(m, 1, n, f) != (size_t)n) return 2;
    fclose(f); gBase = (uintptr_t)m; OpenLog(v[3]);
    static const struct { uint32_t site; void* fn; } H[] = {
#define NATIVE(...)
#define HOOK(id, s, o) { s, (void*)&hk::id },
#include "native.def"
    };
    m[0x4A172E] ^= 1; BYTE before[5]; memcpy(before, m + 0x49156F, 5);
    ck("site alterado: recusa e nao toca em nenhum gancho", !InstallHooks(false) && !memcmp(before, m + 0x49156F, 5));
    m[0x4A172E] ^= 1;
    BYTE ub[5]; memcpy(ub, m + 0x29DCA, 5); ck("instalacao; ganchos da interface continuam intactos", InstallHooks(false) && !memcmp(ub, m + 0x29DCA, 5));
    m[0x68555] ^= 1; ck("interface recusada sozinha: Tag continua instalado", !InstallHooks(true) && !memcmp(ub, m + 0x29DCA, 5) && target(0x49156F)[0] == 0xFF); m[0x68555] ^= 1;
    ck("instalacao da interface", InstallHooks(true));
    bool ok = true;
    for (auto& h : H) { if (h.site == 0x79A31 || h.site == 0x65D2D) continue; BYTE* t = target(h.site); ok = ok && t[0] == 0xFF && t[1] == 0x25 && *(int*)(t + 2) == 0 && *(void**)(t + 6) == h.fn; }
    ck("chamadas chegam ao destino certo pelos trampolins", ok);
    ck("segunda instalacao recusada", !InstallHooks(false));
    { BYTE a[5], b[5]; memcpy(a, m + 0x79A31, 5); memcpy(b, m + 0x65D2D, 5); m[0x65D2D] = 0xE8; const bool no = !InstallHooks(kHooksMenu) && !memcmp(a, m + 0x79A31, 5); m[0x65D2D] = 0xE9;
      ck("ganchos do menu: recusa sem tocar em nada; depois instala os dois", no && InstallHooks(kHooksMenu) && m[0x79A31] == 0xE9 && *(void**)(target(0x79A31) + 6) == (void*)&hk::MenuAccepted && *(void**)(target(0x65D2D) + 6) == (void*)&hk::SetGameMode); }
    LoadConfig(v[2]);
    ck("INI entregue", gCfg.enabled && !gCfg.tagOn && gCfg.nativeMenu && gCfg.ui && gCfg.hud && gCfg.menu && gCfg.hudGap == 4.f && gCfg.menuY == 150.f && gCfg.twoVsTwo && gCfg.cpuSwap && gCfg.cpuAssist && gCfg.cpuCancel && gCfg.perf && gCfg.contactForward == 90 && !strcmp(gCfg.team[0].reserve, "CHAR_SubZero_B") && !strcmp(gCfg.team[0].trait, "TRAIT_Subzero1") && gCfg.team[0].key == 0x75 && gCfg.team[0].padIndex == -1
        && !strcmp(gCfg.team[1].reserve, "CHAR_Raiden_A") && !strcmp(gCfg.team[1].trait, "TRAIT_Raiden1") && gCfg.team[1].key == 0x76 && gCfg.team[1].padIndex == -1 && gCfg.padButton == 0x80 && gCfg.cooldown == 48 && gCfg.startDelay == 60 && gCfg.koTimeout == 600);
    gCfg.nativeMenu = false; gCfg.tagOn = true; gCfg.cpuSwap = gCfg.cpuAssist = gCfg.cpuCancel = gCfg.perf = false; Brains(); Perf(v[3]); Remember(v[3]); const bool as = gCfg.assists, ic = gCfg.icon; gCfg.menu = gCfg.hud = gCfg.ui = gCfg.assists = gCfg.icon = false;
    puts("-- modo 2v1 (regressao da 0.0.3)"); gCfg.twoVsTwo = false; Rules(); Reserve(); Match();
    puts("-- modo 2v2"); gCfg.twoVsTwo = true; Duo();
    puts("-- assistencias"); gCfg.assists = as; gCfg.icon = ic; Assists();
    puts("-- interface"); gCfg.assists = gCfg.icon = false; Interface();
    puts("-- falha"); Failure();
    LoadConfig(L"C:\\nao_existe\\x.ini"); ck("sem INI fica desligado", !gCfg.enabled);
    wchar_t bi[MAX_PATH]; swprintf_s(bi, L"%s.bad.ini", v[3]);
    WritePrivateProfileStringW(L"MKXTag", L"Reserve", L"..\\..\\x", bi); WritePrivateProfileStringW(L"MKXTag", L"CooldownTicks", L"-5", bi); WritePrivateProfileStringW(L"MKXTag", L"Enabled", L"7", bi);
    LoadConfig(bi); ck("INI invalido cai em valores seguros", !gCfg.enabled && !*gCfg.team[0].reserve && gCfg.cooldown == 48 && !gCfg.assists && gCfg.assistCooldown == 480);
    ck("executavel estranho recusado", !VerifyExecutable());
    printf("falhas: %d\n", bad); return bad;
}
