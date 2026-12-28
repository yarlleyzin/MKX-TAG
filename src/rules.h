// Regras de equipe puras: sem ponteiros do jogo e sem lado fixo, testadas em selftest.cpp.
// Cada equipe tem 1 ou 2 membros, entao o mesmo codigo serve para 2 contra 1 e 2 contra 2.
#pragma once
#include <initializer_list>
namespace rules {
// O jogo trata vida <= 0.0001 como morte. kKoLife e o valor em que a trava nativa segura o membro abatido
// enquanto o parceiro vive: acima de zero (nao aciona morte, Brutality nem fim de round), porem derrotado.
constexpr float kDeadLine = 1e-4f, kKoLife = 3e-8f, kTie = 1e-5f;
// Um golpe de quem esta no banco nao derruba o ultimo adversario de pe: a vida para neste valor e a decisao do round
// (e o Finish Him) fica com o lutador principal, que pode finalizar a qualquer momento. Acima de kDeadLine, senao contaria como derrotado.
constexpr float kAssistFloor = 0.005f;
inline float AssistFloor(float life) { return life < kAssistFloor ? life : kAssistFloor; }
enum Winner { kNobody = 0, kSide1 = 1, kSide2 = 2, kTieGame = 3 };             // mesmos valores de CheckForWinner

struct Member { bool present; float life, max; bool down; };
struct Team { Member active, partner; };

inline bool Standing(const Member& m) { return m.present && !m.down && m.life > kDeadLine; }
inline bool Defeated(const Team& t) { return !Standing(t.active) && !Standing(t.partner); }
inline bool NeedsSubstitute(const Team& t) { return t.active.present && !Standing(t.active) && Standing(t.partner); }
// Um membro so pode morrer de verdade quando for o ultimo de pe.
inline bool HoldDeath(const Member& partner) { return Standing(partner); }

// Vida restante da equipe em relacao a capacidade total; membros abatidos contam zero.
inline float Share(const Team& t) {
    float life = 0.f, max = 0.f;
    for (const Member* m : { &t.active, &t.partner }) {
        if (!m->present || !(m->max > 0.f)) continue;
        max += m->max;
        if (Standing(*m)) life += m->life < m->max ? m->life : m->max;
    }
    return max > 0.f ? life / max : 0.f;
}
// Troca durante um golpe proprio (Tag Cancel): so com acerto real e recente do mesmo lutador, rival ainda reagindo e
// dentro do limite de trocas do combo. Sem isso o pedido espera o golpe terminar.
enum Gate { kFree = 0, kCancel = 1, kWaitAttack = 2, kWaitCombo = 3 };
struct Offense { bool attacking, landed, reacting; int sinceHit, comboHits, comboSwaps; };
inline Gate SwapGate(const Offense& o, bool enabled, int window, int max) {
    if (o.reacting && o.comboHits > 0 && o.comboSwaps >= max) return kWaitCombo;
    if (!o.attacking) return kFree;
    return enabled && o.landed && o.reacting && o.comboHits > 0 && o.sinceHit <= window ? kCancel : kWaitAttack;
}
inline float Left(const Member& m) { return Standing(m) && m.max > 0.f ? m.life / m.max : 0.f; }
inline Winner ByKnockout(const Team& a, const Team& b) {
    const bool x = Defeated(a), y = Defeated(b);
    return x && y ? kTieGame : x ? kSide2 : y ? kSide1 : kNobody;
}
inline Winner ByTime(const Team& a, const Team& b) {
    const float d = Share(a) - Share(b);
    return d > kTie ? kSide1 : d < -kTie ? kSide2 : kTieGame;
}
}
