// HUD da dupla dentro da interface do proprio jogo (Scaleform). Nada e desenhado por fora.
#pragma once
#include "ui.h"
namespace hud {
void Tick();                                             // thread do jogo, uma vez por MKProcDispatch
const ui::FightHud& View();                              // o que foi lido no ultimo Tick
bool Dead();                                             // falhou: so o HUD foi desligado
}
