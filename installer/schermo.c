// Disegno dello schermo con righe distanziate: sostituisce quello standard di libnx,
// che attacca le righe una all'altra. 80 colonne x 30 righe a 1280x720.
#include <switch.h>
#include "schermo.h"
#define LARG 16
#define ALT 16
#define PASSO (720 / RIGHE)
#define MARGINE ((PASSO - ALT) / 2)

static Framebuffer g_fb; static u16* g_px; static u32 g_stride; static bool g_ok;

static u16* pixel(void) {
    if (!g_px) { g_px = (u16*)framebufferBegin(&g_fb, &g_stride); g_stride /= sizeof(u16); }
    return g_px;
}
static bool avvia(PrintConsole* c) {
    (void)c; if (g_ok) return true;
    NWindow* w = nwindowGetDefault();
    if (R_FAILED(nwindowSetDimensions(w, 1280, 720)) || R_FAILED(framebufferCreate(&g_fb, w, 1280, 720, PIXEL_FORMAT_RGB_565, 2))) return false;
    if (R_FAILED(framebufferMakeLinear(&g_fb))) { framebufferClose(&g_fb); return false; }
    g_ok = true; return true;
}
static void mostra(PrintConsole* c) { (void)c; pixel(); framebufferEnd(&g_fb); g_px = NULL; }
static void chiudi(PrintConsole* c) { if (!g_ok) return; if (g_px) mostra(c); framebufferClose(&g_fb); g_ok = false; }

static void disegna(PrintConsole* con, int x, int y, int c) {
    // Rosso, verde, giallo e azzurro chiari: si leggono meglio sul nero.
    static const u16 colori[8] = { RGB565_FROM_RGB8(0,0,0), RGB565_FROM_RGB8(255,90,80), RGB565_FROM_RGB8(90,220,110), RGB565_FROM_RGB8(255,214,80),
        RGB565_FROM_RGB8(110,150,255), RGB565_FROM_RGB8(230,130,230), RGB565_FROM_RGB8(80,205,240), RGB565_FROM_RGB8(225,225,225) };
    if (x < 0 || x >= 80 || y < 0 || y >= RIGHE || c < 0 || c > 255) return;
    u16* p = pixel() + (u32)y * PASSO * g_stride + (u32)x * LARG; const u16* g = (const u16*)con->font.gfx + 16 * c;
    const u16 fg = colori[con->fg & 7], bg = 0;
    for (int j = 0; j < PASSO; j++, p += g_stride) {
        const u16 r = j >= MARGINE && j < MARGINE + ALT ? g[j - MARGINE] : 0;
        for (int i = 0; i < LARG; i++) p[i] = r & (0x8000 >> i) ? fg : bg;
    }
}
static void scorri(PrintConsole* c) {
    (void)c; u16* p = pixel();
    for (int y = 0; y < (RIGHE - 1) * PASSO; y++) for (int x = 0; x < 1280; x++) p[y * g_stride + x] = p[(y + PASSO) * g_stride + x];
}
static ConsoleRenderer g_disegno = { avvia, chiudi, disegna, scorri, mostra };
ConsoleRenderer* getDefaultConsoleRenderer(void) { return &g_disegno; }
