// Interface do Tag. A thread do jogo monta um Frame por tick; a de desenho copia o ultimo e o desenha.
#pragma once
#include <cstdint>
struct ID3D11Device; struct ID3D11DeviceContext; struct ID3D11Texture2D;

namespace ui {
enum State { kReady, kWait, kBlocked, kDown };           // pode trocar; intervalo; jogo nao permite agora; derrotado
enum AssistState { kAssistOff, kAssistReady, kAssistWait, kAssistActive, kAssistDown, kAssistNone };
struct TeamHud {
    bool on, entering;
    State state;
    AssistState assist; float assistWait;
    float life, wait;                                    // fracao da vida da reserva; fracao do intervalo que falta
    unsigned swaps;                                      // muda a cada troca concluida: dispara a animacao
    unsigned cancels, duos; int duoHits;                 // Tag Cancels; combos feitos pela dupla e acertos do ultimo
    wchar_t bench[32], active[32], trait[32];            // trait: variacao da reserva
};
struct FightHud { bool show; TeamHud team[2]; };
struct Row { bool on, wheel; wchar_t label[16], value[32], prev[32], next[32], count[12]; };
struct PanelView {
    bool show, open;
    int  team, rows, focus;                              // team: equipe em edicao, define a cor
    unsigned moves;                                      // muda a cada valor trocado
    int  dir;
    wchar_t title[24], tag[16], hint[96];
    Row row[5];
};
struct Frame { PanelView panel[2]; };                    // o HUD da luta nao passa por aqui: veja hud_native

// thread do jogo
void Tick();                                             // chamado depois da leitura dos controles
void ScreenOpened(); void ScreenClosed();
// ponte e estado
void Publish(const Frame& f);
Frame Latest();
bool Visible();                                          // ha algo a desenhar? evita trabalho durante a luta
void Kill(const char* where, unsigned code);             // desliga so a interface; o Tag continua
bool Dead();
// thread de desenho
struct Vtx { float x, y, u, v; uint32_t c; };
struct Glyph { short x, y, w, h, ox, oy, adv; };         // retangulo no atlas, deslocamento e avanco, em pixels
struct Font { int height, ascent; Glyph g[0x250]; };
enum { kBig, kMid, kSmall, kFonts };
struct Atlas { int size; uint8_t* px; Font font[kFonts]; };
bool BuildAtlas(Atlas& a, float scale);
int  GlyphIndex(wchar_t c);                              // -1 = sem glifo
struct Canvas { Vtx* v; int n, cap; int w, h; const Atlas* atlas; };
float ScaleFor(int w, int h);
void Paint(Canvas& c, const Frame& f, double now);       // so geometria: testavel sem placa de video
void DrawTo(ID3D11Device* d, ID3D11DeviceContext* c, ID3D11Texture2D* target, double now);
}
