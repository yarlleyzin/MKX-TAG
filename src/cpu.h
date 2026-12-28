// Decisoes de Tag da CPU: puras, sem ponteiros do jogo, testadas em selftest.cpp. Aqui so se decide PEDIR uma acao; o pedido
// passa pelas mesmas travas, intervalos e limites do botao de um jogador. Nada le os controles do rival nem muda dano ou vida.
#pragma once
#include "rules.h"
namespace cpu {
enum Act { kNone, kSwap, kCancel, kAssist };
struct Options { bool swap, cancel, assist; };
struct View {
    rules::Team own; float skill, gap;                      // skill 0 (muito facil) a 1 (muito dificil); gap: distancia ate o rival
    bool selfReacting, attacking, foeReacting, foeAttacking, foeAir;
    bool landed, mayCancel;                                 // o ativo acabou de acertar; e a regra do Tag Cancel permite cortar o golpe
    int  combo;                                             // acertos do combo em curso
    bool swapReady, assistReady, contact;                   // contact: a assistencia da reserva e corpo a corpo
};
struct Brain { unsigned seed; int think, swapRest, assistRest, delay, combo, recent, decay; Act plan; };

inline unsigned Roll(Brain& b, unsigned n) {                // gerador proprio: o sorteio do jogo nao e consumido
    unsigned x = b.seed ? b.seed : 0x9E3779B9u; x ^= x << 13; x ^= x >> 17; x ^= x << 5; b.seed = x; return (x >> 7) % n;
}
inline float Mix(float easy, float hard, float t) { return easy + (hard - easy) * t; }
inline bool Chance(Brain& b, float p) { return static_cast<float>(Roll(b, 1000)) < p * 1000.f; }
inline int Between(Brain& b, float lo, float hi) { const int a = static_cast<int>(lo), z = static_cast<int>(hi); return a + static_cast<int>(Roll(b, static_cast<unsigned>(z > a ? z - a + 1 : 1))); }
// Nivel nativo (AIDrone, 0 a 19). Muito facil = 2, facil = 4, medio = 7, dificil = 10, muito dificil = 15 (PRACTICE_INFO::SetDroneSetting).
inline float Skill(float level) { if (!(level >= 0.f && level < 100.f)) level = 3.f; const float t = (level - 2.f) / 13.f; return t < 0.f ? 0.f : t > 1.f ? 1.f : t; }

constexpr float kContactGap = 200.f, kShotGap = 90.f;       // corpo a corpo: 110 de alcance + 90 de avanco; projetil: nao em cima do rival
constexpr int   kMaxRecent = 3, kForget = 600;              // no maximo 3 trocas proximas; uma e esquecida a cada 10 s
inline void Swapped(Brain& b, const View& v) { b.swapRest = Between(b, Mix(600, 300, v.skill), Mix(900, 540, v.skill)); ++b.recent; }
inline void Refund(Brain& b) { if (b.recent > 0) --b.recent; b.swapRest = Between(b, 45, 90); }   // o pedido venceu sem sair: nao conta como troca
inline bool Reach(const View& v) { return v.contact ? v.gap <= kContactGap : v.gap >= kShotGap; }
// Uma chamada por tick. Os atrasos imitam tempo de reacao e os sorteios evitam repeticao.
inline Act Step(Brain& b, const View& v, const Options& o) {
    if (b.swapRest > 0) --b.swapRest;
    if (v.assistReady && b.assistRest > 0) --b.assistRest;  // descanso alem do intervalo normal da assistencia
    if (b.recent > 0 && ++b.decay >= kForget) { b.decay = 0; --b.recent; }
    const bool swapOk = v.swapReady && b.swapRest <= 0 && b.recent < kMaxRecent;
    const bool assistOk = o.assist && v.assistReady && b.assistRest <= 0 && !v.selfReacting && !v.foeAir && Reach(v);
    const float me = rules::Left(v.own.active), mate = rules::Left(v.own.partner);
    auto call = [&] { b.assistRest = Between(b, 60, Mix(600, 180, v.skill)); return kAssist; };

    if (b.plan != kNone) {                                  // resposta a um acerto, depois do tempo de reacao
        if (--b.delay > 0) return kNone;
        const Act a = b.plan; b.plan = kNone;
        if (a == kCancel && o.cancel && v.mayCancel && swapOk) { Swapped(b, v); return kCancel; }
        if (a == kAssist && v.foeReacting && assistOk) return call();
        return kNone;
    }
    if (v.combo < b.combo) b.combo = v.combo;
    if (v.landed && v.combo > b.combo) {                    // um sorteio por acerto
        b.combo = v.combo; b.delay = Between(b, Mix(12, 3, v.skill), Mix(18, 7, v.skill));
        if (assistOk && Chance(b, Mix(.05f, .45f, v.skill))) b.plan = kAssist;
        else if (o.cancel && v.mayCancel && swapOk && mate >= .2f && Chance(b, Mix(.02f, .32f, v.skill))) b.plan = kCancel;
        return kNone;
    }
    if (--b.think > 0) return kNone;
    b.think = Between(b, Mix(60, 20, v.skill), Mix(90, 35, v.skill));
    if (v.selfReacting || v.attacking) return kNone;
    // Pouca vida: sai para preservar o lutador, se o parceiro estiver melhor e houver espaco. Em estado critico aceita mais risco.
    const bool low = me > 0.f && me < Mix(.25f, .40f, v.skill) && mate > me + Mix(.30f, .15f, v.skill), critical = me > 0.f && me < .12f && mate > me + .10f;
    const bool space = v.foeReacting || (v.gap > 220.f && !v.foeAttacking);
    if (o.swap && swapOk && ((low && space) || (critical && !v.foeAttacking)) && Chance(b, Mix(.35f, .90f, v.skill))) { Swapped(b, v); return kSwap; }
    if (assistOk && !v.foeReacting && Chance(b, v.foeAttacking ? Mix(.08f, .35f, v.skill) : Mix(.04f, .14f, v.skill))) return call();
    return kNone;
}
}
