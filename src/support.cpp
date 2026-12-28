#include "support.h"
#include "tag.h"
#include <xinput.h>
#include <bcrypt.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <initializer_list>

uintptr_t gBase;
Config gCfg;

// ---------------------------------------------------------------- log
static HANDLE gLog = INVALID_HANDLE_VALUE;
static volatile LONG gLines;

void OpenLog(const wchar_t* path) {
    gLog = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
}
void Log(const char* fmt, ...) {
    if (gLog == INVALID_HANDLE_VALUE || InterlockedIncrement(&gLines) > 4000) return;
    SYSTEMTIME t; GetLocalTime(&t);
    char b[512];
    int n = snprintf(b, sizeof b, "%02d:%02d:%02d.%03d ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    va_list a; va_start(a, fmt);
    int m = vsnprintf(b + n, sizeof b - n - 2, fmt, a);
    va_end(a);
    if (m < 0) return;
    n = static_cast<int>(strlen(b));
    b[n++] = '\r'; b[n++] = '\n';
    DWORD w; WriteFile(gLog, b, n, &w, nullptr);
}

// ---------------------------------------------------------------- configuracao
static void Str(const wchar_t* ini, const wchar_t* key, const wchar_t* def, char (&out)[64]) {
    wchar_t w[64]; GetPrivateProfileStringW(L"MKXTag", key, def, w, 64, ini);
    size_t i = 0;                                        // so [A-Za-z0-9_]: vira nome de pacote do jogo
    for (; w[i] && i < 63; ++i) {
        wchar_t c = w[i];
        bool ok = c == L'_' || (c >= L'0' && c <= L'9') || (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z');
        if (!ok) { i = 0; break; }
        out[i] = static_cast<char>(c);
    }
    out[i] = 0;
}
static int Num(const wchar_t* ini, const wchar_t* key, int def, int lo, int hi) {
    wchar_t w[32], d[16]; swprintf_s(d, L"%d", def);
    GetPrivateProfileStringW(L"MKXTag", key, d, w, 32, ini);
    long v = wcstol(w, nullptr, 0);                      // aceita 0x..
    return v < lo || v > hi ? def : static_cast<int>(v);
}
static wchar_t gIni[MAX_PATH], gTeams[MAX_PATH];
bool AssistMovesFor(const char* key, char (&out)[96]) {
    wchar_t k[64], w[96]; int i = 0;
    for (; key[i] && i < 63; ++i) k[i] = static_cast<unsigned char>(key[i]);
    k[i] = 0; out[0] = 0;
    if (!*gIni || !i || !GetPrivateProfileStringW(L"AssistMoves", k, L"", w, 96, gIni)) return false;
    for (i = 0; w[i]; ++i) out[i] = w[i] < 0x80 ? static_cast<char>(w[i]) : '?';
    out[i] = 0;
    return true;
}
void LoadConfig(const wchar_t* ini) {
    wcscpy_s(gIni, ini); gTeams[0] = 0;
    gCfg.enabled       = Num(ini, L"Enabled", 0, 0, 1) != 0;   // sem INI o mod fica desligado
    wchar_t m[8]; GetPrivateProfileStringW(L"MKXTag", L"Mode", L"2v2", m, 8, ini);
    gCfg.twoVsTwo      = _wcsicmp(m, L"2v1") != 0;
    TeamCfg &p1 = gCfg.team[0], &p2 = gCfg.team[1];
    Str(ini, L"Reserve",          L"CHAR_SubZero_A",    p1.reserve);
    Str(ini, L"ReserveTrait",     L"TRAIT_Subzero1",    p1.trait);
    Str(ini, L"Alternate",        L"CHAR_Scorpion_A",   p1.alt);
    Str(ini, L"AlternateTrait",   L"TRAIT_Scorpion1",   p1.altTrait);
    Str(ini, L"P2Reserve",        L"CHAR_Raiden_A",     p2.reserve);
    Str(ini, L"P2ReserveTrait",   L"TRAIT_Raiden1",     p2.trait);
    Str(ini, L"P2Alternate",      L"CHAR_JohnnyCage_A", p2.alt);
    Str(ini, L"P2AlternateTrait", L"TRAIT_JohnnyCage1", p2.altTrait);
    p1.key             = Num(ini, L"SwapKey", VK_F6, 0, 0xFE);
    p2.key             = Num(ini, L"P2SwapKey", VK_F7, 0, 0xFE);
    p1.assistKey       = Num(ini, L"AssistKey", VK_F8, 0, 0xFE);
    p2.assistKey       = Num(ini, L"P2AssistKey", VK_F9, 0, 0xFE);
    p1.padIndex        = Num(ini, L"PadIndex", -1, -1, 3);
    p2.padIndex        = Num(ini, L"P2PadIndex", -1, -1, 3);
    gCfg.cpuSwap       = Num(ini, L"CpuSwap", Num(ini, L"P2CpuSwap", 0, 0, 1), 0, 1) != 0;   // P2CpuSwap: nome ate a 0.0.7.1
    gCfg.cpuAssist     = Num(ini, L"CpuAssist", 0, 0, 1) != 0;
    gCfg.cpuCancel     = Num(ini, L"CpuTagCancel", 0, 0, 1) != 0;
    gCfg.perf          = Num(ini, L"Diagnostics", 0, 0, 1) != 0;
    gCfg.contactForward = Num(ini, L"AssistContactForward", 90, 0, 90);
    gCfg.xray60        = Num(ini, L"XRay60", 0, 0, 2);
    gCfg.nativeMenu    = Num(ini, L"NativeMenu", 0, 0, 1) != 0;   // INI antigo: o painel continua escolhendo o modo
    gCfg.tagOn         = !gCfg.nativeMenu;
    gCfg.ui            = Num(ini, L"Interface", 0, 0, 1) != 0;
    gCfg.hud           = gCfg.ui && Num(ini, L"Hud", 1, 0, 1) != 0;
    gCfg.menu          = gCfg.ui && Num(ini, L"TeamSelect", 1, 0, 1) != 0;
    gCfg.hudGap        = static_cast<float>(Num(ini, L"HudGap", 4, 0, 9));
    gCfg.menuX         = static_cast<float>(Num(ini, L"SelectX", 48, 0, 500));
    gCfg.menuY         = static_cast<float>(Num(ini, L"SelectY", 150, 0, 560));
    gCfg.padEnabled    = Num(ini, L"PadEnabled", 1, 0, 1) != 0;
    gCfg.padButton     = Num(ini, L"PadButton", XINPUT_GAMEPAD_RIGHT_THUMB, 1, 0xFFFF);
    gCfg.assists       = Num(ini, L"Assists", 0, 0, 1) != 0;     // INI antigo: continua sem assistencias
    gCfg.assistButton  = Num(ini, L"AssistPadButton", XINPUT_GAMEPAD_LEFT_THUMB, 0, 0xFFFF);
    gCfg.assistCooldown = Num(ini, L"AssistCooldownTicks", 480, 60, 7200);
    gCfg.tagCancel     = Num(ini, L"TagCancel", 0, 0, 1) != 0;   // INI antigo: sem cancelamento
    gCfg.cancelWindow  = Num(ini, L"TagCancelWindowTicks", 20, 4, 60);
    gCfg.cancelHold    = Num(ini, L"TagCancelHoldTicks", 12, 0, 20);
    gCfg.comboSwaps    = Num(ini, L"ComboSwapLimit", 1, 1, 3);
    gCfg.icon          = Num(ini, L"VariationIcon", 0, 0, 1) != 0;
    gCfg.remember      = gCfg.menu && Num(ini, L"RememberTeams", 0, 0, 1) != 0;
    if (gCfg.assistButton == gCfg.padButton) gCfg.assistButton = 0;   // a troca tem preferencia sobre a assistencia
    for (TeamCfg* t : { &p1, &p2 }) if (t->assistKey == p1.key || t->assistKey == p2.key) t->assistKey = 0;
    if (p2.assistKey == p1.assistKey) p2.assistKey = 0;
    gCfg.cooldown      = Num(ini, L"CooldownTicks", 48, 30, 3600);
    gCfg.startDelay    = Num(ini, L"RoundStartDelayTicks", 60, 0, 3600);
    gCfg.entryTimeout  = Num(ini, L"EntryTimeoutTicks", 180, 30, 1200);
    gCfg.koTimeout     = Num(ini, L"KoTimeoutTicks", 600, 120, 3600);
    gCfg.enterFromSide = Num(ini, L"EnterFromSide", 1, 0, 1) != 0;
    gCfg.mirrorAssets  = Num(ini, L"MirrorPrimaryAssets", 1, 0, 1) != 0;
}

// Ultimas duplas: um INI proprio ao lado do mod. Nomes passam pelo mesmo filtro do INI principal e, ao carregar a
// partida, pelas mesmas consultas de elenco, instalacao e desbloqueio.
void LoadTeams(const wchar_t* file) {
    if (!gCfg.remember) return;
    wcscpy_s(gTeams, file);
    for (int i = 0; i < 2; ++i) {
        char who[64], trait[64];
        Str(file, i ? L"P2Reserve" : L"Reserve", L"", who); Str(file, i ? L"P2ReserveTrait" : L"ReserveTrait", L"", trait);
        if (!*who) continue;
        TeamCfg& t = gCfg.team[i]; strcpy_s(t.reserve, who); strcpy_s(t.trait, trait); t.chosen = true;
        Log("dupla lembrada: P%d = %s / %s", i + 1, who, *trait ? trait : "sem variacao");
    }
}
void SaveTeams() {
    if (!*gTeams) return;
    bool ok = true;
    for (int i = 0; i < 2; ++i) {
        const TeamCfg& t = gCfg.team[i]; if (!t.chosen) continue;
        wchar_t a[64], b[64]; swprintf_s(a, L"%hs", t.reserve); swprintf_s(b, L"%hs", t.trait);
        ok = WritePrivateProfileStringW(L"MKXTag", i ? L"P2Reserve" : L"Reserve", a, gTeams) && WritePrivateProfileStringW(L"MKXTag", i ? L"P2ReserveTrait" : L"ReserveTrait", b, gTeams) && ok;
    }
    if (!ok) Log("duplas nao foram gravadas (erro %lu)", GetLastError());
}

// ---------------------------------------------------------------- executavel
static bool FileSha256(const wchar_t* path, char (&hex)[65]) {
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    BCRYPT_ALG_HANDLE alg = nullptr; BCRYPT_HASH_HANDLE h = nullptr;
    static BYTE buf[1 << 16]; BYTE dig[32]; DWORD n = 0; bool ok = false;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) >= 0 &&
        BCryptCreateHash(alg, &h, nullptr, 0, nullptr, 0, 0) >= 0) {
        ok = true;
        for (;;) {
            if (!ReadFile(f, buf, sizeof buf, &n, nullptr)) { ok = false; break; }
            if (!n) break;
            if (BCryptHashData(h, buf, n, 0) < 0) { ok = false; break; }
        }
        ok = ok && BCryptFinishHash(h, dig, sizeof dig, 0) >= 0;
    }
    if (h) BCryptDestroyHash(h);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    CloseHandle(f);
    if (ok) for (int i = 0; i < 32; ++i) sprintf_s(hex + i * 2, 3, "%02x", dig[i]);
    return ok;
}

struct Sig { uint32_t rva; BYTE b[8]; };
static const Sig kSigs[] = {
#include "native_sig.inc"      // gerado por tools/gensig.py a partir do executavel verificado
};

bool VerifyExecutable() {
    gBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(gBase);
    auto nt  = reinterpret_cast<IMAGE_NT_HEADERS64*>(gBase + dos->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != kTimeDateStamp) { Log("executavel de outra versao (carimbo %08X)", nt->FileHeader.TimeDateStamp); return false; }
    wchar_t p[MAX_PATH]; char hex[65] = "";
    DWORD n = GetModuleFileNameW(nullptr, p, MAX_PATH);
    if (!n || n == MAX_PATH || !FileSha256(p, hex)) { Log("nao foi possivel calcular o SHA-256 do executavel"); return false; }
    if (strcmp(hex, kExeSha256)) { Log("SHA-256 nao confere: %s", hex); return false; }
    for (const Sig& s : kSigs)
        if (memcmp(reinterpret_cast<void*>(gBase + s.rva), s.b, 8)) { Log("rotina nativa %X alterada em memoria (outro mod?)", s.rva); return false; }
    return true;
}

// ---------------------------------------------------------------- ganchos: troca o rel32 de um CALL
struct Hook { uint32_t site, target; void* detour; const char* name; int set; int32_t saved; bool on; };
#define NATIVE(...)
#define HOOK(id, site, orig) { site, nat::orig##_rva, reinterpret_cast<void*>(&hk::id), #id, kHooksTag, 0, false },
#define HOOK_UI(id, site, orig) { site, nat::orig##_rva, reinterpret_cast<void*>(&hk::id), #id, kHooksUi, 0, false },
#define HOOK_MENU(id, site, orig) { site, nat::orig##_rva, reinterpret_cast<void*>(&hk::id), #id, kHooksMenu, 0, false },
static Hook gHooks[] = {
#include "native.def"
};

static BYTE* AllocNear(uintptr_t at) {
    SYSTEM_INFO si; GetSystemInfo(&si);
    const uintptr_t g = si.dwAllocationGranularity;
    for (uintptr_t d = g; d < 0x70000000; d += g) {      // abaixo da imagem, dentro de +-2 GB
        if (at < d + g) break;
        uintptr_t p = (at - d) / g * g;
        if (void* m = VirtualAlloc(reinterpret_cast<void*>(p), g, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) return static_cast<BYTE*>(m);
    }
    return nullptr;
}
static bool WriteRel(BYTE* call, int32_t rel) {
    DWORD old;
    if (!VirtualProtect(call, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
    *reinterpret_cast<volatile int32_t*>(call + 1) = rel;   // 4 bytes dentro de uma unica linha de cache
    VirtualProtect(call, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), call, 5);
    return true;
}
bool InstallHooks(int set) {
    for (Hook& h : gHooks) {                              // 1) confere todos antes de alterar qualquer um
        if (h.set != set) continue;
        BYTE* c = reinterpret_cast<BYTE*>(gBase + h.site);
        memcpy(&h.saved, c + 1, 4);
        if (c[0] != (set == kHooksMenu ? 0xE9 : 0xE8) || c + 5 + h.saved != reinterpret_cast<BYTE*>(gBase + h.target)) { Log("gancho %s: bytes inesperados", h.name); return false; }
        if ((reinterpret_cast<uintptr_t>(c + 1) & 63) > 60) { Log("gancho %s: desalinhado", h.name); return false; }
    }
    BYTE* t = AllocNear(gBase);
    if (!t) { Log("sem memoria proxima ao modulo"); return false; }
    int i = 0;
    for (Hook& h : gHooks) {                              // jmp [rip+0]; endereco absoluto
        BYTE* s = t + 16 * i++;
        s[0] = 0xFF; s[1] = 0x25; memset(s + 2, 0, 4); memcpy(s + 6, &h.detour, 8);
    }
    DWORD old;
    if (!VirtualProtect(t, 4096, PAGE_EXECUTE_READ, &old)) { Log("falha ao proteger trampolins"); return false; }
    FlushInstructionCache(GetCurrentProcess(), t, 4096);
    i = 0;
    for (Hook& h : gHooks) {
        if (h.set != set) { ++i; continue; }
        BYTE* c = reinterpret_cast<BYTE*>(gBase + h.site);
        h.on = WriteRel(c, static_cast<int32_t>(t + 16 * i++ - (c + 5)));
        if (!h.on) {
            Log("gancho %s: falha de escrita, desfazendo", h.name);
            for (Hook& u : gHooks) if (u.on && u.set == set) { WriteRel(reinterpret_cast<BYTE*>(gBase + u.site), u.saved); u.on = false; }
            return false;                                 // os trampolins ficam: uma chamada pode estar em curso
        }
    }
    return true;
}

// ---------------------------------------------------------------- entrada
typedef DWORD(WINAPI* XGetState_t)(DWORD, XINPUT_STATE*);
static XGetState_t LoadXInput() {
    for (const wchar_t* n : { L"xinput1_3.dll", L"xinput1_4.dll", L"xinput9_1_0.dll" })
        if (HMODULE m = GetModuleHandleW(n)) if (auto f = GetProcAddress(m, "XInputGetState")) return reinterpret_cast<XGetState_t>(f);
    HMODULE m = LoadLibraryExW(L"xinput1_4.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    return m ? reinterpret_cast<XGetState_t>(GetProcAddress(m, "XInputGetState")) : nullptr;
}
// Botao fisico lido do GAMEPAD que o jogo ligou a este jogador: nunca o controle do adversario.
static int SwitchIndex(int xinput) {                                          // ordem de Input::m_PhysicalSwitchMap
    switch (xinput) { case 0x10: return 8; case 0x20: return 9; case 0x40: return 10; case 0x100: return 12; case 0x200: return 13; default: return 11; }
}
Obj* PhysicalPad(int side) {
    Obj* g = Global(kRvaGFG); Obj* p = g ? g->at<Obj*>(off::GfgPlayers + side * 8) : nullptr;
    Obj* pad = p ? p->at<Obj*>(off::PiGamepad) : nullptr;
    if (pad && pad->at<unsigned>(0) > kLastPhysicalPad) pad = pad->at<Obj*>(off::GpLinked);
    return pad && pad->at<unsigned>(0) <= kLastPhysicalPad ? pad : nullptr;
}
static bool GamePadDown(int side, int button) {
    Obj* pad = PhysicalPad(side);
    if (!pad) return false;
    const int i = SwitchIndex(button);
    const unsigned bit = pad->at<unsigned>(off::GpFlags) & kPadPhysicalMap ? 1u << i : pad->at<unsigned>(off::GpSwitchMap + i * 4);
    return bit && (pad->at<unsigned>(off::GpButtons) & bit) == bit;
}
static bool XInputDown(int index, int button) {                               // so se o INI fixar o numero do controle
    static XGetState_t get; static bool tried; static int retry[4];
    if (!tried) { tried = true; get = LoadXInput(); }
    if (!get || --retry[index] > 0) return false;
    XINPUT_STATE s{};
    if (get(index, &s) != ERROR_SUCCESS) { retry[index] = 300; return false; }   // consultar controle ausente a cada quadro e lento
    retry[index] = 0;
    return (s.Gamepad.wButtons & button) == button;
}
#ifdef SELFTEST
bool gFakeKey[2], gFakeAssist[2];
static bool KeyDown(int side, bool assist) { bool& f = (assist ? gFakeAssist : gFakeKey)[side]; const bool k = f; f = false; return k; }
static bool Focused() { return true; }
#elif defined(DEVTEST)                                                          // so na build de testes: nunca vai no pacote
bool gFakeKey[2], gFakeAssist[2];
static bool KeyDown(int side, bool assist) { bool& f = (assist ? gFakeAssist : gFakeKey)[side]; const bool k = f; f = false; return k; }
static bool Focused() { return true; }
#else
static bool KeyDown(int side, bool assist) { const int k = assist ? gCfg.team[side].assistKey : gCfg.team[side].key; return k && (GetAsyncKeyState(k) & 0x8000); }
static bool Focused() { DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); return pid == GetCurrentProcessId(); }
#endif
static bool Down(int side, bool assist) {
    if (!Focused()) return false;
    const int index = gCfg.team[side].padIndex, button = assist ? gCfg.assistButton : gCfg.padButton;
    const bool key = KeyDown(side, assist);
    return (gCfg.padEnabled && button && (index < 0 ? GamePadDown(side, button) : XInputDown(index, button))) || key;
}
bool SwapInputDown(int side) { return Down(side, false); }
static bool Pressed(int side, bool assist) {
    static bool was[2][2] = { { true, true }, { true, true } };   // exige soltar antes do primeiro uso
    const bool down = Down(side, assist), edge = down && !was[assist][side];
    was[assist][side] = down;
    return edge;
}
bool SwapInputPressed(int side) { return Pressed(side, false); }
bool AssistInputPressed(int side) { return Pressed(side, true); }
