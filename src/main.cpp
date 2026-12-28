#include "support.h"
#include "perf.h"
#include <cwchar>

static DWORD WINAPI Init(void* self) {
    wchar_t p[MAX_PATH], q[MAX_PATH];
    DWORD n = GetModuleFileNameW(static_cast<HMODULE>(self), p, MAX_PATH);
    wchar_t* dot = n && n < MAX_PATH ? wcsrchr(p, L'.') : nullptr;
    if (!dot || dot - p > MAX_PATH - 12) return 0;
    *dot = 0;
    swprintf_s(q, L"%s.ini", p); LoadConfig(q);
    if (!gCfg.enabled) return 0;                          // desligado: nada e tocado, nem o log
    swprintf_s(q, L"%s.log", p); OpenLog(q);
    Log("MKXTag 1.0.0 RC1");
    if (!VerifyExecutable()) { Log("mod desativado: executavel incompativel"); return 0; }
    if (!InstallHooks(false))     { Log("mod desativado: ganchos nao instalados"); return 0; }
    swprintf_s(q, L"%s_duplas.ini", p); LoadTeams(q);
    Log("ganchos instalados; modo %s", gCfg.twoVsTwo ? "2v2" : "2v1");
    if (gCfg.ui && !InstallHooks(true)) { gCfg.ui = gCfg.menu = false; Log("selecao de duplas desligada: ganchos nao instalados; o Tag continua pelo INI"); }
    if (gCfg.nativeMenu && !InstallHooks(kHooksMenu)) { gCfg.nativeMenu = false; Log("menu nativo desligado: ganchos nao instalados; o Versus comeca normal e o painel liga o Tag"); }
    Log("modo Tag: %s", gCfg.nativeMenu ? "escolhido no menu do jogo" : gCfg.tagOn ? "sempre ligado no Versus" : "pelo painel");
    Log("interface: HUD nativo %s, selecao de duplas %s", gCfg.hud ? "ligado" : "desligado", gCfg.menu ? "ligada" : "desligada");
    for (int i = 0; i < 2; ++i) {
        const TeamCfg& t = gCfg.team[i];
        if (!i || gCfg.twoVsTwo) Log("INI P%d: reserva=%s/%s tecla=0x%02X controle=%d", i + 1, t.reserve, t.trait, t.key, t.padIndex);
    }
    if (gCfg.assists) Log("assistencias ligadas: teclas 0x%02X e 0x%02X, botao 0x%X, intervalo %d ticks", gCfg.team[0].assistKey, gCfg.team[1].assistKey, gCfg.padEnabled ? gCfg.assistButton : 0, gCfg.assistCooldown);
    else Log("assistencias desligadas");
    if (gCfg.tagCancel) Log("Tag Cancel ligado: janela %d ticks, rival seguro %d ticks, %d troca(s) por combo", gCfg.cancelWindow, gCfg.cancelHold, gCfg.comboSwaps);
    else Log("Tag Cancel desligado");
    Log("CPU: troca %s, assistencia %s, Tag Cancel %s", gCfg.cpuSwap ? "ligada" : "desligada", gCfg.cpuAssist && gCfg.assists ? "ligada" : "desligada", gCfg.cpuCancel && gCfg.tagCancel ? "ligado" : "desligado");
    if (gCfg.perf && gCfg.ui) { swprintf_s(q, L"%s_desempenho.csv", p); perf::Open(q); Log("diagnostico de desempenho ligado"); }
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, void*) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        HMODULE pin;                                      // os ganchos apontam para ca: nunca descarregar
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&DllMain), &pin);
        if (HANDLE t = CreateThread(nullptr, 0, Init, self, 0, nullptr)) CloseHandle(t);
    }
    return TRUE;
}
