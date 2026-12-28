// Log, configuracao, verificacao do executavel e ganchos.
#pragma once
#include "native.h"

struct TeamCfg {
    char reserve[64], trait[64], alt[64], altTrait[64];
    bool chosen;                  // escolhida no painel
    int  key, assistKey, padIndex;           // padIndex: -1 = o controle que o jogo deu ao jogador; 0 a 3 = XInput fixo
};
struct Config {
    bool enabled, twoVsTwo, mirrorAssets, padEnabled, enterFromSide, cpuSwap, cpuAssist, cpuCancel, perf;
    int  xray60;                  // 0 = original; 1 = so no Tag; 2 = qualquer modo offline
    bool tagOn;                   // modo escolhido no painel: false = Versus original
    bool nativeMenu;              // o modo vem do menu do jogo: Luta Unica ou Luta em Duplas
    bool ui, hud, menu;
    bool tagCancel;               // troca durante um golpe que acertou
    bool assists, icon, remember;   // assistencias; icone de variacao apos a troca; lembrar as duplas
    float hudGap, menuX, menuY;
    TeamCfg team[2];
    int  cancelWindow, cancelHold, comboSwaps, contactForward;
    int  padButton, assistButton, assistCooldown, cooldown, startDelay, entryTimeout, koTimeout;
};
extern Config gCfg;

void Log(const char* fmt, ...);
void OpenLog(const wchar_t* path);
void LoadConfig(const wchar_t* ini);
void LoadTeams(const wchar_t* file);      // ultimas duplas confirmadas no painel; arquivo so do mod
void SaveTeams();
bool AssistMovesFor(const char* key, char (&out)[96]);   // lista do INI para um lutador ou variacao; falso = nao informada
bool VerifyExecutable();
enum HookSet { kHooksTag, kHooksUi, kHooksMenu };
bool InstallHooks(int set);          // tudo ou nada: restaura o que ja tiver alterado se algo falhar
Obj* PhysicalPad(int side);       // controle que o jogo ligou ao jogador; nulo para a CPU
bool SwapInputDown(int side);
bool AssistInputPressed(int side);
bool SwapInputPressed(int side);   // borda de descida de tecla/botao; chamar uma vez por tick para cada jogador
