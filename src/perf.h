// Diagnostico leve de quadros e memoria. Mede o intervalo entre quadros apresentados e grava uma linha a cada 10 s.
#pragma once
namespace perf {
struct Window {                                              // conta pura: testavel sem jogo
    int n = 0, over20 = 0, over33 = 0, bin[400] = {}; double sum = 0, worst = 0, worstAct = 0;
    void add(double ms, bool act) {
        ++n; sum += ms; over20 += ms > 20.0; over33 += ms > 33.4; if (ms > worst) worst = ms; if (act && ms > worstAct) worstAct = ms;
        const int i = static_cast<int>(ms * 4); ++bin[i < 0 ? 0 : i > 399 ? 399 : i];
    }
    double pct(double p) const { const double want = n * p; int k = 0; for (int i = 0; i < 400; ++i) if ((k += bin[i]) >= want) return i == 399 ? worst : (i + 1) / 4.0; return worst; }
};
void Open(const wchar_t* csv);
void Tick(bool fight, bool tag, unsigned swaps, unsigned assists);   // thread do jogo: situacao atual
void Frame();                                                        // thread de desenho: um quadro apresentado
void Reset();                                                        // so para testes
}
