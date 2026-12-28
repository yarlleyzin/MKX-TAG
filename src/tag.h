// Controlador do Tag: prepara as reservas e executa a troca com as rotinas nativas.
#pragma once
#include "native.h"
namespace menu { void Tick(); }                              // opcao "Luta em Duplas" no menu do jogo
namespace hk {
unsigned SetupFight(unsigned arg);
void DeclareSlotFiles(void* mgr, unsigned slot, TArr* files, int a, int b, int c);
void SetupActiveTraits(Obj* ch);
void SetupHealthA(Obj* ch, void* sub);
void SetupHealthB(Obj* ch, void* sub);
void MKProcDispatch();
int  ReactionXfer(Obj* victim, Obj* attacker, void* result);
void DamageMe(Obj* victim, float raw, float damage, Obj* attacker, int type, unsigned move, int block, void* props, int last);
void FrameSkipping(unsigned on, unsigned system);
int PlayerWinsRequired(Obj* sub);
int EnemyWinsRequired(Obj* sub);
void UpdateControllers();
void Present(Obj* viewport, int vsync);
Obj* ScreenCtor(Obj* self, void* nav, int a, int b);
void ScreenDtor(Obj* self);
void MenuAccepted(const char* name);
void SetGameMode(Obj* gfg, int mode, const char* name);
void SetHeapBlockCounts(void* counts);
void GameInitPreLoad(Obj* gfg);
Obj* NextBucket(Obj* gfg, int player);
void InitFightEngine();
void UnloadSlot(void* mgr, unsigned slot);
int  CheckForWinner();
void HandleEndOfRound(int subOver, int matchOver, Obj* winner, Obj* loser, int a, int b, Obj* mission, Obj* sub);
}
