#include "grafica.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wunused-function"
#include "stb_truetype.h"
#pragma GCC diagnostic pop
#define W 1280
#define H 720

static Framebuffer g_fb; static u32* g_px; static u32 g_passo; static bool g_ok;
static stbtt_fontinfo g_font; static int g_su, g_giu;

static u32* pixel(void) { if (!g_px) { g_px = framebufferBegin(&g_fb, &g_passo); g_passo /= 4; } return g_px; }
// Se non e' stato disegnato niente non si ricopia lo schermo: si aspetta e basta, e la console non si scalda per nulla.
void mostra(void) { if (!g_px) { svcSleepThread(16000000); return; } framebufferEnd(&g_fb); g_px = NULL; }

bool grafica_avvia(void) {
    PlFontData f; if (R_FAILED(plInitialize(PlServiceType_User))) return false;
    if (R_FAILED(plGetSharedFontByType(&f, PlSharedFontType_Standard)) || !stbtt_InitFont(&g_font, f.address, stbtt_GetFontOffsetForIndex(f.address, 0))) { plExit(); return false; }
    int vuoto; stbtt_GetFontVMetrics(&g_font, &g_su, &g_giu, &vuoto);
    NWindow* w = nwindowGetDefault();
    if (R_FAILED(framebufferCreate(&g_fb, w, W, H, PIXEL_FORMAT_RGBA_8888, 2))) { plExit(); return false; }
    if (R_FAILED(framebufferMakeLinear(&g_fb))) { framebufferClose(&g_fb); plExit(); return false; }
    g_ok = true; return true;
}
void grafica_chiudi(void) { if (!g_ok) return; if (g_px) mostra(); framebufferClose(&g_fb); plExit(); g_ok = false; }

// --- forme -------------------------------------------------------------------
static inline void punto(int x, int y, Colore c, int a) {          // a = 0..255
    if (a <= 0 || (unsigned)x >= W || (unsigned)y >= H) return;
    u32* p = pixel() + (u32)y * g_passo + x; if (a >= 255) { *p = c; return; }
    u32 d = *p, r = 0xff000000u;
    for (int s = 0; s < 24; s += 8) { int v = d >> s & 255, n = c >> s & 255; int q = v * 255 + (n - v) * a + 128; r |= (u32)((q + (q >> 8)) >> 8) << s; }
    *p = r;
}
static inline int copri(float d) { return d <= -0.5f ? 255 : d >= 0.5f ? 0 : (int)((0.5f - d) * 255.f); }   // d = distanza dal bordo
void sfondo(Colore c) { u32* p = pixel(); for (int y = 0; y < H; y++, p += g_passo) for (int x = 0; x < W; x++) p[x] = c; }
void scurisci(void) { u32* p = pixel(); for (int y = 0; y < H; y++, p += g_passo) for (int x = 0; x < W; x++) p[x] = (p[x] >> 2 & 0x3f3f3f) | 0xff000000u; }
static float dist_rett(float px, float py, float x, float y, float w, float h, float r) {
    float qx = fabsf(px - x - w / 2) - w / 2 + r, qy = fabsf(py - y - h / 2) - h / 2 + r;
    float ax = qx > 0 ? qx : 0, ay = qy > 0 ? qy : 0, m = qx > qy ? qx : qy;
    return sqrtf(ax * ax + ay * ay) + (m < 0 ? m : 0) - r;
}
void riquadro(int x, int y, int w, int h, int r, Colore c) {
    for (int j = y; j < y + h; j++) {
        if ((unsigned)j >= H) continue;
        int a = x, b = x + w;
        if (j < y + r || j >= y + h - r) {
            for (int i = x; i < x + r; i++) { int q = copri(dist_rett(i + .5f, j + .5f, x, y, w, h, r)); punto(i, j, c, q); punto(2 * x + w - 1 - i, j, c, q); }
            a += r; b -= r;
        }
        if (a < 0) a = 0;
        if (b > W) b = W;
        for (u32 *p = pixel() + (u32)j * g_passo + a, *f = p + (b - a); a < b && p < f;) *p++ = c;
    }
}
void bordo(int x, int y, int w, int h, int r, int s, Colore c) {
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) {
        if (i >= x + r && i < x + w - r && j >= y + s + 1 && j < y + h - s - 1) { i = x + w - r - 1; continue; }
        float d = dist_rett(i + .5f, j + .5f, x, y, w, h, r); int a = copri(d) - copri(d + s); punto(i, j, c, a);
    }
}

// --- icone: linee su una griglia 24x24, 'M' = nuova linea --------------------------
typedef struct { float x0, y0, x1, y1; } Tratto;
static Tratto g_t[96]; static int g_nt;
static void linea(float a, float b, float c, float d) { if (g_nt < 96) g_t[g_nt++] = (Tratto){ a, b, c, d }; }
static void spezzata(const float* p, int n) { for (int i = 0; i + 1 < n; i++) linea(p[2 * i], p[2 * i + 1], p[2 * i + 2], p[2 * i + 3]); }
#define SPEZZATA(...) do { static const float q[] = { __VA_ARGS__ }; spezzata(q, sizeof q / 8); } while (0)
static void arco(float cx, float cy, float rx, float ry, float da, float a, int n) {     // gradi, 0 = destra, senso orario
    float px = 0, py = 0;
    for (int i = 0; i <= n; i++) {
        float g = (da + (a - da) * i / n) * 0.01745329f, x = cx + rx * cosf(g), y = cy + ry * sinf(g);
        if (i) linea(px, py, x, y);
        px = x; py = y;
    }
}
// Le forme gia' calcolate, una per icona e misura: calcolarle costa, ricopiarle no.
typedef struct { int id, l, x, y; u8* a; } Forma;
static Forma g_forme[48]; static int g_n_forme;
static void timbra(const Forma* f, int cx, int cy, Colore c) {
    int n = f->l + 4; const u8* a = f->a; for (int j = 0; j < n; j++) for (int i = 0; i < n; i++, a++) if (*a) punto(cx + f->x + i, cy + f->y + j, c, *a);
}
static void tratti(float ox, float oy, float lato, float grosso, Colore c, Forma* f) {
    float k = lato / 24.f; u8* a = f ? f->a : NULL;
    int y0 = (int)floorf(oy) - 2, x0 = (int)floorf(ox) - 2, n2 = (int)lato + 4;
    for (int j = y0; j < y0 + n2; j++) for (int i = x0; i < x0 + n2; i++) {
        float px = (i + .5f - ox) / k, py = (j + .5f - oy) / k, m = 1e9f;
        for (int n = 0; n < g_nt; n++) {
            const Tratto* t = &g_t[n]; float dx = t->x1 - t->x0, dy = t->y1 - t->y0, l = dx * dx + dy * dy;
            float u = l > 0 ? ((px - t->x0) * dx + (py - t->y0) * dy) / l : 0; u = u < 0 ? 0 : u > 1 ? 1 : u;
            float ex = px - t->x0 - u * dx, ey = py - t->y0 - u * dy, q = ex * ex + ey * ey; if (q < m) m = q;
        }
        int q = copri((sqrtf(m) - grosso / 2) * k); if (a) *a++ = q; else punto(i, j, c, q);
    }
    g_nt = 0;
}
void icona(Icona i, int cx, int cy, int lato, Colore c) {
    for (int n = 0; n < g_n_forme; n++) if (g_forme[n].id == (int)i && g_forme[n].l == lato) { timbra(&g_forme[n], cx, cy, c); return; }
    switch (i) {
        case IC_PAUSA: SPEZZATA(9, 5, 9, 19); SPEZZATA(15, 5, 15, 19); break;
        case IC_RIPRENDI: SPEZZATA(8, 5, 19, 12, 8, 19, 8, 5); break;
        case IC_BT: SPEZZATA(7, 7, 17, 17, 12, 22, 12, 2, 17, 7, 7, 17); break;
        case IC_SCARICA: SPEZZATA(12, 3, 12, 15); SPEZZATA(7, 10, 12, 15, 17, 10); SPEZZATA(4, 20, 20, 20); break;
        case IC_RIPARA: arco(12, 12, 8, 8, -10, -315, 24); SPEZZATA(20, 5, 20, 11, 14, 11); break;
        case IC_CESTINO: SPEZZATA(4, 7, 20, 7); SPEZZATA(9, 7, 9, 4, 15, 4, 15, 7); SPEZZATA(6, 7, 7, 20, 17, 20, 18, 7); break;
        case IC_LINGUA: arco(12, 12, 9, 9, 0, 360, 28); SPEZZATA(3, 12, 21, 12); arco(12, 12, 4, 9, 0, 360, 24); break;
        case IC_OK: SPEZZATA(5, 13, 9.5f, 17.5f, 19, 7); break;
        case IC_ESCI: SPEZZATA(13, 4, 5, 4, 5, 20, 13, 20); SPEZZATA(10, 12, 21, 12); SPEZZATA(17, 8, 21, 12, 17, 16); break;
        case IC_INDIETRO: SPEZZATA(15, 5, 8, 12, 15, 19); break;
        case IC_X: SPEZZATA(6, 6, 18, 18); SPEZZATA(18, 6, 6, 18); break;
        case IC_RIAVVIA: arco(12, 13, 8, 8, -55, 235, 26); SPEZZATA(12, 3, 12, 11); break;
        case IC_TEMA: arco(12, 12, 9, 9, 0, 360, 28); SPEZZATA(12, 3, 12, 21); SPEZZATA(13.8f, 4.5f, 13.8f, 19.5f); SPEZZATA(15.6f, 5, 15.6f, 19); SPEZZATA(17.4f, 6.5f, 17.4f, 17.5f); SPEZZATA(19, 8, 19, 16); break;
        case IC_RADIO: arco(12, 19, 14, 14, -138, -42, 14); arco(12, 19, 9, 9, -138, -42, 12); arco(12, 19, 4.3f, 4.3f, -138, -42, 8); break;
    }
    Forma* f = NULL; u8* a = g_n_forme < 48 ? malloc((lato + 4) * (lato + 4)) : NULL;
    if (a) { f = &g_forme[g_n_forme++]; *f = (Forma){ i, lato, (int)floorf(-lato / 2.f) - 2, (int)floorf(-lato / 2.f) - 2, a }; }
    tratti(cx - lato / 2.f, cy - lato / 2.f, lato, 2.f, c, f); if (f) timbra(f, cx, cy, c);
}
void logo(int x, int y, int l) {
    riquadro(x, y, l, l, l / 5, RGB(230, 0, 18)); icona(IC_RADIO, x + l / 2, y + l / 2 - l / 16, l * 13 / 16, RGB(255, 255, 255));
    riquadro(x + l / 2 - l / 16, y + l * 3 / 4, l / 8, l / 8, l / 16, RGB(255, 255, 255));
}

// --- testo (UTF-8) ---------------------------------------------------------------
typedef struct { u32 chiave; int w, h, x, y, avanti; u8* b; bool fatto; } Glifo;   // il disegno si prepara solo quando serve
static Glifo g_glifi[4096]; static int g_n_glifi;
static int leggi_utf8(const char** p) {
    const u8* s = (const u8*)*p; int c = *s, n = c < 0x80 ? 0 : (c & 0xe0) == 0xc0 ? 1 : (c & 0xf0) == 0xe0 ? 2 : (c & 0xf8) == 0xf0 ? 3 : 0;
    if (!c) return 0;
    if (n) c &= 0x3f >> n;
    s++; while (n-- && (*s & 0xc0) == 0x80) c = c << 6 | (*s++ & 0x3f);
    *p = (const char*)s; return c;
}
static float scala(int alt) { return (float)alt / (g_su - g_giu); }
static Glifo* glifo(int c, int alt) {
    if (g_n_glifi > 3000) { for (int n = 0; n < 4096; n++) free(g_glifi[n].b); memset(g_glifi, 0, sizeof g_glifi); g_n_glifi = 0; }
    u32 k = (u32)alt << 21 | (u32)c, i = (k * 2654435761u) >> 20;
    for (int n = 0; n < 4096; n++, i = (i + 1) & 4095) {
        Glifo* g = &g_glifi[i];
        if (g->chiave == k) return g;
        if (!g->chiave) {
            float s = scala(alt); int a, l; g->chiave = k; g_n_glifi++; stbtt_GetCodepointHMetrics(&g_font, c, &a, &l); g->avanti = (int)(a * s * 64.f); return g;
        }
    }
    return NULL;
}
static int misura(const char* t, const char* fine, int alt, bool grosso) {
    int x = 0; while (t < fine && *t) { Glifo* g = glifo(leggi_utf8(&t), alt); if (g) x += g->avanti + (grosso ? 48 : 0); }
    return (x + 63) >> 6;
}
int larghezza(const char* t, int alt, bool grosso) { return misura(t, t + strlen(t), alt, grosso); }
static void scrivi(int x0, int y, int alt, Colore c, bool grosso, const char* t, const char* fine) {
    int x = x0 << 6, base = y + (int)(g_su * scala(alt) + .5f); const float s = scala(alt);
    while (t < fine && *t) {
        int k = leggi_utf8(&t); Glifo* g = glifo(k, alt); if (!g) continue;
        if (!g->fatto) { g->fatto = true; g->b = stbtt_GetCodepointBitmap(&g_font, s, s, k, &g->w, &g->h, &g->x, &g->y); }
        if (g->b) for (int j = 0; j < g->h; j++) {
            const u8* r = g->b + j * g->w; int px = (x >> 6) + g->x, py = base + g->y + j, prima = 0;
            // Il carattere di sistema ha un solo peso: il grassetto si ottiene allargando di un punto.
            for (int i = 0; i < g->w + grosso; i++) { int q = i < g->w ? r[i] : 0, a = grosso ? q + prima : q; prima = q; if (a) punto(px + i, py, c, a > 255 ? 255 : a); }
        }
        x += g->avanti + (grosso ? 48 : 0);
    }
}
void riga(int x, int y, int alt, Colore c, bool grosso, const char* t) { scrivi(x, y, alt, c, grosso, t, t + strlen(t)); }
int riga_adatta(int x, int y, int w, int alt, int minimo, Colore c, bool grosso, const char* t, int dove) {
    int a = alt; while (a > minimo && larghezza(t, a, grosso) > w) a--;
    int l = larghezza(t, a, grosso); riga(x + (dove == 1 ? (w - l) / 2 : dove == 2 ? w - l : 0), y + (alt - a) * 3 / 4, a, c, grosso, t); return a;
}
int blocco(int x, int y, int w, int h, int alt, int minimo, Colore c, bool grosso, const char* t, bool disegna) {
    for (int a = alt;; a--) {
        int passo = a + a / 5, righe = 0; bool sta = true;
        for (int giro = 0; giro < 2; giro++) {
            const char* p = t; righe = 0;
            while (*p) {
                const char *f = p, *spazio = NULL; bool capo = false;
                while (*f) {
                    const char* q = f; while (*q && *q != ' ' && *q != '\n') q++;
                    if (misura(p, q, a, grosso) > w) { if (!spazio) { sta = false; spazio = q; } f = spazio; capo = true; break; }
                    spazio = q; f = q; if (*q == '\n' || !*q) { capo = true; break; }
                    f++;
                }
                (void)capo; if (giro) scrivi(x, y + righe * passo, a, c, grosso, p, f);
                righe++; p = f; if (*p) p++;
            }
            if (!giro && ((!sta || righe * passo > h) && a > minimo)) break;
            if (!giro && !disegna) return righe * passo;
            if (giro) return righe * passo;
        }
    }
}
