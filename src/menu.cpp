// "Luta em Duplas" no menu do proprio jogo. O menu e uma lista de MenuItem no script MainMenu.mko: aqui entra um
// item a mais, na memoria, e quem desenha, navega e aceita continua sendo o jogo. Nada e gravado no disco.
// O item novo chama a mesma funcao do original; so o que foi aceito decide se a partida e Tag.
#include "tag.h"
#include "support.h"
#include "tagview.h"
#include <cstring>

namespace {
struct Menu;
struct Item { const char* name; unsigned accept, localize, enabled, visible; unsigned long long cats; Menu* menu; int index; unsigned installed; };
struct Menu { Item** table; int num; unsigned exit; Menu* parent; Item* parentItem; int parentIndex, pad; };
struct Var { void* data; unsigned hash, size, stride, pad; };
static_assert(sizeof(Item) == 0x30 && sizeof(Menu) == 0x28 && sizeof(Var) == 0x18, "layout do PDB");
enum { kMaxItems = 10 };                                                        // linhas do filme do menu

struct Slot { const char *var, *key, *accept; Item item; Item* table[kMaxItems]; const Item* base; };   // base: item original, valido so no menu
Slot gSlot[2] = { { "SingleFight", "SingleFight", "GoingToSinglePlayerVersus", {}, {}, nullptr },       // contra a CPU
                  { "Versus", "PlayerVPlayerOffline", "GoingToMultiplayerVersus", {}, {}, nullptr } };  // dois jogadores
char gLabel[24] = "TAG TEAM";
const char gSingleKey[] = "SingleFight";                                        // chave do texto "Luta Unica" do jogo
const char* gVersusName;                                                        // nome original do item de dois jogadores
enum Choice { kNothing, kSingle, kTag } gChoice;
bool gFailed; int gSaid = -1;

unsigned Hash(const char* s) { unsigned v = 0x811C9DC5; for (; *s; ++s) v = v * 0x1000193 ^ static_cast<unsigned char>(*s); return v; }

bool Sound(const Slot& s, const Item* b) {                                      // so mexe no que for exatamente o esperado
    if (!b || !b->name || b->accept != Hash(s.accept) || !b->menu) return false;
    const Menu* m = b->menu;
    if (!m->table || m->num < 1 || m->num > kMaxItems || b->index < 0 || b->index >= m->num || m->table[b->index] != b) return false;
    for (int i = 0; i < m->num; ++i) if (!m->table[i] || m->table[i]->menu != m || m->table[i]->index != i) return false;
    return true;
}
bool Add(Obj* script, Slot& s) {
    Item* b = static_cast<Item*>(nat::ScriptVariable()(script, s.var, 1));
    if (!Sound(s, b)) return false;
    Menu* m = b->menu; const bool fresh = m->table != s.table;
    if (fresh && (m->num >= kMaxItems || (strcmp(b->name, s.key) && b->name != gSingleKey))) return false;
    s.base = b; s.item = *b; s.item.name = gLabel; s.item.localize = 0; s.item.cats = 0; s.item.index = b->index + 1;
    if (!fresh) return true;
    const int at = b->index + 1, n = m->num + 1;
    for (int i = 0; i < n; ++i) { s.table[i] = i < at ? m->table[i] : i == at ? &s.item : m->table[i - 1]; }
    for (int i = 0; i < n; ++i) s.table[i]->index = i;
    m->table = s.table; m->num = n;
    Var** v = script->at<Var**>(off::MsStatics); const unsigned count = script->at<unsigned>(off::MsStaticCount);
    for (unsigned i = 0; v && i < count; ++i) {                                  // submenus guardam a posicao do item de onde vieram
        if (v[i]->size != sizeof(Menu) || v[i]->stride != sizeof(Menu)) continue;
        Menu* c = static_cast<Menu*>(v[i]->data);
        if (c && c->parentItem && c->parentItem->menu == m) c->parentIndex = c->parentItem->index;
    }
    return true;
}
void Language() {
    FStr l{}; nat::GameLanguage()(&l);
    strcpy_s(gLabel, l.data && l.num > 0 && !_stricmp(l.data, "POR") ? "LUTA EM DUPLAS" : "TAG TEAM");
    if (l.data) { Obj* a = Global(kRvaGMalloc); reinterpret_cast<void (*)(Obj*, void*)>(a->at<void**>(0)[6])(a, l.data); }
}
void EnterMenu() {                                                               // de volta ao menu: nada do Tag continua valendo
    gCfg.tagOn = false; gChoice = kNothing; ForgetSession(); ForgetLeads();
    char file[] = "MainMenu.mko"; const FStr name{ file, sizeof file, sizeof file };
    Obj* script = nat::FindScript()(&name);
    Language();
    const bool one = script && Add(script, gSlot[0]), two = script && Add(script, gSlot[1]);
    if (two) {                                                                   // "Luta Unica" tambem no menu de dois jogadores
        Item* b = gSlot[1].item.menu->table[gSlot[1].item.index - 1];
        if (b->name != gSingleKey) { gVersusName = b->name; b->name = gSingleKey; }
    }
    if (const int said = one + two * 2; said != gSaid) { gSaid = said; Log("menu: opcao %s contra a CPU: %s; dois jogadores: %s", gLabel, one ? "criada" : "NAO criada", two ? "criada" : "NAO criada"); }
}
void ModeSet(const char* mode) {
    if (!mode) return;
    gSlot[0].base = gSlot[1].base = nullptr;                                     // o script do menu pode ser descarregado
    if (!strcmp(mode, "GM_MAINMENU")) { EnterMenu(); return; }
    if (strcmp(mode, "GM_SINGLE_VERSUS_OFF") && strcmp(mode, "GM_MULTI_VERSUS_OFF")) { gCfg.tagOn = false; gChoice = kNothing; return; }
    if (gChoice == kNothing) return;                                             // revanche e volta a selecao mantem o modo
    gCfg.tagOn = gChoice == kTag; gChoice = kNothing;
    Log("menu: %s", gCfg.tagOn ? "Luta em Duplas" : "Luta Unica (jogo original)");
}
void Fail(const char* where, unsigned code) { gFailed = true; gCfg.tagOn = false; Log("menu: falha em %s (%08X); so a Luta Unica fica disponivel", where, code); }
}

// O jogo bloqueia modos ainda nao baixados depois de abrir o menu: o item novo segue sempre o original.
void menu::Tick() {
    if (!gCfg.nativeMenu || gFailed || !(gSlot[0].base || gSlot[1].base)) return;
    __try {
        Obj* g = Global(kRvaGFG);
        if (!g || g->at<int>(off::GfgMode) != -1) { gSlot[0].base = gSlot[1].base = nullptr; return; }
        for (Slot& s : gSlot) if (s.base) { s.item.enabled = s.base->enabled; s.item.visible = s.base->visible; s.item.installed = s.base->installed; }
    } __except (EXCEPTION_EXECUTE_HANDLER) { Fail("Tick", GetExceptionCode()); }
}

// Aceitar um item: o jogo avisa a sua telemetria com o nome dele. O item do mod nao e enviado e os originais
// seguem com o nome original.
void hk::MenuAccepted(const char* name) {
    if (gCfg.nativeMenu && !gFailed) {
        gChoice = name == gLabel ? kTag : kSingle;
        if (name == gLabel) return;
        if (name == gSingleKey && gVersusName) name = gVersusName;
    }
    nat::MenuAccepted()(name);
}
void hk::SetGameMode(Obj* g, int mode, const char* name) {
    nat::SetGameMode()(g, mode, name);
    if (!gCfg.nativeMenu || gFailed) return;
    __try { ModeSet(name); } __except (EXCEPTION_EXECUTE_HANDLER) { Fail("SetGameMode", GetExceptionCode()); }
}
