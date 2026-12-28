#include "tag.h"
#include "support.h"
#include "rules.h"
#include "tagview.h"
#include "assist_moves.h"
#include "cpu.h"
#include "perf.h"
#include "hud_native.h"
#include <cwchar>
#include <intrin.h>
#include <cmath>
#include <cstring>

// Tudo aqui roda na thread do jogo: os ganchos sao chamadas do proprio motor e a troca
// ocorre dentro de um MKProc nativo, como as demais rotinas que usam MKProcSleep.
// Cada equipe tem o seu Side; nada do estado de uma e lido para decidir a troca da outra.

struct Reserve {
    bool on, hasTrait;
    unsigned slot;                     // SlotID dos pacotes; o bucket do lutador precisa ser o mesmo
    char name[64], trait[64];
};
constexpr int kMoves = 3;
struct MoveSet { Obj* who; int n; unsigned hash[kMoves]; char name[kMoves][24]; bool contact[kMoves]; };   // golpes de assistencia que o lutador tem registrados
struct Assist {
    bool busy, fielded, stop;          // processo criado; reserva na arena; pedido de saida antecipada
    bool quiet;                        // pedido da CPU: recusa nao vai para o log
    int  wanted, ticks, cooldown;
    unsigned id, count;                // id muda a cada assistencia: um processo antigo se reconhece e sai
    MoveSet set[2];                    // titular, reserva
};
struct Combo {                         // o que esta equipe esta fazendo; a contagem e o dano sao os do jogo
    Obj* by; int since;                // ultimo acerto real (nao defendido) e ticks desde entao
    int  hits, swaps, share[2];        // share: acertos do ativo e de quem estava no banco ou entrou depois
    Obj* starter; float damage;
};
struct Side {
    char lead[64], leadTrait[64];      // titular e sua variacao
    int     index;                     // PLAYER_INFO: 0 = P1, 1 = P2
    Reserve res;
    // round
    Obj*  down[2];                     // membros derrotados neste round
    bool  live;                        // round em disputa
    bool  pending;                     // ativo abatido, parceiro ainda nao entrou
    int   wait, hardWait, retry;       // ticks de espera da entrada automatica
    int   roundTicks, wanted;          // wanted: ticks restantes do pedido de troca
    // troca
    bool  busy, substitute, inNative;  // processo criado; e entrada automatica; dentro de TagSwapBackupAndPrimary
    int   busyTicks, cooldown;
    bool  cancel;                      // esta troca corta um golpe que acertou
    bool  onlyCancel, quiet;           // pedido da CPU: so vale como Tag Cancel; recusa nao vai para o log
    cpu::Brain cpu;
    Combo combo;
    Assist as;
    // interface
    Obj*    extra;                     // o lutador que entrou como reserva
    unsigned swaps, cancels, duos; int duoHits;
    wchar_t leadName[32], extraName[32], leadVar[32], extraVar[32];
    void newRound() { down[0] = down[1] = nullptr; live = pending = false; combo = {}; onlyCancel = quiet = false; cpu.plan = cpu::kNone; cpu.combo = 0; wait = hardWait = retry = roundTicks = wanted = 0; }
};
static Side gSide[2];
static struct { Obj* mission; int missionId; bool active, both; } gS;   // partida para a qual as reservas foram preparadas
static TraitDef gTrait[2];             // variacao da reserva; strings pertencem ao alocador do jogo
static struct { char lead[64], trait[64], reserve[64]; } gLast[2];      // ultimo titular real, para revanche iniciada com a reserva em campo
static bool gDead, gExtraSlot;         // gExtraSlot: SLOT_PLAYER3 tem pacotes nossos
static int  gGap;                      // ticks ate a proxima TagSwap de qualquer equipe
constexpr int kWantedTicks = 120;      // um pedido espera ate 2 s pelo momento permitido
constexpr int kGapTicks = 6;           // duas trocas pedidas juntas saem com 0,1 s de diferenca: a rotina nativa recarrega bancos de som

static void Surrender(Side& s);
static void EndAssist(Side& s);
static void Fail(const char* where, unsigned code) {
    if (!gDead) for (Side& s : gSide) __try { if (s.as.busy) EndAssist(s); Surrender(s); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    gDead = true; gS.active = false;
    for (Side& s : gSide) s.busy = s.inNative = false;
    Log("ERRO em %s (%08X): Tag desativado ate reiniciar o jogo", where, code);
}
#define GUARDED(where, body) \
    __try body __except (EXCEPTION_EXECUTE_HANDLER) { Fail(where, GetExceptionCode()); }

// ---------------------------------------------------------------- utilitarios
static FStr View(const char* s) { int n = static_cast<int>(strlen(s)) + 1; return { const_cast<char*>(s), n, n }; }
static void GameFree(void* p) {
    if (!p) return;
    Obj* m = Global(kRvaGMalloc);
    reinterpret_cast<void (*)(Obj*, void*)>(m->at<void**>(0)[6])(m, p);       // GMalloc->Free
}
static const char* Text(const FStr& s) { return s.num > 0 && s.data ? s.data : ""; }
static Obj* Player(int i) { Obj* g = Global(kRvaGFG); return g ? g->at<Obj*>(off::GfgPlayers + i * 8) : nullptr; }
static float Life(Obj* c) { return c->at<float>(off::ChLife); }

static bool Online() {
    Obj *gi = Global(kRvaGGameInfo), *on = Global(kRvaGOnline);
    return !gi || !on || gi->at<int>(off::GiOnline) || on->at<int>(off::OnlineActive);
}
static bool ModeAllowed() {
    Obj *g = Global(kRvaGFG), *gi = Global(kRvaGGameInfo);
    return g && gi && !Online() && g->at<int>(off::GfgMode) == kModeVersus && !(gi->at<unsigned>(off::GiRunFlags) & kRunFlagsBlocked);
}
static bool SessionValid() {
    if (!gS.active || gDead || !ModeAllowed()) return false;
    Obj* m = nat::GetMission()();
    return m && m == gS.mission && m->at<int>(off::ObjId) == gS.missionId;
}

// ---------------------------------------------------------------- 1) preparar a reserva
// Elenco nativo (GCharacterList): a mesma lista e as mesmas duas consultas do menu de selecao.
static CharItem* Roster(int& n) {
    TArr& l = *reinterpret_cast<TArr*>(gBase + kRvaCharList);
    n = l.data ? l.num : 0;
    return reinterpret_cast<CharItem*>(l.data);
}
static const char* NameOf(FName f) {
    TArr& t = *reinterpret_cast<TArr*>(gBase + kRvaNames);
    const char* e = f.index >= 0 && f.index < t.num ? reinterpret_cast<const char**>(t.data)[f.index] : nullptr;
    return e ? e + 0x10 : "";
}
static CharItem* Find(const char* name) {
    int n; CharItem* c = Roster(n);
    for (int i = 0; i < n; ++i) if (!_stricmp(NameOf(c[i].name), name)) return c + i;
    return nullptr;
}
static bool Available(CharItem* c) { return nat::IsUnlocked()(c, 0) && nat::IsAssetInstalled()(NameOf(c->name)); }
static void Explain(const char* role, const char* name) {
    CharItem* c = Find(name);
    if (!c) { Log("%s %s: nao existe no elenco", role, name); return; }
    Log("%s %s: instalado=%d desbloqueado=%d (item %d/%08X, marcas %X, grupo %s)", role, name,
        nat::IsAssetInstalled()(name) != 0, nat::IsUnlocked()(c, 0) != 0, c->page, c->bit, c->flags, NameOf(c->parent));
}
// Devolve o personagem pedido ou, se ele nao estiver disponivel, outro traje liberado do mesmo lutador.
// avoid = titular da equipe e reserva da outra: assim nenhum lutador aparece mais de duas vezes.
static bool Avoided(const char* n, const char* const (&avoid)[2]) { return !_stricmp(n, avoid[0]) || !_stricmp(n, avoid[1]); }
// other: escolhida no painel; se for a mesma skin do titular, vale outra skin do mesmo lutador.
static const char* Pick(const char* name, const char* const (&avoid)[2], bool other = false) {
    if (!*name || (!other && Avoided(name, avoid))) return nullptr;
    CharItem* want = Find(name);
    if (want && Available(want) && !Avoided(name, avoid)) return NameOf(want->name);
    Explain("reserva", name);
    if (!want) return nullptr;
    auto same = [](FName a, FName b) { return a.index == b.index && a.number == b.number; };
    const FName root = want->parent.index > 0 ? want->parent : want->name;    // traje principal do lutador
    int n; CharItem* c = Roster(n);
    for (int i = 0; i < n; ++i)
        if ((same(c[i].name, root) || same(c[i].parent, root)) && Available(c + i) && !Avoided(NameOf(c[i].name), avoid)) {
            Log("usando outro traje liberado: %s", NameOf(c[i].name));
            return NameOf(c[i].name);
        }
    return nullptr;
}
static const char* LeadTrait(int side) {
    Obj* p = Player(side);
    return p && p->at<int>(off::PiNumTraits) > 0 ? Text(p->at<TraitDef>(off::PiTrait0).name) : "";
}
static size_t TeamOffset(int side) { return side ? off::MiEnemies : off::MiPlayers; }
// Escolhe a reserva de uma equipe e a inclui na partida.
static void PrepareSide(Side& s, Obj* m) {
    const TeamCfg& cfg = gCfg.team[s.index];
    TArr& team = m->at<TArr>(TeamOffset(s.index));
    const char* lead = Text(team.data[0]);
    const char* foe = Text(m->at<TArr>(TeamOffset(1 - s.index)).data[0]);
    const char* const avoid[2] = { lead, gSide[1 - s.index].res.name };
    const char *name = nullptr, *trait = "";
    Explain(s.index ? "titular P2" : "titular P1", lead);
    // Ordem: titular anterior (revanche iniciada com a reserva), reserva do INI, alternativa do INI, personagem do
    // rival. O ultimo ja foi aceito pelo jogo para esta luta e tem os pacotes carregados; nada e desbloqueado aqui.
    auto& last = gLast[s.index];
    const bool swapped = *last.lead && !_stricmp(lead, last.reserve);
    if (swapped) { name = Pick(last.lead, avoid); trait = last.trait; }
    if (!name) { name = Pick(cfg.reserve, avoid, cfg.chosen); trait = cfg.trait; }
    if (!name) { name = Pick(cfg.alt, avoid); trait = cfg.altTrait; }
    if (!name && *foe && !Avoided(foe, avoid)) {
        name = foe; trait = LeadTrait(1 - s.index);
        Log("P%d: reservas do INI indisponiveis, usando o personagem do rival, %s", s.index + 1, foe);
    }
    Reserve& r = s.res;
    if (!name) { Log("P%d: nenhuma reserva disponivel, equipe de um", s.index + 1); return; }
    if (strlen(name) >= sizeof r.name || strlen(trait) >= sizeof r.trait) { Log("nome de reserva longo demais"); return; }
    strcpy_s(r.name, name); strcpy_s(r.trait, trait);                          // copia antes de tocar em gLast
    if (!swapped) { strncpy_s(last.lead, lead, _TRUNCATE); strncpy_s(last.trait, LeadTrait(s.index), _TRUNCATE); }
    strcpy_s(last.reserve, r.name);
    if (*r.trait) {
        if (nat::IsValidTrait()(Global(kRvaGFG), r.name, r.trait)) {
            nat::SetTrait()(&gTrait[s.index], r.trait, r.trait, 1);
            r.hasTrait = gTrait[s.index].package.num > 1;
        } else Log("variacao %s nao pertence a %s: reserva sem variacao", r.trait, r.name);
    }
    FStr v = View(r.name);
    nat::ArrAddCopy()(&team, &v);
    r.on = true;
    strncpy_s(s.lead, lead, _TRUNCATE); strncpy_s(s.leadTrait, LeadTrait(s.index), _TRUNCATE);
    if (gCfg.hud) {                                                                // textos copiados uma vez por partida
        DisplayName(lead, s.leadName); DisplayName(r.name, s.extraName); s.leadVar[0] = s.extraVar[0] = 0;
        if (*s.leadTrait) TraitName(s.leadTrait, s.leadVar);
        if (r.hasTrait) TraitName(r.trait, s.extraVar);
    }
    Log("equipe P%d: %s + %s (%s)", s.index + 1, lead, r.name, r.hasTrait ? r.trait : "sem variacao");
}
static void PrepareReserves() {
    Obj* m = nat::GetMission()();
    if (m && gS.active && m == gS.mission && m->at<int>(off::ObjId) == gS.missionId &&
        m->at<TArr>(off::MiPlayers).num == 1 + gSide[0].res.on && m->at<TArr>(off::MiEnemies).num == 1 + gSide[1].res.on)
    {                                                                          // mesma partida recarregada: os processos e lutadores antigos nao existem mais
        gGap = 0;
        for (Side& s : gSide) {
            s.newRound(); s.busy = s.substitute = s.inNative = s.cancel = false; s.busyTicks = s.cooldown = 0; s.extra = nullptr;
            const unsigned id = s.as.id + 1; s.as = {}; s.as.id = id;
        }
        return;
    }
    gS = {}; gGap = 0;
    for (int i = 0; i < 2; ++i) { gSide[i] = {}; gSide[i].index = i; }
    if (gDead || !m || !ModeAllowed()) return;
    if (!gCfg.tagOn) { Log("modo normal: Versus original"); return; }
    if (!Player(0) || !Player(1) || m->at<TArr>(off::MiPlayers).num != 1 || m->at<TArr>(off::MiEnemies).num != 1 || m->at<void*>(off::MiSecretFight)) {
        Log("Versus com formato inesperado: Tag nao preparado"); return;
    }
    PrepareSide(gSide[0], m);
    if (gCfg.twoVsTwo) PrepareSide(gSide[1], m);
    if (!gSide[0].res.on && !gSide[1].res.on) { Log("Tag nao preparado"); return; }
    gS.both = gSide[0].res.on && gSide[1].res.on;
    // Com uma reserva so, o caminho e o nativo (SLOT_BACKUP_CHAR). Com duas, a do P2 usa SLOT_PLAYER3, que o jogo
    // tem na tabela de slots e descarrega em ClearCharacters, mas para o qual nao cria bucket.
    gSide[0].res.slot = kSlotBackup; gSide[1].res.slot = gS.both ? kSlotPlayer3 : kSlotBackup;
    gS.mission = m; gS.missionId = m->at<int>(off::ObjId); gS.active = true;
    Log("formato: %s", gS.both ? "2 contra 2" : gSide[0].res.on ? "2 contra 1" : "1 contra 2");
}
unsigned hk::SetupFight(unsigned arg) {
    GUARDED("SetupFight", { PrepareReserves(); })
    return nat::SetupFight()(arg);
}

// ---------------------------------------------------------------- 1b) quarto lutador
// O jogo reserva exatamente 3 blocos para lutadores no heap fixo. Aqui o numero vira 4 antes de os heaps serem
// recriados. Sem isso o quarto iria para o heap de sobra (previsto pelo alocador, mas pequeno).
void hk::SetHeapBlockCounts(void* counts) {
    nat::SetHeapBlockCounts()(counts);
    GUARDED("heap", {
        const bool known = Global(kRvaGGameInfo) && Global(kRvaGOnline);
        int& n = *reinterpret_cast<int*>(gBase + kRvaCharBlocks);
        if ((gCfg.twoVsTwo || gCfg.menu) && n == 3 && !(known && Online())) { n = 4; static bool said; if (!said) { said = true; Log("memoria: heap com 4 lutadores"); } }
    })
}
void hk::GameInitPreLoad(Obj* g) {                                             // cria os 3 buckets nativos
    nat::GameInitPreLoad()(g);
    GUARDED("bucket", {
        if (SessionValid() && gS.both) {
            if (void* p = nat::BucketNew()(kBucketSize, 1, nullptr)) nat::ListAdd()(&g->at<char>(off::GfgBuckets), nat::BucketInit()(p, kSlotPlayer3));
            else Log("quarto bucket nao foi criado");
        }
    })
}
// O jogo entrega a uma reserva o primeiro bucket livre. Com dois livres, ela precisa receber o do seu slot.
static Obj* BucketFor(Obj* g, int player, unsigned slot) {
    Obj *skipped[8], *b; int n = 0;
    while ((b = nat::NextBucket()(g, player)) != nullptr && b->at<unsigned>(off::BuSlot) != slot && n < 8) { b->at<int>(off::BuInUse) = 1; skipped[n++] = b; }
    if (b && b->at<unsigned>(off::BuSlot) != slot) b = nullptr;
    while (n) skipped[--n]->at<int>(off::BuInUse) = 0;
    if (!b) Log("P%d: bucket do slot %u nao encontrado", player + 1, slot);
    return b;
}
Obj* hk::NextBucket(Obj* g, int player) {
    Obj* b = nullptr; bool mine = false;
    GUARDED("escolha de bucket", {
        mine = SessionValid() && gS.both && (player == 0 || player == 1) && nat::GetActive()(Player(player), 0);   // titular ja existe: e a reserva
        if (mine) b = BucketFor(g, player, gSide[player].res.slot);
    })
    return mine && !gDead ? b : nat::NextBucket()(g, player);                  // nulo: CreateCharacter desiste sem criar nada
}
// SetupFight cria so uma reserva (a do P2, se houver duas). A do P1 e criada aqui, com a rotina nativa e a mesma espera.
static void CreateMissing() {
    if (!SessionValid()) return;
    if (gS.both && !nat::GetBackup()(Player(0), 1)) {
        nat::StartBackup1()();
        while (!nat::TickCreate()()) nat::ProcSleep()(1);
    }
    for (Side& s : gSide) {
        if (!s.res.on) continue;
        Obj* b = nat::GetBackup()(Player(s.index), 1);
        if (b) { s.extra = b; Log("P%d: reserva presente (slot %u)", s.index + 1, s.res.slot); continue; }
        s.res.on = false; Log("P%d: a reserva nao foi criada; a equipe joga com um", s.index + 1);
    }
}
void hk::InitFightEngine() {
    GUARDED("criacao da reserva", { CreateMissing(); })
    nat::InitFightEngine()();
}
static void FreeExtraSlot(void* mgr) {
    if (!gExtraSlot) return;
    gExtraSlot = false; nat::UnloadSlot()(mgr, kSlotPlayer3); Log("slot extra liberado");
}
void hk::UnloadSlot(void* mgr, unsigned slot) {                                // PrepareToExit libera SLOT_BACKUP_CHAR
    nat::UnloadSlot()(mgr, slot);
    GUARDED("liberacao de slot", { FreeExtraSlot(mgr); })
}

// O carregador nativo da reserva declara so o pacote principal. Aqui a lista e completada com os
// mesmos itens que GatherCharacterAssets declara para o titular, mais a variacao.
static void ExtendFiles(const Side& s, TArr* files) {
    if (gCfg.mirrorAssets) {
        FStr name = View(s.res.name), sa{};
        nat::ScriptAssetName()(&sa, &name);
        nat::ArrAddMove()(files, &sa);
        TArr dis{};
        nat::DismemberNames()(&dis, &name);
        for (int i = 0; i < dis.num; ++i) nat::ArrAddMove()(files, &dis.data[i]);   // move: esvazia a origem
        GameFree(dis.data);
        nat::GatherWeapons()(s.res.name, files);
    }
    if (s.res.hasTrait) nat::ArrAddCopy()(files, &gTrait[s.index].package);
    Log("P%d: %d pacotes da reserva no slot %u", s.index + 1, files->num, s.res.slot);
}
static bool Lists(const Side& s, const TArr* f) { return s.res.on && f->num == 1 && !_stricmp(Text(f->data[0]), s.res.name); }
// files = lista de LoadBackupCharacter: a reserva do P2 ou, sem ela, a do P1.
static bool DeclareReserves(void* mgr, TArr* files, int a, int b, int c) {
    if (!SessionValid()) return false;
    if (!gS.both) {
        FreeExtraSlot(mgr);
        for (Side& s : gSide) if (Lists(s, files)) { ExtendFiles(s, files); break; }
        return false;
    }
    if (!Lists(gSide[1], files)) { Log("lista de pacotes inesperada"); return false; }
    TArr own{}; FStr v = View(gSide[0].res.name);
    nat::ArrAddCopy()(&own, &v);
    ExtendFiles(gSide[0], &own); ExtendFiles(gSide[1], files);
    gExtraSlot = true;
    nat::DeclareSlotFiles()(mgr, gSide[1].res.slot, files, a, b, c);
    nat::DeclareSlotFiles()(mgr, gSide[0].res.slot, &own, a, b, c);
    for (int i = 0; i < own.num; ++i) GameFree(own.data[i].data);
    GameFree(own.data);
    return true;
}
void hk::DeclareSlotFiles(void* mgr, unsigned slot, TArr* files, int a, int b, int c) {
    bool done = false;
    GUARDED("DeclareSlotFiles", { done = DeclareReserves(mgr, files, a, b, c); })
    if (!done) nat::DeclareSlotFiles()(mgr, slot, files, a, b, c);
}

// O registro nativo le a variacao do PLAYER_INFO, que e a do titular. Durante a criacao da
// reserva ela e trocada pela variacao correta e restaurada logo depois.
void hk::SetupActiveTraits(Obj* ch) {
    Obj* pi = nullptr; int i = 0;
    GUARDED("SetupActiveTraits", {
        if (SessionValid() && ch->at<int>(off::ChIsBackup))
            for (int k = 0; k < 2; ++k) if (gSide[k].res.on && ch->at<Obj*>(off::ChOwner) == Player(k)) { pi = Player(k); i = k; }
    })
    if (!pi) { nat::SetupActiveTraits()(ch); return; }
    TraitDef saved = pi->at<TraitDef>(off::PiTrait0);
    int count = pi->at<int>(off::PiNumTraits);
    if (gSide[i].res.hasTrait) pi->at<TraitDef>(off::PiTrait0) = gTrait[i];
    pi->at<int>(off::PiNumTraits) = gSide[i].res.hasTrait ? 1 : 0;
    __try { nat::SetupActiveTraits()(ch); }
    __finally {
        pi->at<TraitDef>(off::PiTrait0) = saved;
        pi->at<int>(off::PiNumTraits) = count;
    }
    Log("P%d: reserva criada", i + 1);
}

// ---------------------------------------------------------------- 2) regras de equipe
static bool IsDown(const Side& s, Obj* c) { return c && (c == s.down[0] || c == s.down[1]); }
static Obj* Member(int side, bool partner) {
    Obj* p = Player(side);
    return !p ? nullptr : partner ? nat::GetBackup()(p, 1) : nat::GetActive()(p, 0);
}
static rules::Member Read(const Side& s, Obj* c) {
    if (!c) return {};
    return { true, Life(c), c->at<float>(off::ChMaxLife), IsDown(s, c) };
}
static rules::Team ReadTeam(const Side& s) { return { Read(s, Member(s.index, false)), Read(s, Member(s.index, true)) }; }

// Trava nativa mShouldRestoreLife: um golpe letal deixa a vida em mRestoreLifeValue. Com ela ligada o jogo
// nao considera o lutador morto, recusa Brutality contra ele e nao usa a reacao de fim de round.
static void HoldDeath(Obj* c, bool on) {
    if (!c) return;
    if (on) c->at<float>(off::ChRestoreLife) = rules::kKoLife;
    c->at<int>(off::ChShouldRestore) = on;
}
static void Protect(const Side& s) {
    Obj *a = Member(s.index, false), *b = Member(s.index, true);
    HoldDeath(a, s.live && rules::HoldDeath(Read(s, b)));
    HoldDeath(b, s.live && b);                                                 // no banco ninguem morre nem reage
}
static void NoRingOuts(Obj* c) { if (c) for (unsigned i = 0; i < 2; ++i) nat::SetRingOuts()(c, 0, i); }
static bool FightOn() {
    Obj* g = Global(kRvaGFG);
    return (g->at<unsigned>(off::GfgFlags) & kFightOn) && !nat::IsRoundOver()(g);
}
// Registra derrotas e agenda a entrada do parceiro. Pode rodar mais de uma vez por tick.
static void Judge(Side& s) {
    if (!s.live || !FightOn()) return;
    Obj *a = Member(s.index, false), *b = Member(s.index, true);
    if (!a || !b || a == b || IsDown(s, a) || Life(a) > rules::kDeadLine) return;
    s.down[s.down[0] ? 1 : 0] = a;
    if (!rules::Standing(Read(s, b))) { Log("P%d: ultimo membro derrotado", s.index + 1); return; }
    if (!(Life(a) > 0.f)) nat::SetLife()(a, rules::kKoLife);                   // zerado por script, sem passar pela trava
    s.pending = true; s.wait = s.hardWait = s.retry = 0; s.wanted = 0;
    Log("P%d: KO de um membro; o parceiro entra (vida %.3f)", s.index + 1, Life(b));
}
// Devolve os lutadores as regras do jogo. Usado no fim do round e quando a substituicao nao pode ocorrer.
static void Release(Side& s) {
    Obj *a = Member(s.index, false), *b = Member(s.index, true);
    if (s.pending && a) { nat::SetInvulnerable()(a, 0); nat::EnableAllCommands()(a); }
    HoldDeath(a, false); HoldDeath(b, false);
    s.live = s.pending = false; s.wanted = 0;
}
// Saida contra travamento: sem poder trazer o parceiro, o ativo abatido perde o round pela regra nativa.
static void Surrender(Side& s) {
    Obj* a = Member(s.index, false);
    const bool lost = s.live && a && IsDown(s, a);
    if (s.live) Release(s);
    if (lost) nat::SetLife()(a, 0.f);
}

// ---------------------------------------------------------------- acertos
// Todo golpe que encosta passa por ReactionXfer com vitima e atacante reais; dano aplicado por script, por DamageMe.
// So durante a chamada, um golpe de quem esta no banco (assistencia ou projetil que ficou) nao pode derrubar o ultimo
// adversario de pe. O lutador principal nunca e afetado, nem se os dois acertarem no mesmo instante.
struct Floor { bool on; int flag; float value; };
static Floor FloorOn(Obj* v, Obj* by) {
    Floor f{};
    if (!v || !by || !gS.active || gDead || v->at<int>(off::ChShouldRestore)) return f;
    for (const Side& s : gSide) if (s.res.on && s.live && by == Member(s.index, true) && by != Member(s.index, false) && v == Member(1 - s.index, false)) {
        f = { true, v->at<int>(off::ChShouldRestore), v->at<float>(off::ChRestoreLife) };
        v->at<float>(off::ChRestoreLife) = rules::AssistFloor(Life(v)); v->at<int>(off::ChShouldRestore) = 1;
        break;
    }
    return f;
}
static void FloorOff(Obj* v, const Floor& f) { if (f.on) { v->at<int>(off::ChShouldRestore) = f.flag; v->at<float>(off::ChRestoreLife) = f.value; } }
static bool Reacting(Obj* c) { return (c->at<unsigned>(off::ChState) & kStReacting) || c->at<int>(off::ChReacting); }
static int  HitsOn(int side) { Obj* p = Player(side); return p ? p->at<int>(off::PiComboHits) : 0; }
static void Landed(Obj* v, Obj* by, int hits) {
    if (!gS.active || gDead) return;
    for (Side& s : gSide) if (by && (by == Member(s.index, false) || by == Member(s.index, true)) && v == Member(1 - s.index, false)) {
        const int now = HitsOn(1 - s.index); if (now <= 0 || now == hits) return;   // defendido, sem dano ou combo desativado
        Combo& c = s.combo; if (now <= c.hits || !c.starter) { const int k = now > 1 ? c.swaps : 0; c = {}; c.swaps = k; c.starter = by; }
        c.by = by; c.since = 0; c.hits = now; ++c.share[by != c.starter];
    }
}
int hk::ReactionXfer(Obj* victim, Obj* attacker, void* result) {
    Floor f{}; int hits = 0;
    GUARDED("acerto", { if (gS.active && !gDead) { f = FloorOn(victim, attacker); hits = victim->at<Obj*>(off::ChOwner)->at<int>(off::PiComboHits); } })
    const int r = nat::ReactionXfer()(victim, attacker, result);
    GUARDED("acerto", { FloorOff(victim, f); Landed(victim, attacker, hits); })
    return r;
}
void hk::DamageMe(Obj* v, float raw, float damage, Obj* by, int type, unsigned move, int block, void* props, int last) {
    Floor f{};
    GUARDED("dano", { f = FloorOn(v, by); })
    nat::DamageMe()(v, raw, damage, by, type, move, block, props, last);
    GUARDED("dano", { FloorOff(v, f); })
}
static void ComboStep(Side& s) {
    Combo& c = s.combo; if (c.since < 1 << 30) ++c.since;
    Obj *p = Player(1 - s.index), *v = Member(1 - s.index, false); if (!c.starter || !p || !v) return;
    const int now = HitsOn(1 - s.index);
    if (now > 0) { c.hits = now; c.damage = p->at<float>(off::PiComboDamage); }
    if (now > 0 && (c.since <= 90 || Reacting(v))) return;
    if (c.share[1] && c.hits > 1) { ++s.duos; s.duoHits = c.hits; }
    if (c.share[1] || c.swaps) Log("P%d: combo da dupla: %d acertos (%d de quem comecou, %d do parceiro), dano %.3f, %d troca(s), livre %d ticks depois do ultimo acerto", s.index + 1, c.hits, c.share[0], c.share[1], c.damage, c.swaps, c.since);
    c = {};
}

// ---------------------------------------------------------------- 3) inicio e fim de round
static void Bench(Obj* c) {                                                    // mesmos bloqueios do Tag nativo
    nat::SetHidden()(c, 1);
    nat::SetCollisions()(c, 0, kLayerGameMode);
    nat::SetInvulnerable()(c, 0x7FFFFFFF);
}
// RunSubMission guarda os lutadores ativos antes do primeiro round. Depois de uma troca, a vida do
// round seguinte iria so para o antigo titular; aqui os dois personagens da equipe sao preparados.
static void RoundHealth(Obj* ch, void* sub) {
    if (!SessionValid() || !ch) return;
    Obj* p = ch->at<Obj*>(off::ChOwner);
    const int i = p && p == Player(0) ? 0 : p && p == Player(1) ? 1 : -1;
    if (i < 0 || !gSide[i].res.on) return;
    Side& s = gSide[i];
    if (s.as.busy) EndAssist(s);                                               // round novo com a reserva ainda em campo
    s.as.cooldown = 0;
    Obj *a = Member(i, false), *b = Member(i, true);
    if (a && a != ch) nat::SetupHealth()(a, sub);
    if (b && b != ch) nat::SetupHealth()(b, sub);
    if (b) Bench(b);
    if (a && b) {
        for (Obj* c : { a, b }) { NoRingOuts(c); c->at<unsigned>(off::ChFlags) &= ~kMatchPoint; }  // RoundInit remarca o ativo
        int& x = a->at<int>(off::ChRoundsLost); int& y = b->at<int>(off::ChRoundsLost);
        x = y = x > y ? x : y;                                                 // rounds perdidos sao da equipe
    }
    s.newRound(); s.live = a && b;                                             // derrotados voltam no round seguinte
    Protect(s);
    Log("P%d: round preparado, ativo %.3f, reserva %.3f", i + 1, a ? Life(a) : -1.f, b ? Life(b) : -1.f);
}
void hk::SetupHealthA(Obj* ch, void* sub) {
    nat::SetupHealth()(ch, sub);
    GUARDED("SetupHealth", { RoundHealth(ch, sub); })
}
void hk::SetupHealthB(Obj* ch, void* sub) { hk::SetupHealthA(ch, sub); }

static bool TimeIsUp(Obj* g) {                                                 // mesma condicao de CheckForWinner
    const unsigned f = g->at<unsigned>(off::GfgFlags);
    return !(f & kTimerOff) && (f & kFightOn) && g->at<int>(off::GfgTimer) <= 0;
}
// Fim do tempo: compara a vida somada das equipes. O perdedor recebe vida zero, como na rotina nativa.
static int ByTime() {
    Obj* g = Global(kRvaGFG);
    if (!Member(0, false) || !Member(1, false)) return -1;
    const rules::Team t = ReadTeam(gSide[0]), o = ReadTeam(gSide[1]);
    int w = rules::ByTime(t, o);
    Log("tempo esgotado: P1 %.4f, P2 %.4f, resultado %d", rules::Share(t), rules::Share(o), w);
    if (w == rules::kTieGame) {                                                // empate: decisao original do jogo
        nat::CheckForTie()(g);
        if (g->at<int>(off::GfgAllowTie) == 1) return w;
        w = nat::RandU0()(2) ? rules::kSide2 : rules::kSide1;
    }
    for (Side& s : gSide) if (s.live) Release(s);
    nat::SetLife()(Member(w == rules::kSide1 ? 1 : 0, false), 0.f);
    return w;
}
// frame = rsp de RunSubMission. Ela guarda os lutadores antes do primeiro round e usa esses ponteiros para
// zerar a vida e contar a derrota do perdedor; depois de uma troca eles precisam apontar para os ativos.
static void FixFrame(char* frame) {
    Obj **p[2] = { reinterpret_cast<Obj**>(frame + kFrameP1), reinterpret_cast<Obj**>(frame + kFrameP2) }, *now[2];
    for (int i = 0; i < 2; ++i) {
        now[i] = Member(i, false);
        if (!now[i] || (*p[i] != now[i] && *p[i] != Member(i, true))) return;  // conteudo desconhecido: nao toca em nada
    }
    for (int i = 0; i < 2; ++i) if (*p[i] != now[i]) *p[i] = now[i];
}
static bool Waiting() { return gSide[0].pending || gSide[1].pending || gSide[0].busy || gSide[1].busy; }
static int BeforeWinner(char* frame) {                                         // -1 = decisao nativa
    if (!SessionValid() || !(gSide[0].live || gSide[1].live)) return -1;
    FixFrame(frame);
    for (Side& s : gSide) Judge(s);                                            // KO simultaneo: as duas equipes no mesmo instante
    if (!TimeIsUp(Global(kRvaGFG))) return -1;
    return Waiting() ? 0 : ByTime();                                           // termina as entradas em curso antes de decidir
}
static __declspec(noinline) int TeamWinner(char* frame) {
    int w = -1;
    GUARDED("regra de vitoria", { w = BeforeWinner(frame); })
    if (w < 0) w = nat::CheckForWinner()();
    if (w) GUARDED("fim de round", {
        if (SessionValid()) {
            Log("round decidido: %d%s", w, gSide[0].pending || gSide[1].pending ? " (entrada automatica cancelada)" : "");
            for (Side& s : gSide) if (s.live) Release(s);
        }
    })
    return w;
}
int hk::CheckForWinner() { return TeamWinner(static_cast<char*>(_AddressOfReturnAddress()) + 8); }

// SetupDefeatOpponent (script) exige uma partida vencida por lutador da equipe adversaria, porque no torneio em
// fila cada um e enfrentado em separado. No Tag a equipe cai inteira em uma partida so. Sem isto o jogo pula o
// Finish Him e comeca outra partida. Os campos sao corrigidos antes de RunSubMission le-los.
static void OneMatch(Obj* sub) {
    if (!SessionValid() || !sub) return;
    int &p = sub->at<int>(off::SmPlayerWins), &e = sub->at<int>(off::SmEnemyWins);
    if (p <= 1 && e <= 1) return;
    Log("partidas exigidas: P1 %d, P2 %d; o Tag usa 1", p, e);
    if (p > 1) p = 1;
    if (e > 1) e = 1;
}
int hk::PlayerWinsRequired(Obj* sub) { GUARDED("partidas exigidas", { OneMatch(sub); }) return nat::PlayerWinsRequired()(sub); }
int hk::EnemyWinsRequired(Obj* sub) { GUARDED("partidas exigidas", { OneMatch(sub); }) return nat::EnemyWinsRequired()(sub); }

// No fim da partida o jogo traria o proximo membro da equipe do perdedor (torneio em fila). Aqui a equipe
// inteira ja foi derrotada ou perdeu no tempo; essa e a unica acao da rotina quando matchOver != 0.
void hk::HandleEndOfRound(int subOver, int matchOver, Obj* winner, Obj* loser, int a, int b, Obj* mission, Obj* sub) {
    bool skip = false;
    GUARDED("fim de partida", { skip = matchOver && SessionValid(); if (skip) Log("partida encerrada"); })
    if (!skip) nat::HandleEndOfRound()(subOver, matchOver, winner, loser, a, b, mission, sub);
}

// ---------------------------------------------------------------- 4) troca
static const char* WhyNot(const Side& s, Obj*& cur, Obj*& next, bool substitute) {
    if (!SessionValid()) return "sessao encerrada ou modo incompativel";
    Obj* g = Global(kRvaGFG);
    if (g->at<int>(off::GfgState) != kStatePlay) return "fora de luta";
    if (nat::IsGamePaused()(Global(kRvaGGameInfo))) return "jogo pausado";
    if (nat::IsRoundOver()(g)) return "round encerrado";
    if (!s.res.on) return "equipe sem reserva";
    if (!Player(0) || !Player(1) || !Member(1 - s.index, false)) return "jogadores indisponiveis";
    cur = Member(s.index, false); next = Member(s.index, true);
    if (!cur || !next || cur == next) return "reserva indisponivel";
    if (!s.live || !FightOn()) return "luta ainda nao comecou";
    if (rules::Standing(Read(s, cur)) == substitute) return "lutador ativo derrotado";
    if (!rules::Standing(Read(s, next))) return "reserva derrotada neste round";
    if (!nat::CanTagSwap()(cur)) return "recusada pelo jogo";
    return nullptr;
}
// Repete, uma a uma, as condicoes de CanCharacterTagSwap para dizer qual delas recusou.
static void LogRefusal(const Side& s, Obj* cur, Obj* next) {
    Obj* m = nat::GetMission()();
    if (!m || !cur || !next || nat::CanTagSwap()(cur)) return;                 // o motivo ja foi dito pelo mod
    const unsigned st = cur->at<unsigned>(off::ChState), fl = cur->at<unsigned>(off::ChFlags), other = next->at<unsigned>(off::ChState);
    const int air = cur->at<int>(off::ChAir), react = cur->at<int>(off::ChReacting), idx = m->at<int>(s.index ? off::MiEnemyIndex : off::MiPlayerIndex), num = m->at<TArr>(TeamOffset(s.index)).num;
    const char* why = idx >= num - 1 ? "indice da equipe no fim" : nat::AnyTwoPlayerAnim()() ? "animacao dupla" : nat::AnyCinema()() ? "cinematica"
        : (fl & 8) || st == 0x4605 || air ? "no ar" : st == kStTransition ? "ativo em transicao" : other == 0x420C ? "reserva em transicao"
        : (st & 0x400) || react ? "reagindo a golpe" : "sem controle da propria animacao";
    Log("  motivo: %s (estado %X, marcas %X, ar %X, reacao %d, reserva %X, indice %d de %d)", why, st, fl, air, react, other, idx, num);
}
static bool Usable(const Vec3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z) && (v.x != 0.f || v.y != 0.f); }

static bool Fielded(int side, Obj* active, Obj* bench) { return Member(side, false) == active && Member(side, true) == bench; }

// TagSwapBackupAndPrimary escreve o HUD antes de por o novo personagem em PLAYER_INFO, entao o nome sai sempre uma troca
// atrasado; em seguida apaga a variacao, que o HUD e a criacao do lutador na revanche leem de la. Aqui a variacao de quem
// entrou e gravada de volta e o HUD e reescrito pelas mesmas rotinas e textos que o jogo usa no inicio da luta.
static const char* IconOf(const char* trait);
static const char* TraitOf(const Side& s, Obj* c);
static void ShowActive(Side& s, Obj* active) {
    Obj* p = Player(s.index);
    const char* trait = TraitOf(s, active);
    p->at<int>(off::PiNumTraits) = 0;
    if (*trait) nat::AddTrait()(p, trait, trait, 1);
    const char *who = FighterOf(Text(p->at<FStr>(off::PiCharName))), *key = LeadTrait(s.index);
    if (*who) nat::HudPlayerName()(s.index == 0, nat::MKString()("PlayerSelect", who), *key ? nat::MKString()("PlayerSelect", key) : L"");
    // Icone: a mesma chamada, com a mesma imagem, que o script da variacao faz ao criar o lutador.
    const char* icon = gCfg.icon ? IconOf(trait) : nullptr;
    if (Obj* hud = icon ? nat::GetFightHUD()(Global(kRvaGFG)) : nullptr) nat::SetTraitImage()(hud, active, icon);
}
// Tag Cancel: o parceiro entra no lugar de quem golpeou. Se o rival foi empurrado para longe, entra mais a frente, ate ficar ao
// alcance de um golpe (em jogo, socos acertaram entre 93 e 130 unidades), com avanco limitado: projetil de longe nao o teleporta.
constexpr float kCancelReach = 110.f, kCancelForward = 90.f;
// Entrada do parceiro no Tag Cancel: direto para a postura (PlayerEntry). A corrida nativa pela lateral leva 13 ticks e, medida
// em jogo, deixa o rival se recuperar de um golpe leve; ela continua sendo a entrada das trocas normais.
#ifdef DEVTEST
static unsigned gCancelEntry = kHashPlayerEntry; static bool gKeepInputs = true;
#else
constexpr unsigned gCancelEntry = kHashPlayerEntry; constexpr bool gKeepInputs = true;
#endif
static bool Airborne(Obj* c) { return (c->at<unsigned>(off::ChFlags) & kFlAirborne) || c->at<unsigned>(off::ChState) == kStAirborne || c->at<int>(off::ChAir); }
// Ponto a certa distancia atras do parceiro, no eixo da arena e dentro dela; reach > 0 limita a distancia ate o rival.
static bool Behind(Obj* a, Obj* foe, float back, Vec3& to, float reach = 0.f, float forward = 0.f) {
    Vec3 p{}, q{}, axis{};
    nat::GetLocation()(a, &p); nat::GetLocation()(foe, &q); nat::ArenaAxis()(&axis);
    const float len = std::sqrt(axis.x * axis.x + axis.y * axis.y);
    if (!Usable(p) || !Usable(q) || !(len > .5f)) return false;                 // eixo unitario; outro valor = arena nao preparada
    const float gap = ((q.x - p.x) * axis.x + (q.y - p.y) * axis.y) / len, dir = gap > 0.f ? 1.f : -1.f;
    float d = -back; if (reach > 0.f && gap * dir - d > reach) { d = gap * dir - reach; if (forward > 0.f && d > forward) d = forward; }
    to = { p.x + axis.x / len * d * dir, p.y + axis.y / len * d * dir, Airborne(a) ? q.z : p.z };
    nat::ClampToArena()(&to);
    return Usable(to);
}
// O Tag nativo desliga colisao e golpes dos dois lados e deixa a reativacao para quem o chamou.
static void Field(Obj* c) {
    nat::SetHidden()(c, 0);
    nat::SetOutOfPlayfield()(c, 0, 0);
    nat::SetCollisions()(c, 1, kLayerGameMode);
    nat::SetInvulnerable()(c, 0);
    nat::EnableAllCommands()(c);
}
// A pausa de impacto nativa e por lutador e expira sozinha; a animacao de reacao segue o relogio do lutador. Aqui so a do rival e
// prolongada, para o parceiro alcanca-lo. Uma vez por troca, e as trocas por combo sao limitadas: nao cria combo infinito.
static void HoldVictim(Obj* v) {
    if (!v || !gCfg.cancelHold || !Reacting(v)) return;
    const TArr layers = v->at<TArr>(off::ChTimeLayers); const int* layer = (const int*)layers.data;
    if (!layer || layers.num <= kLayerHitPause) return;                        // a rotina nativa escreve nesta tabela sem conferir
    int left = layer[3 * kLayerHitPause] ? layer[3 * kLayerHitPause + 1] - Global(kRvaGFG)->at<int>(off::GfgTicks) : 0;
    if (left < 0 || left > 60) left = 0;                                       // pausa do proprio golpe ainda em curso: soma
    nat::SetTimeDilation()(v, kLayerHitPause, left + gCfg.cancelHold, kPaused);
}
// Sons presos ao lutador (motosserra, giro) nao continuam depois que ele sai no meio de um golpe.
static void Hush(Obj* c) { if (Obj* e = nat::GetSoundEngine()()) nat::CleanupSounds()(e, c); }
// CPU do proprio jogo neste lado: um controle que nao e fisico, marcado como drone, e a IA ligada ao jogador.
static Obj* Drone(int side) {
    Obj* p = Player(side); Obj* pad = p ? p->at<Obj*>(off::PiGamepad) : nullptr;
    return pad && pad->at<unsigned>(0) > kLastPhysicalPad && (pad->at<unsigned>(off::GpFlags) & kPadIsDrone) ? nat::GetAIDrone()(p) : nullptr;
}
static void DoSwap(Side& s) {
    Obj *cur = nullptr, *next = nullptr;
    const bool substitute = s.substitute;
    const int side = s.index;
    if (const char* why = WhyNot(s, cur, next, substitute)) { Log("P%d: troca negada: %s", side + 1, why); LogRefusal(s, cur, next); return; }
    Obj *g = Global(kRvaGFG), *script = nat::FightEngineScript()(g);
    if (!script || !nat::GetFunctionIndex()(script, kHashPlayerEntry, 1) || !nat::GetFunctionIndex()(script, kHashReEnter, 1)) {
        Log("troca negada: rotinas do FightEngine nao encontradas"); return;
    }
    Vec3 here{}, pos{};
    nat::GetLocation()(cur, &here);
    if (gCfg.enterFromSide) nat::OffScreenPos()(&pos, cur);
    if (s.cancel) { Vec3 at; Obj* foe = Member(1 - side, false); if (foe && Behind(cur, foe, 0.f, at, kCancelReach, kCancelForward)) pos = at; else s.cancel = false; }
    if (!Usable(pos)) pos = here;
    if (!Usable(pos)) { Log("troca negada: posicao invalida"); return; }
    const float lifeCur = Life(cur), lifeNext = Life(next);

    nat::SetLocation()(next, &pos);
    s.inNative = true;
    nat::TagSwap()(side, script, kHashPlayerEntry, s.cancel ? gCancelEntry : kHashReEnter);
    s.inNative = false;
    if (!Fielded(side, next, cur)) {
        Bench(next); Log("P%d: o jogo recusou a troca; nada mudou", side + 1); return;
    }
    if (Drone(side)) nat::ResetDrone()(next);                                  // a CPU refaz a tabela de golpes para quem entrou, como na troca nativa em fila
    if (s.cancel) nat::CleanupMoveObjects()(g, kUntilNextMove, cur);            // o que o golpe cortado deixou na mao ou no ar
    ++s.swaps; if (s.cancel) ++s.cancels; if (HitsOn(1 - side) > 0) ++s.combo.swaps;
    ShowActive(s, next);
    if (substitute) s.pending = false;                                      // daqui em diante o ativo e o parceiro
    NoRingOuts(next); NoRingOuts(cur);                                         // TagSwap liga a expulsao de tela no ativo
    if (unsigned mp = cur->at<unsigned>(off::ChFlags) & kMatchPoint) {         // marca de ultimo round acompanha o ativo
        next->at<unsigned>(off::ChFlags) |= mp; cur->at<unsigned>(off::ChFlags) &= ~kMatchPoint;
    }
    next->at<float>(off::ChPrevLife) = -1.f;                                   // faz a barra de vida mostrar quem entrou
    Protect(s);
    nat::SetFaceDirection()(next, kFaceOpponentNow);
    if (void* cam = g->at<void*>(off::GfgCamera)) nat::CameraUnlock()(cam, side, 20);
    Bench(cur);
    if (s.cancel) HoldVictim(Member(1 - side, false));
    if (s.cancel) Field(next);                                                 // sem corrida de entrada: visivel e com comando no mesmo quadro

    // Espera a animacao de entrada; a cada tick os ponteiros sao reobtidos, nunca reutilizados as cegas.
    int t = 0;
    for (nat::ProcSleep()(2); ; nat::ProcSleep()(1)) {
        if (!SessionValid() || !Fielded(side, next, cur)) {
            Log("P%d: troca interrompida: a luta mudou durante a entrada", side + 1); return;
        }
        if (next->at<unsigned>(off::ChState) != kStTransition || ++t > gCfg.entryTimeout) break;
    }
    Field(next);
    if (nat::HasActiveAttack()(cur)) { nat::TransferToProc()(cur, script, kHashPlayerEntry, 1); Hush(cur); }   // o golpe cortado seguiria "ativo" no banco
    Bench(cur);
    if (Obj* foe = s.cancel ? Member(1 - side, false) : nullptr) {
        Vec3 p{}, q{}; nat::GetLocation()(next, &p); nat::GetLocation()(foe, &q);
        Log("P%d: Tag Cancel em %d ticks, combo do rival em %d acertos, distancia %.0f, rival %s", side + 1, t + 2, HitsOn(1 - side), std::sqrt((q.x - p.x) * (q.x - p.x) + (q.y - p.y) * (q.y - p.y)), Reacting(foe) ? "preso" : "livre");
    }
    Log("P%d: %s%s: vida ativo %.3f (antes %.3f), reserva %.3f (antes %.3f)",
        side + 1, substitute ? "entrada automatica concluida" : "rotina de troca concluida", t > gCfg.entryTimeout ? " por tempo limite" : "", Life(next), lifeNext, Life(cur), lifeCur);
}
template <int I> static void SwapProc() {                                        // um processo por equipe
    Side& s = gSide[I];
    GUARDED("troca", { DoSwap(s); })
    s.busy = s.substitute = s.inNative = s.cancel = false; s.cooldown = gCfg.cooldown;
    nat::ProcSleep()(1);                                                       // mesmo encerramento dos procs nativos
}

// ---------------------------------------------------------------- 5) assistencia
// A reserva que ja existe no banco executa um especial dela mesma, pela rotina que o jogo usa quando um jogador faz o
// comando (XferToSpecialMove). O dano, a colisao e a defesa sao os nativos; o alvo e o adversario ativo dela, que so pode
// ser o rival. O lutador principal nao e tocado: nenhum PLAYER_INFO muda de dono. Ao terminar, volta ao script do banco.
constexpr int   kAssistMax = 180;          // 3 s: limite de permanencia na arena
constexpr float kAssistBehind = 60.f;      // distancia atras do parceiro, no eixo da arena

constexpr unsigned HashOf(const char* a, const char* b = "") {               // FNV-1, igual a ScriptNameHash
    unsigned h = 0x811C9DC5u;
    for (; *a; ++a) h = h * 0x1000193u ^ static_cast<unsigned char>(*a);
    for (; *b; ++b) h = h * 0x1000193u ^ static_cast<unsigned char>(*b);
    return h;
}
static_assert(HashOf("PlayerEntry") == kHashPlayerEntry && HashOf("TransGenericReEnterFromSide") == kHashReEnter, "hash dos scripts");
static const char* IconOf(const char* trait) {
    static const struct { const char *key, *path; } kIcon[] = {
#define ICON(k, p) { k, p },
#include "trait_icons.inc"
#undef ICON
    };
    if (_strnicmp(trait, "TRAIT_", 6)) return nullptr;
    for (auto& i : kIcon) if (!_stricmp(i.key, trait + 6)) return i.path;
    return nullptr;
}
static const char* TraitOf(const Side& s, Obj* c) { return c != s.extra ? s.leadTrait : s.res.hasTrait ? s.res.trait : ""; }
// Comando registrado pelo proprio lutador (script dele ou da variacao). Sem registro nao ha golpe.
static Obj* FindMove(Obj* c, unsigned hash) {
    unsigned n = c->at<unsigned>(off::ChCommands + off::AcNum);
    if (n > kMaxCommands) return nullptr;
    for (unsigned i = 0; i < n; ++i) {
        Obj* m = c->at<Obj*>(off::ChCommands + i * 8);
        if (m && m->at<unsigned>(off::CmFunction) == hash && m->at<unsigned>(off::CmType) == kCmdGround && (m->at<unsigned>(off::CmFlags) & kCmdAutoCheck)) return m;
    }
    return nullptr;
}
// Ordem: INI (variacao, lutador), depois a tabela do mod (variacao, lutador). Cada lutador e consultado uma vez por partida.
static const MoveSet& MovesOf(Side& s, Obj* c) {
    MoveSet& o = s.as.set[c == s.extra];
    if (o.who == c) return o;
    o = {}; o.who = c;
    char fighter[64], list[96] = ""; const char* trait = TraitOf(s, c); trait = _strnicmp(trait, "TRAIT_", 6) ? "" : trait + 6;
    const char* f = FighterOf(c == s.extra ? s.res.name : s.lead); strcpy_s(fighter, strlen(f) < sizeof fighter ? _strnicmp(f, "CHAR_", 5) ? f : f + 5 : "");
    if (char* u = strrchr(fighter, '_')) *u = 0;                                 // CHAR_SubZero_A -> SubZero
    const char* const key[2] = { trait, fighter }; bool found = false;
    for (int i = 0; i < 2 && !found; ++i) found = *key[i] && AssistMovesFor(key[i], list);
    for (int i = 0; i < 2 && !found; ++i) for (const AssistMove& m : kAssistMoves) if (*key[i] && !_stricmp(m.who, key[i])) { strcpy_s(list, m.moves); found = true; break; }
    char* next = nullptr;
    for (char* t = strtok_s(list, ", ", &next); t && o.n < kMoves; t = strtok_s(nullptr, ", ", &next)) {
        const unsigned h = HashOf("pFunc", t);
        if (!FindMove(c, h)) { if (_stricmp(t, "0")) Log("P%d: assistencia de %s: golpe %s nao esta registrado", s.index + 1, fighter, t); continue; }
        o.contact[o.n] = false; for (const char* k : kContactMoves) if (!_stricmp(t, k)) o.contact[o.n] = true;
        o.hash[o.n] = h; strncpy_s(o.name[o.n++], t, _TRUNCATE);
    }
    Log("P%d: assistencia de %s: %s", s.index + 1, fighter, o.n ? o.name[0] : "indisponivel");
    return o;
}
static const char* WhyNoAssist(Side& s, Obj*& a, Obj*& b, Obj*& foe) {
    if (!SessionValid() || !s.res.on || !s.live || !FightOn() || Global(kRvaGFG)->at<int>(off::GfgState) != kStatePlay) return "fora de luta";
    const Side& o = gSide[1 - s.index];
    a = Member(s.index, false); b = Member(s.index, true); foe = Member(o.index, false);
    if (!a || !b || !foe || a == b) return "lutadores indisponiveis";
    if (!rules::Standing(Read(s, b))) return "reserva derrotada neste round";
    if (!rules::Standing(Read(s, a)) || Life(foe) <= rules::kDeadLine) return "lutador derrotado";
    if (!MovesOf(s, b).n) return "este personagem ainda nao tem assistencia";
    if (s.roundTicks < gCfg.startDelay) return "inicio do round";
    if (s.as.cooldown > 0) return "intervalo entre assistencias";
    if (s.busy || s.pending || s.wanted || o.busy || o.pending) return "troca em andamento";
    if (nat::AnyTwoPlayerAnim()() || nat::AnyCinema()()) return "cinematica ou agarrao";
    if (Reacting(a)) return "lutador principal apanhando";
    if (Airborne(a) && Airborne(foe)) return "ninguem no chao";                  // sem altura segura para entrar
    return nullptr;
}
static void ToBench(Side& s, Obj* b) {
    s.as.fielded = false;
    if (Obj* script = nat::FightEngineScript()(Global(kRvaGFG))) nat::TransferToProc()(b, script, kHashPlayerEntry, 1);   // encerra o golpe, se ainda houver
    Bench(b);
}
// Projetil: sempre atras do parceiro. Corpo a corpo: se o rival estiver longe, entra mais perto, com os mesmos limites do Tag Cancel.
static bool Place(Obj* a, Obj* b, Obj* foe, bool contact) {
    const bool near_ = contact && gCfg.contactForward > 0;
    Vec3 to; if (!Behind(a, foe, kAssistBehind, to, near_ ? kCancelReach : 0.f, static_cast<float>(gCfg.contactForward))) return false;
    nat::SetLocation()(b, &to);
    return true;
}
// XferToSpecialMove apaga o historico de botoes da equipe, que e do lutador principal: um especial ou combo que ele
// estivesse digitando se perderia. O historico e guardado antes da chamada e devolvido logo depois, na mesma thread.
struct KeepInputs {
    BYTE* log = nullptr; BYTE copy[kSwitchLogSize];
    explicit KeepInputs(int side) {
        Obj* p = Player(side); Obj* pad = p ? p->at<Obj*>(off::PiGamepad) : nullptr; const unsigned i = pad ? pad->at<unsigned>(0) : kSwitchLogs;
        if (i < kSwitchLogs && gKeepInputs) { log = reinterpret_cast<BYTE*>(gBase + kRvaSwitchLogs + i * kSwitchLogSize); memcpy(copy, log, sizeof copy); }
    }
    ~KeepInputs() { if (log) memcpy(log, copy, sizeof copy); }
};
static void StartMove(int side, Obj* b, Obj* cmd) { KeepInputs keep(side); nat::XferToSpecialMove()(b, cmd, 0, 0.f, 0, kAttackSpecial); }
static void DoAssist(Side& s) {
    Obj *a = nullptr, *b = nullptr, *foe = nullptr, *cmd = nullptr; Assist& as = s.as; const unsigned id = as.id; const char* name = ""; bool contact = false;
    const char* why = WhyNoAssist(s, a, b, foe);
    if (!why) {
        const MoveSet& m = MovesOf(s, b);
        for (int i = 0; i < m.n && !cmd; ++i) if (Obj* c = FindMove(b, m.hash[i])) if (nat::CheckRules()(c, b, foe)) { cmd = c; name = m.name[i]; contact = m.contact[i]; }
        if (!cmd) why = "o golpe nao e permitido agora";
        else if (!Place(a, b, foe, contact)) why = "posicao invalida";
    }
    if (why) { Log("P%d: assistencia negada: %s", s.index + 1, why); as.cooldown = 30; return; }
    const float before = Life(foe); Obj* first = foe;
    nat::SetActiveOpponent()(b, foe);
    nat::SetFaceDirection()(b, kFaceOpponentNow);
    nat::SetInvulnerable()(b, 0x7FFFFFFF);                                      // so a reserva; o principal continua vulneravel
    nat::SetOutOfPlayfield()(b, 0, 0); nat::SetCollisions()(b, 1, kLayerGameMode); nat::SetHidden()(b, 0);
    as.fielded = true;
    StartMove(s.index, b, cmd);
    const char* end = "golpe concluido"; bool struck = false, cut = true; int t = 0;
    for (;;) {
        nat::ProcSleep()(1);
        if (as.id != id) return;                                               // round novo ou vigia: ja foi recolhida
        if (!SessionValid() || Member(s.index, true) != b) { as.fielded = false; Log("P%d: assistencia abandonada: a luta mudou", s.index + 1); return; }
        const bool active = nat::HasActiveAttack()(b) != 0; struck |= active;
        if (++t >= 2 && !active) { cut = !struck; if (!struck) end = "o golpe nao comecou"; break; }
        if (as.stop) { end = "interrompida pela entrada do parceiro"; break; }
        if (!FightOn()) { end = "interrompida pelo fim do round"; break; }
        if (nat::AnyTwoPlayerAnim()() || nat::AnyCinema()()) { end = "interrompida por cinematica ou agarrao"; break; }
        if (t >= kAssistMax) { end = "tempo limite"; break; }
        Obj* now = Member(1 - s.index, false);
        if (now && now != foe) { foe = now; nat::SetActiveOpponent()(b, foe); }
    }
    ToBench(s, b);
    if (nat::HasActiveAttack()(b) || cut) nat::CleanupMoveObjects()(Global(kRvaGFG), kUntilNextMove, b);   // golpe interrompido nao deixa objetos na arena
    if (cut) Hush(b);
    ++as.count; as.cooldown = gCfg.assistCooldown;
    Log("P%d: assistencia %s: %s em %d ticks; vida do rival %.3f -> %.3f", s.index + 1, name, end, t, before, Life(first));
    nat::ProcSleep()(2);                                                       // o script do banco assume antes de liberar trocas
}
template <int I> static void AssistProc() {
    Side& s = gSide[I]; const unsigned id = s.as.id;
    GUARDED("assistencia", { DoAssist(s); })
    if (s.as.id == id) s.as.busy = s.as.stop = false;
    nat::ProcSleep()(1);
}
static void EndAssist(Side& s) {                                                // recolhe sem depender do processo
    if (s.as.fielded) if (Obj* b = Member(s.index, true)) ToBench(s, b);
    ++s.as.id; s.as.busy = s.as.stop = s.as.fielded = false; s.as.wanted = 0;
}
static void AssistStep(Side& s, bool pressed) {
    Assist& as = s.as;
    if (as.busy) { if (s.pending) as.stop = true; return; }                      // apertar de novo durante o golpe nao faz nada
    if (pressed) { as.wanted = kWantedTicks; as.quiet = false; }
    if (!as.wanted) return;
    Obj *a = nullptr, *b = nullptr, *foe = nullptr;
    if (const char* why = WhyNoAssist(s, a, b, foe)) {
        // Falta de golpe, derrota e intervalo sao definitivos para este pedido; o resto espera ate 2 s.
        if (as.cooldown > 0 || (b && (!rules::Standing(Read(s, b)) || !MovesOf(s, b).n))) as.wanted = 1;
        if (--as.wanted == 0 && !as.quiet) Log("P%d: assistencia negada: %s", s.index + 1, why);
        return;
    }
    if (gSide[1 - s.index].inNative) return;
    as.wanted = 0; as.busy = true; as.stop = false; as.ticks = 0; ++as.id;
    if (nat::ProcCreate()(s.index ? &AssistProc<1> : &AssistProc<0>, kPriDefault, kPidTest3, "MKXTAG_ASSIST", kBigStack)) return;
    as.busy = false; as.cooldown = 60; Log("P%d: falha ao criar o processo de assistencia", s.index + 1);
}

// ---------------------------------------------------------------- X-Ray em 60 quadros
// As cinematicas tem uma trilha que liga "30Hz": o motor passa a desenhar um tick sim, outro nao. O tick segue em
// 60 por segundo, entao desligar isso so desenha os quadros que faltam; nada fica mais rapido.
void hk::FrameSkipping(unsigned on, unsigned system) {
    GUARDED("quadros da cinematica", {
        if (on && (gCfg.xray60 == 2 || (gCfg.xray60 && (gCfg.tagOn || !gCfg.nativeMenu))) && !gDead && !Online()) { on = 0; static bool said; if (!said) { said = true; Log("cinematicas em 60 quadros"); } }
    })
    nat::FrameSkipping()(on, system);
}

// ---------------------------------------------------------------- 6) tick
// As duas equipes podem estar trocando ao mesmo tempo; so a chamada nativa em si nunca se sobrepoe.
static bool CanStart(const Side& s) { return gGap <= 0 && !gSide[1 - s.index].inNative; }
static bool StartSwap(Side& s, bool substitute, bool cancel = false) {
    s.busy = true; s.cancel = cancel; s.substitute = substitute; s.busyTicks = 0; gGap = kGapTicks;
    if (nat::ProcCreate()(s.index ? &SwapProc<1> : &SwapProc<0>, kPriDefault, kPidTest3, "MKXTAG_SWAP", kBigStack)) return true;
    s.busy = s.substitute = s.cancel = false; Log("P%d: falha ao criar o processo de troca", s.index + 1);
    return false;
}
// O membro abatido termina a reacao normalmente, intocavel e sem golpes; quando o jogo o considera livre,
// o parceiro entra. Nada e forcado durante agarrao, X-Ray ou queda.
static void Substitute(Side& s) {
    Obj *cur = nullptr, *next = nullptr;
    const char* why = WhyNot(s, cur, next, true);
    if (cur) {
        nat::SetInvulnerable()(cur, 0x7FFFFFFF);
        nat::DisableAttacks()(cur); nat::DisableMoveset()(cur); nat::DisablePowerAttacks()(cur);
    }
    if (!why && s.retry > 0) --s.retry;
    if (!why && s.retry <= 0 && CanStart(s)) { s.retry = 15; if (StartSwap(s, true)) return; }
    ++(nat::AnyTwoPlayerAnim()() || nat::AnyCinema()() ? s.hardWait : s.wait);
    if (s.wait <= gCfg.koTimeout && s.hardWait <= 3 * gCfg.koTimeout) return;
    Log("P%d: entrada automatica nao foi possivel (%s): o round termina pela regra do jogo", s.index + 1, why ? why : "recusada");
    LogRefusal(s, cur, next);
    Surrender(s);
}
static const char* Gate(const Side& s, Obj* cur, bool& cancel) {
    Obj* v = Member(1 - s.index, false);
    const rules::Offense o{ nat::HasActiveAttack()(cur) != 0, s.combo.by == cur, v && Reacting(v), s.combo.since, HitsOn(1 - s.index), s.combo.swaps };
    const rules::Gate g = rules::SwapGate(o, gCfg.tagCancel, gCfg.cancelWindow, gCfg.comboSwaps);
    cancel = g == rules::kCancel;
    return g == rules::kWaitCombo ? "limite de trocas neste combo" : g == rules::kWaitAttack ? "golpe em andamento" : nullptr;
}
// CPU: monta o que ela "ve", decide em cpu.h e faz o mesmo pedido de um botao. As recusas e os intervalos sao os do jogador.
static void CpuStep(Side& s) {
    if (!(gCfg.cpuSwap || gCfg.cpuAssist || gCfg.cpuCancel) || !s.live || s.pending || s.busy || s.wanted) return;
    Obj* drone = Drone(s.index); if (!drone) return;
    Obj *a = Member(s.index, false), *b = Member(s.index, true), *foe = Member(1 - s.index, false);
    if (!a || !b || !foe || a == b || Life(foe) <= rules::kDeadLine) return;
    const float over = drone->at<float>(off::DrLevelOverride), level = over >= 0.f && over < 100.f ? over : drone->at<float>(off::DrLevel);
    if (!s.cpu.seed) { LARGE_INTEGER q; QueryPerformanceCounter(&q); s.cpu.seed = q.LowPart | 1u; Log("P%d: CPU no nivel %.0f (habilidade Tag %.0f%%)", s.index + 1, level, cpu::Skill(level) * 100.f); }
    cpu::View v{}; Vec3 p{}, q{}; nat::GetLocation()(a, &p); nat::GetLocation()(foe, &q);
    v.own = ReadTeam(s); v.skill = cpu::Skill(level); v.gap = std::sqrt((q.x - p.x) * (q.x - p.x) + (q.y - p.y) * (q.y - p.y));
    v.selfReacting = Reacting(a); v.foeReacting = Reacting(foe); v.foeAir = Airborne(foe);
    v.attacking = nat::HasActiveAttack()(a) != 0; v.foeAttacking = nat::HasActiveAttack()(foe) != 0; v.combo = HitsOn(1 - s.index);
    v.landed = v.foeReacting && v.combo > 0 && s.combo.by == a && s.combo.since <= gCfg.cancelWindow;
    if (v.attacking) Gate(s, a, v.mayCancel);
    v.swapReady = s.roundTicks >= gCfg.startDelay && s.cooldown <= 0 && !s.as.busy && rules::Standing(v.own.partner);
    Obj *x, *y, *z; v.assistReady = gCfg.assists && !s.as.busy && !s.as.wanted && !WhyNoAssist(s, x, y, z);
    if (v.assistReady) v.contact = MovesOf(s, b).contact[0];
    const cpu::Act act = cpu::Step(s.cpu, v, { gCfg.cpuSwap, gCfg.cpuCancel, gCfg.cpuAssist });
    if (act == cpu::kNone) return;
    Log("P%d: CPU pede %s (vida %.0f%% e %.0f%%, distancia %.0f)", s.index + 1, act == cpu::kSwap ? "troca" : act == cpu::kCancel ? "Tag Cancel" : "assistencia", rules::Left(v.own.active) * 100.f, rules::Left(v.own.partner) * 100.f, v.gap);
    if (act == cpu::kAssist) { s.as.wanted = 10; s.as.quiet = true; }
    else { s.wanted = 30; s.quiet = true; s.onlyCancel = act == cpu::kCancel; }
}
static void Step(Side& s, bool pressed, bool on) {
    if (s.live && on) {
        if (s.roundTicks < 1 << 30) ++s.roundTicks;                            // conta a partir do inicio real da luta
        if (s.pending && !s.busy) { if (!s.as.busy) Substitute(s); return; }   // assistencia em curso: AssistStep a recolhe antes
    }
    if (s.busy) return;
    if (pressed) { if (!s.wanted || s.quiet) Log("P%d: pedido de troca", s.index + 1); s.wanted = kWantedTicks; s.onlyCancel = s.quiet = false; }
    if (!s.wanted) return;
    // O pedido fica guardado ate a troca ser permitida; assim um passo ou golpe em andamento nao o perde.
    Obj *cur = nullptr, *next = nullptr;
    const char* why = s.roundTicks < gCfg.startDelay ? "inicio do round" : s.cooldown > 0 ? "intervalo entre trocas" : s.as.busy ? "assistencia em andamento" : WhyNot(s, cur, next, false);
    bool cancel = false; if (!why) why = Gate(s, cur, cancel);
    if (s.onlyCancel && (why || !cancel)) { s.wanted = 0; s.onlyCancel = false; cpu::Refund(s.cpu); return; }   // a chance passou: nao vira troca comum
    if (why) {
        if (--s.wanted == 0 && s.quiet) cpu::Refund(s.cpu);
        else if (s.wanted == 0) { Log("P%d: troca negada: %s", s.index + 1, why); LogRefusal(s, cur, next); }
        return;
    }
    if (!CanStart(s)) return;                                                  // a outra equipe acabou de trocar: sai em seguida
    s.wanted = 0; s.onlyCancel = false;
    StartSwap(s, false, cancel);
}
static void Poll() {
    if (!gS.active || gDead) return;
    const bool pressed[2] = { SwapInputPressed(0), SwapInputPressed(1) };      // sempre lidos, para manter a borda correta
    const bool assist[2] = { gCfg.assists && AssistInputPressed(0), gCfg.assists && AssistInputPressed(1) };
    if (nat::IsGamePaused()(Global(kRvaGGameInfo))) return;                    // pausa nao consome prazos
    if (gGap > 0) --gGap;
    const bool on = SessionValid() && FightOn();
    for (Side& s : gSide) {
        if (s.cooldown > 0) --s.cooldown;
        if (s.busy && ++s.busyTicks > gCfg.entryTimeout + 120) { s.busy = s.substitute = s.inNative = s.cancel = false; s.cooldown = gCfg.cooldown; Log("P%d: processo de troca encerrado pelo jogo", s.index + 1); }
        ComboStep(s);
        if (s.live && on) { Judge(s); Protect(s); }                            // as duas equipes antes de qualquer decisao
    }
    if (gCfg.assists) for (Side& s : gSide) {
        Assist& as = s.as;
        if (as.cooldown > 0) --as.cooldown;
        if (as.busy && ++as.ticks > kAssistMax + 30) { EndAssist(s); as.cooldown = gCfg.assistCooldown; Log("P%d: processo de assistencia encerrado pelo jogo", s.index + 1); }
    }
    static unsigned turn; const int first = ++turn & 1;                        // nenhuma equipe tem prioridade fixa
    for (int k = 0; k < 2; ++k) { Side& s = gSide[k ^ first]; if (s.res.on) { if (on) CpuStep(s); Step(s, pressed[s.index], on); if (gCfg.assists) AssistStep(s, assist[s.index]); } }
}
static void Measure() {                                                        // mede tambem o Versus normal, para comparar
    if (!gCfg.perf) return;
    Obj *g = Global(kRvaGFG), *gi = Global(kRvaGGameInfo);
    const bool fight = g && gi && g->at<int>(off::GfgState) == kStatePlay && (g->at<unsigned>(off::GfgFlags) & kFightOn) && !nat::IsGamePaused()(gi);
    perf::Tick(fight, gS.active, gSide[0].swaps + gSide[1].swaps, gSide[0].as.count + gSide[1].as.count);
}
void hk::MKProcDispatch() {
    GUARDED("tick", { Poll(); Measure(); })
    menu::Tick();
    if (gCfg.hud) hud::Tick();                                                 // guarda propria: falha no HUD nao desliga o Tag
    nat::MKProcDispatch()();
}

// ---------------------------------------------------------------- 7) o que a interface le
// Textos pertencem ao jogo (idioma em uso): sao copiados na hora, em maiusculas e sem caracteres de controle.
static bool GameText(const char* key, wchar_t (&out)[32]) {
    out[0] = 0;
    if (!key || !*key || !nat::HasMKString()("PlayerSelect", key)) return false;
    const wchar_t* t = nat::MKString()("PlayerSelect", key); int n = 0;
    for (; t && *t && n < 31; ++t) if (*t >= 0x20) out[n++] = *t;
    out[n] = 0; CharUpperBuffW(out, n);
    return n > 0;
}
static void Plain(const char* id, wchar_t (&out)[32]) {                            // CHAR_SubZero_A -> SUBZERO A
    const char* p = strchr(id, '_'); int n = 0;
    for (p = p ? p + 1 : id; *p && n < 31; ++p) out[n++] = *p == '_' ? L' ' : static_cast<wchar_t>(static_cast<unsigned char>(*p));
    out[n] = 0; CharUpperBuffW(out, n);
}
const char* FighterOf(const char* costume) { CharItem* c = Find(costume); return !c ? costume : c->parent.index > 0 ? NameOf(c->parent) : NameOf(c->name); }
void DisplayName(const char* character, wchar_t (&out)[32]) { const char* f = FighterOf(character); if (!GameText(f, out)) Plain(f, out); }
void TraitName(const char* trait, wchar_t (&out)[32]) { if (!GameText(trait, out)) Plain(trait, out); }
void CostumeName(const char* costume, int number, wchar_t (&out)[32]) {            // skin sem nome proprio recebe um numero
    wchar_t fighter[32]; DisplayName(costume, fighter);
    if (!GameText(costume, out) || !wcscmp(out, fighter)) swprintf_s(out, L"SKIN %d", number);
}
int ListFighters(const char** out, int cap) {
    int n, k = 0; CharItem* c = Roster(n); wchar_t t[32];
    for (int i = 0; i < n && k < cap; ++i) {
        const char* id = NameOf(c[i].name);
        if (c[i].parent.index > 0 || _strnicmp(id, "CHAR_", 5) || c[i].at_traits().num < 1) continue;
        if (Available(c + i) && GameText(id, t)) out[k++] = id;
    }
    return k;
}
int ListCostumes(const char* fighter, const char** out, int cap) {       // ordem e filtro do proprio jogo
    Obj* g = Global(kRvaGFG); int k = 0; const int n = static_cast<int>(nat::GetNumCostumes()(g, 0, fighter, 1));
    for (int i = 0; i < n && k < cap; ++i) if (const char* id = nat::GetCostume()(g, 0, fighter, i, 1)) out[k++] = id;
    return k;
}
int ListTraits(const char* costume, const char* fighter, const char** out, int cap) {
    CharItem* c = Find(costume); if (!c || c->at_traits().num < 1) c = Find(fighter);
    if (!c) return 0;
    const TArr& t = c->at_traits(); int k = 0;
    for (int i = 0; i < t.num && k < cap; ++i) { const char* id = Text(t.data[i]); if (*id && nat::IsValidTrait()(Global(kRvaGFG), costume, id)) out[k++] = id; }
    return k;
}
bool VersusMenuAllowed() { return !gDead && ModeAllowed() && Global(kRvaGFG)->at<int>(off::GfgState) == kStateSelect; }
void ForgetSession() { if (!SessionValid()) gS = {}; }
void ForgetLeads() { for (auto& l : gLast) l = {}; }

static void TeamView(Side& s, ui::TeamHud& h) {
    Obj *a = Member(s.index, false), *b = Member(s.index, true);
    if (!s.res.on || !a || !b || a == b) return;
    const bool swapped = a == s.extra;                                             // extra: lutador que entrou na partida como reserva
    h.on = true; h.swaps = s.swaps; h.cancels = s.cancels; h.duos = s.duos; h.duoHits = s.duoHits;
    wcscpy_s(h.bench, swapped ? s.leadName : s.extraName); wcscpy_s(h.active, swapped ? s.extraName : s.leadName);
    wcscpy_s(h.trait, swapped ? s.leadVar : s.extraVar);
    const float max = b->at<float>(off::ChMaxLife), v = max > 0.f ? Life(b) / max : 0.f;
    const bool down = IsDown(s, b);
    h.life = down || !(v > 0.f) ? 0.f : v > 1.f ? 1.f : v;
    h.entering = s.busy || s.pending;
    const int late = gCfg.startDelay - s.roundTicks;
    if (down) h.state = ui::kDown;
    else if (h.entering) { h.state = ui::kWait; h.wait = 1.f; }
    else if (!FightOn()) h.state = ui::kBlocked;                                   // introducao, fim de round, Finish Him
    else if (late > 0) { h.state = ui::kWait; h.wait = static_cast<float>(late) / gCfg.startDelay; }
    else if (s.cooldown > 0) { h.state = ui::kWait; h.wait = static_cast<float>(s.cooldown) / gCfg.cooldown; }
    else h.state = nat::CanTagSwap()(a) ? ui::kReady : ui::kBlocked;
    if (!gCfg.assists) return;
    if (down) h.assist = ui::kAssistDown;
    else if (!MovesOf(s, b).n) h.assist = ui::kAssistNone;
    else if (s.as.busy) h.assist = ui::kAssistActive;
    else if (s.as.cooldown > 0) { h.assist = ui::kAssistWait; h.assistWait = static_cast<float>(s.as.cooldown) / gCfg.assistCooldown; if (h.assistWait > 1.f) h.assistWait = 1.f; }
    else if (late > 0) { h.assist = ui::kAssistWait; h.assistWait = static_cast<float>(late) / gCfg.startDelay; }
    else h.assist = ui::kAssistReady;
}
// Vale enquanto a partida existir. Quem mostra e esconde e o proprio jogo: as pecas ficam dentro da barra de vida original.
void FightView(ui::FightHud& h) {
    if (!SessionValid() || Global(kRvaGFG)->at<int>(off::GfgState) != kStatePlay) return;
    for (int i = 0; i < 2; ++i) { TeamView(gSide[i], h.team[i]); h.show = h.show || h.team[i].on; }
}

#ifdef DEVTEST
#include "devtest.inc"
#endif
