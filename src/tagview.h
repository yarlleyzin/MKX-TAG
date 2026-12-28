// O que a interface pode ler e mudar no controlador do Tag (thread do jogo).
#pragma once
#include "native.h"
#include "ui.h"
struct TeamCfg;
void FightView(ui::FightHud& h);
bool VersusMenuAllowed();                                // Versus local, fora de luta
void ForgetSession();                                    // de volta ao menu: a partida Tag acabou
void ForgetLeads();                                      // nova selecao: esquece os titulares da partida anterior
void DisplayName(const char* character, wchar_t (&out)[32]);
void TraitName(const char* trait, wchar_t (&out)[32]);
void CostumeName(const char* costume, int number, wchar_t (&out)[32]);
int  ListFighters(const char** out, int cap);  // so liberados e instalados, pelo perfil do P1
int  ListCostumes(const char* fighter, const char** out, int cap);
int  ListTraits(const char* costume, const char* fighter, const char** out, int cap);
const char* FighterOf(const char* costume);              // traje principal
