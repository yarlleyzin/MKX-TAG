#include "perf.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace perf {
static HANDLE gFile = INVALID_HANDLE_VALUE;
static volatile LONG gState, gSwaps, gAssists;               // gState: 1 = luta, 2 = Tag ativo
static Window gW; static LONGLONG gLast, gFreq; static LONG gWas = -1, gS0, gA0, gSeen; static int gNear, gRows;

void Open(const wchar_t* csv) {
    gFile = CreateFileW(csv, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    LARGE_INTEGER f; QueryPerformanceFrequency(&f); gFreq = f.QuadPart;
    static const char h[] = "hora;estado;modo;quadros;fps;media_ms;p95_ms;p99_ms;pior_ms;acima_20ms;acima_33ms;pior_apos_acao_ms;trocas;assistencias;memoria_mb;privada_mb;identificadores\r\n";
    DWORD w; if (gFile != INVALID_HANDLE_VALUE) WriteFile(gFile, h, sizeof h - 1, &w, nullptr);
}
void Tick(bool fight, bool tag, unsigned swaps, unsigned assists) {
    gSwaps = static_cast<LONG>(swaps); gAssists = static_cast<LONG>(assists); gState = (fight ? 1 : 0) | (tag ? 2 : 0);
}
// A consulta de memoria e a escrita saem da thread de desenho, para a medicao nao criar o engasgo que quer medir.
static DWORD WINAPI Write(void* p) {
    char* t = static_cast<char*>(p); PROCESS_MEMORY_COUNTERS_EX m{}; m.cb = sizeof m; DWORD h = 0, w;
    K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m), sizeof m); GetProcessHandleCount(GetCurrentProcess(), &h);
    const size_t n = strlen(t); snprintf(t + n, 320 - n, ";%.0f;%.0f;%lu\r\n", m.WorkingSetSize / 1048576.0, m.PrivateUsage / 1048576.0, h);
    WriteFile(gFile, t, static_cast<DWORD>(strlen(t)), &w, nullptr); free(t);
    return 0;
}
static void Flush() {
    const LONG s = gSwaps, a = gAssists;
    if (gW.n >= 60 && gRows < 5000) if (char* t = static_cast<char*>(malloc(320))) {
        ++gRows; SYSTEMTIME c; GetLocalTime(&c); const double avg = gW.sum / gW.n;
        snprintf(t, 320, "%02d:%02d:%02d;%s;%s;%d;%.1f;%.2f;%.2f;%.2f;%.2f;%d;%d;%.2f;%ld;%ld", c.wHour, c.wMinute, c.wSecond, gWas & 1 ? "luta" : "outro", gWas & 2 ? "tag" : "normal",
            gW.n, 1000.0 / avg, avg, gW.pct(.95), gW.pct(.99), gW.worst, gW.over20, gW.over33, gW.worstAct, s - gS0 > 0 ? s - gS0 : 0, a - gA0 > 0 ? a - gA0 : 0);
        if (!QueueUserWorkItem(Write, t, WT_EXECUTEDEFAULT)) free(t);
    }
    gW = {}; gS0 = s; gA0 = a;
}
void Frame() {
    if (gFile == INVALID_HANDLE_VALUE || !gFreq) return;
    LARGE_INTEGER q; QueryPerformanceCounter(&q); const LONGLONG was = gLast; gLast = q.QuadPart;
    const LONG st = gState, act = gSwaps + gAssists;
    if (st != gWas) { Flush(); gWas = st; gSeen = act; gNear = 0; return; }   // luta e menu nunca se misturam
    if (!was) return;
    if (act != gSeen) { gSeen = act; gNear = 30; }            // meio segundo depois de uma troca ou assistencia
    gW.add((q.QuadPart - was) * 1000.0 / gFreq, gNear > 0); if (gNear > 0) --gNear;
    if (gW.sum >= 10000.0) Flush();
}
void Reset() { if (gFile != INVALID_HANDLE_VALUE) { Sleep(150); CloseHandle(gFile); } gFile = INVALID_HANDLE_VALUE; gW = {}; gLast = 0; gWas = -1; gRows = 0; }
}
