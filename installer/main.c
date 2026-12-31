// Installatore di Always Online: installa o toglie il modulo dalla SD e propone il riavvio.
// Se la console ha un PIN del controllo parentale, chi installa sceglie se richiederlo per disinstallare.
#include <switch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "installa.h"
#include "lingue.h"
#include "grafica.h"
#include "aggiorna.h"
#include "novita.h"
#include <time.h>

static bool in_esecuzione(void) {
    u64 pid = 0; Result rc = pmdmntInitialize(); if (R_FAILED(rc)) return false;
    rc = pmdmntGetProcessId(&pid, 0x4200000000A1F0FFul); pmdmntExit(); return R_SUCCEEDED(rc);
}
static Result riavvia(void) {
    Result rc = spsmInitialize();
    if (R_SUCCEEDED(rc)) { rc = spsmShutdown(true); spsmExit(); }
    if (R_FAILED(rc)) { rc = bpcInitialize(); if (R_SUCCEEDED(rc)) { rc = bpcRebootSystem(); bpcExit(); } }
    return rc;
}

// Quante cifre ha il PIN (0 = nessun PIN). La sessione va chiusa prima di aprire la schermata del PIN.
Result __attribute__((noinline)) lunghezza_pin(u32* out) {
    Result rc = pctlInitialize(); if (R_FAILED(rc)) return rc;
    rc = serviceDispatchOut(pctlGetServiceSession_Service(), 1206, *out); pctlExit(); return rc;
}
typedef enum { PIN_OK, PIN_ANNULLATO, PIN_ERRORE } EsitoPin;
static EsitoPin chiedi_pin(Result* codice) {
    u32 lunghezza = 0; Result rc = lunghezza_pin(&lunghezza);
    *codice = rc;
    if (R_FAILED(rc)) return PIN_ERRORE;          // nel dubbio non si disinstalla
    if (!lunghezza) return PIN_OK;                // la console non ha un PIN
    rc = pctlauthShowForConfiguration(); *codice = rc;
    return R_SUCCEEDED(rc) ? PIN_OK : PIN_ANNULLATO;
}

// --- lingua ---------------------------------------------------------------
static int g_lingua = L_EN;
#define T(k) k_testi[g_lingua][T_##k]
int __attribute__((noinline)) lingua_console(void) {
    u64 codice = 0; SetLanguage l = SetLanguage_ENUS; Result rc = setInitialize();
    if (R_SUCCEEDED(rc)) { rc = setGetSystemLanguage(&codice); if (R_SUCCEEDED(rc)) rc = setMakeLanguage(codice, &l); setExit(); }
    return R_SUCCEEDED(rc) ? (int)l : SetLanguage_ENUS;
}
static void scegli_lingua(void) {
    char c[8];
    if (leggi_riga(FILE_LINGUA, "", c, sizeof c) || leggi_riga(VECCHIA_CONF "/lingua.txt", "", c, sizeof c)) for (int i = 0; i < N_LINGUE; i++) if (!strcmp(c, k_codici[i])) { g_lingua = i; return; }
    switch (lingua_console()) {
        case SetLanguage_IT: g_lingua = L_IT; break;
        case SetLanguage_FR: case SetLanguage_FRCA: g_lingua = L_FR; break;
        case SetLanguage_DE: g_lingua = L_DE; break;
        case SetLanguage_ES: case SetLanguage_ES419: g_lingua = L_ES; break;
        case SetLanguage_PT: case SetLanguage_PTBR: g_lingua = L_PT; break;
        case SetLanguage_NL: g_lingua = L_NL; break;
        default: g_lingua = L_EN;
    }
}

// Messaggio d'errore con il dettaglio al posto di @. Si tiene il codice, non il testo, cosi' cambia con la lingua.
typedef struct { int testo; char dettaglio[96]; } Avviso;     // testo -1 = nessun errore
static void avviso_rc(Avviso* a, int testo, Result rc) { a->testo = testo; snprintf(a->dettaglio, sizeof a->dettaglio, "0x%X", rc); }
static void avviso_file(Avviso* a, Errore e) {
    static const int t[] = { -1, T_E_AMS, T_E_CREA, T_E_SCRIVI, T_E_CANCELLA, T_E_PROTEGGI, T_E_BT_SPENTO };
    a->testo = t[e.codice]; snprintf(a->dettaglio, sizeof a->dettaglio, "%s", e.percorso ? e.percorso : "");
}

// --- pulsanti -----------------------------------------------------------------
// Ogni pulsante vale il suo tasto: toccarlo, sceglierlo con le frecce e A, o premere il tasto fa la stessa cosa.
#define K_A HidNpadButton_A
#define K_B HidNpadButton_B
#define K_X HidNpadButton_X
#define K_Y HidNpadButton_Y
#define K_L HidNpadButton_L
#define K_R HidNpadButton_R
#define K_ZR HidNpadButton_ZR
#define K_PIU HidNpadButton_Plus
#define K_MENO HidNpadButton_Minus
#define K_ZL HidNpadButton_ZL
#define K_TEMA(i) (1ull << (40 + (i)))           // solo da toccare o scegliere: nessun tasto fisico
#define K_TINTA(i) (1ull << (44 + (i)))
typedef struct { int x, y, w, h; u64 k; } Pulsante;
Pulsante g_pul[16]; int g_npul;                  // quelli sullo schermo adesso
static u64 g_fuoco, g_premuto; static bool g_registra = true;

// --- aspetto ------------------------------------------------------------------
typedef struct { Colore fondo, carta, tasto, grigio, linea, testo, tenue, spento, verde, giallo, rosso, sigla, verde_f, giallo_f, rosso_f, verde_t, rosso_t; } Tema;
static const Tema k_temi[2] = {
    { RGB(238, 241, 245), RGB(255, 255, 255), RGB(221, 227, 236), RGB(208, 215, 226), RGB(216, 221, 230), RGB(24, 29, 38), RGB(74, 84, 101), RGB(94, 104, 122),
      RGB(8, 104, 62), RGB(134, 76, 0), RGB(176, 28, 36), RGB(140, 150, 168), RGB(208, 238, 222), RGB(253, 231, 192), RGB(252, 222, 222), RGB(4, 72, 42), RGB(120, 14, 22) },
    { RGB(22, 25, 31), RGB(31, 36, 45), RGB(41, 47, 59), RGB(57, 65, 79), RGB(48, 54, 66), RGB(241, 243, 246), RGB(176, 184, 198), RGB(144, 154, 170),
      RGB(86, 219, 160), RGB(255, 210, 122), RGB(255, 157, 157), RGB(98, 110, 130), RGB(26, 72, 56), RGB(84, 66, 28), RGB(92, 32, 38), RGB(220, 255, 238), RGB(255, 222, 222) },
};
// Tinte provate: la scritta bianca sul pulsante e le icone si leggono sempre (contrasto almeno 4:1).
typedef struct { const char* nome; Colore piena, chiara; } Tinta;
#define N_TINTE 8
static const Tinta k_tinte[N_TINTE] = {
    { "blue", RGB(11, 111, 168), RGB(110, 200, 255) }, { "teal", RGB(0, 121, 120), RGB(84, 214, 208) }, { "green", RGB(30, 122, 60), RGB(120, 218, 140) }, { "orange", RGB(176, 82, 0), RGB(255, 178, 102) },
    { "red", RGB(200, 16, 34), RGB(255, 146, 146) }, { "pink", RGB(190, 36, 112), RGB(255, 150, 200) }, { "purple", RGB(112, 72, 190), RGB(196, 170, 255) }, { "graphite", RGB(84, 94, 112), RGB(200, 208, 220) },
};
enum { TEMA_CHIARO, TEMA_SCURO, TEMA_AUTO };
static const char* const k_nomi_temi[] = { "light", "dark", "auto" };
static int g_scelta = TEMA_AUTO, g_console = TEMA_SCURO, g_tinta = 0;
static bool chiaro(void) { return (g_scelta == TEMA_AUTO ? g_console : g_scelta) == TEMA_CHIARO; }
#define TM (&k_temi[chiaro() ? 0 : 1])
#define C_BIANCO RGB(255, 255, 255)
#define C_FONDO TM->fondo
#define C_CARTA TM->carta
#define C_TASTO TM->tasto
#define C_GRIGIO TM->grigio
#define C_LINEA TM->linea
#define C_TESTO TM->testo
#define C_TENUE TM->tenue
#define C_VERDE TM->verde
#define C_GIALLO TM->giallo
#define C_ROSSO TM->rosso
#define C_PIENO k_tinte[g_tinta].piena
#define C_TINTA (chiaro() ? k_tinte[g_tinta].piena : k_tinte[g_tinta].chiara)
#define C_PERICOLO RGB(168, 36, 46)
int __attribute__((noinline)) tema_console(void) {
    ColorSetId c = ColorSetId_Dark; if (R_FAILED(setsysInitialize())) return TEMA_SCURO;
    Result rc = setsysGetColorSetId(&c); setsysExit(); return R_SUCCEEDED(rc) && c == ColorSetId_Light ? TEMA_CHIARO : TEMA_SCURO;
}
static void scegli_tema(void) {
    char c[32]; g_console = tema_console(); if (!leggi_riga(FILE_TEMA, "", c, sizeof c)) return;
    char* t = strchr(c, ' '); if (t) *t++ = 0;
    for (int i = 0; i < 3; i++) if (!strcmp(c, k_nomi_temi[i])) g_scelta = i;
    for (int i = 0; t && i < N_TINTE; i++) if (!strcmp(t, k_tinte[i].nome)) g_tinta = i;
}
static bool salva_tema(void) { char c[32]; snprintf(c, sizeof c, "%s %s", k_nomi_temi[g_scelta], k_tinte[g_tinta].nome); return tema_salva(c); }
static bool colorato(Colore c) { return c == C_PIENO || c == C_PERICOLO; }     // sopra ci va la scritta bianca

static const char* nome_tasto(u64 k) {
    return k == K_L ? "L" : k == K_R ? "R" : k == K_ZR ? "ZR" : k == K_X ? "X" : k == K_Y ? "Y" : k == K_B ? "B" : k == K_PIU ? "+" : k == K_MENO ? "-" : k == K_ZL ? "ZL" : NULL;
}
static Colore premuto(Colore c) { const Colore d = RGB(18, 18, 18) - 0xff000000u; return chiaro() && !colorato(c) ? c - d : c + d; }
// Fondo, contorno di scelta e sigla del tasto. Restituisce lo spazio occupato dalla sigla.
static int base_pulsante(int x, int y, int w, int h, u64 k, Colore c) {
    bool vivo = g_registra;
    if (vivo && g_npul < 16) g_pul[g_npul++] = (Pulsante){ x, y, w, h, k };
    riquadro(x, y, w, h, 20, vivo && g_premuto == k ? premuto(c) : c);
    if (vivo && g_fuoco == k) bordo(x - 7, y - 7, w + 14, h + 14, 26, 4, C_TINTA);
    const char* t = nome_tasto(k); if (!t) return 0;
    int l = larghezza(t, 18, false) + 18; if (l < 30) l = 30;
    bordo(x + w - 12 - l, y + 11, l, 26, 8, 2, colorato(c) ? RGB(255, 226, 226) & (c == C_PERICOLO ? ~0u : k_tinte[g_tinta].chiara) : TM->sigla);
    riga_adatta(x + w - 12 - l, y + 15, l, 18, 12, colorato(c) ? C_BIANCO : C_TENUE, false, t, 1);
    return l + 20;
}
// Pulsante grande con icona, nome e spiegazione.
static void tessera(int x, int y, int w, int h, u64 k, Icona ic, const char* nome, const char* info, bool primo, bool pericolo) {
    int sigla = base_pulsante(x, y, w, h, k, primo ? C_PIENO : C_TASTO), tx = x + 88, tw = w - 88 - 20;
    icona(ic, x + 46, y + h / 2, 44, primo ? C_BIANCO : pericolo ? C_ROSSO : C_TINTA);
    int hn = 28, hi = info ? blocco(tx, 0, tw, h < 130 ? 24 : 48, 20, 13, C_TENUE, false, info, false) : 0;
    int ty = y + (h - hn - (hi ? hi + 6 : 0)) / 2 + 1;
    riga_adatta(tx, ty, ty < y + 40 ? tw - sigla + 8 : tw, hn, 17, primo ? C_BIANCO : C_TESTO, true, nome, 0);
    if (info) blocco(tx, ty + hn + 6, tw, h < 130 ? 24 : 48, 20, 13, primo ? RGB(244, 247, 250) : C_TENUE, false, info, true);
}
static void pulsante(int x, int y, int w, int h, u64 k, const char* nome, Colore c) {
    int sigla = base_pulsante(x, y, w, h, k, c), m = sigla > 16 ? sigla : 16;
    int b = blocco(0, 0, w - 2 * m, h - 16, 24, 14, colorato(c) ? C_BIANCO : C_TESTO, true, nome, false);
    if (b <= 30) riga_adatta(x + m, y + (h - 24) / 2 - 1, w - 2 * m, 24, 14, colorato(c) ? C_BIANCO : C_TESTO, true, nome, 1);
    else blocco(x + 24, y + (h - b) / 2, w - 2 * m, h - 16, 24, 14, colorato(c) ? C_BIANCO : C_TESTO, true, nome, true);
}

// --- schermate ----------------------------------------------------------------
typedef enum { NORMALE, SCELTA, INSTALLATO, CONFERMA, TOLTO, BT, PAUSA_Q, AGG, ASPETTO, AVVISO_AGG } Fase;
// Stato letto dalla scheda SD: si rilegge solo dopo un'azione, non a ogni ridisegno (il confronto dei file e' lento).
static struct { bool letto, attivo, pausa, protetto, agente, menu, volte_c_e; int volte; StatoModulo modulo, bt; } g_stato;
static void stato_leggi(void) {
    char v[96]; if (g_stato.letto) return;
    g_stato.letto = true; g_stato.modulo = modulo_stato(); g_stato.bt = bt_stato(); g_stato.attivo = in_esecuzione(); g_stato.pausa = modulo_in_pausa();
    g_stato.protetto = modulo_protetto(); g_stato.agente = esiste(DIR_AGENTE "/exefs.nsp"); g_stato.menu = bt_menu_presente();
    g_stato.volte_c_e = g_stato.attivo && (leggi_riga(FILE_STATO, "Airplane mode undone: ", v, sizeof v) || leggi_riga(VECCHIA_CONF "/stato.txt", "Modalita aereo annullata: ", v, sizeof v));
    g_stato.volte = g_stato.volte_c_e ? atoi(v) : 0;
}
static Elenco g_elenco; static EsitoAgg g_agg = AGG_OK; static Result g_agg_rc = 0;
static char g_nro[200] = "/switch/Always-Online.nro";

static void testata(const char* titolo, bool versione, bool aspetto) {
    sfondo(C_FONDO); logo(40, 16, 56);
    riga(114, 28, 32, C_TESTO, true, titolo);
    if (versione) riga(114 + larghezza(titolo, 32, true) + 18, 35, 23, TM->spento, false, VERSIONE);
    riquadro(0, 88, 1280, 1, 0, C_LINEA);
    int l = larghezza(k_nomi[g_lingua], 22, false) + 128;
    base_pulsante(1240 - l, 16, l, 56, K_MENO, C_CARTA);
    icona(IC_LINGUA, 1240 - l + 34, 44, 28, C_TENUE); riga(1240 - l + 60, 33, 22, C_TESTO, false, k_nomi[g_lingua]);
    if (!aspetto) return;
    int m = larghezza(T(ASPETTO), 22, false) + 134, x = 1240 - l - 20 - m;
    base_pulsante(x, 16, m, 56, K_ZL, C_CARTA);
    icona(IC_TEMA, x + 34, 44, 28, C_TINTA); riga(x + 60, 33, 22, C_TESTO, false, T(ASPETTO));
}
// In basso: l'errore, l'esito dell'ultima azione o come si usa.
static void piede(const Avviso* a, const char* bene) {
    if (a->testo >= 0) {
        char m[320]; const char* t = k_testi[g_lingua][a->testo]; const char* p = strchr(t, '@');
        if (p) snprintf(m, sizeof m, "%s %.*s%s%s", T(ERRORE), (int)(p - t), t, a->dettaglio, p + 1); else snprintf(m, sizeof m, "%s %s", T(ERRORE), t);
        riquadro(40, 656, 1200, 48, 14, TM->rosso_f); riga_adatta(62, 669, 1156, 22, 13, TM->rosso_t, false, m, 0);
    } else if (bene) { riquadro(40, 656, 1200, 48, 14, TM->verde_f); icona(IC_OK, 72, 680, 28, C_VERDE); riga_adatta(98, 669, 1120, 22, 13, TM->verde_t, false, bene, 0); }
    else riga_adatta(40, 670, 1200, 20, 13, TM->spento, false, T(GUIDA), 0);
}
static void voce(int x, int y, int w, const char* nome, const char* valore, Colore c) {
    riquadro(x, y, w, 1, 0, C_LINEA);
    int a = 22; while (a > 13 && larghezza(nome, a, false) + larghezza(valore, a, false) + 16 > w) a--;
    riga(x, y + 24 - a / 2, a, C_TENUE, false, nome); riga(x + w - larghezza(valore, a, false), y + 24 - a / 2, a, c, false, valore);
}
static Colore colore_bt(StatoModulo b) { return b == MODULO_OK ? C_VERDE : b == MODULO_DIVERSO ? C_GIALLO : C_TENUE; }
static const char* testo_bt(StatoModulo b) { return b == MODULO_OK ? T(INSTALLATO) : b == MODULO_DIVERSO ? T(BT_VECCHIO) : T(BT_ASSENTE); }

static void principale(const Avviso* a) {
    stato_leggi(); StatoModulo s = g_stato.modulo, b = g_stato.bt; bool attivo = g_stato.attivo, pausa = g_stato.pausa, c_e = s != MODULO_ASSENTE;
    bool riavvio = s == MODULO_OK && !attivo;
    testata("Always Online", true, true);
    // stato
    riquadro(40, 116, 456, 520, 22, C_CARTA);
    bool bene = c_e && attivo && !pausa; Colore c1 = bene ? C_VERDE : c_e ? C_GIALLO : C_TENUE;
    riquadro(68, 144, 72, 72, 36, bene ? TM->verde_f : c_e ? TM->giallo_f : C_GRIGIO);
    icona(bene ? IC_OK : !c_e ? IC_X : pausa ? IC_PAUSA : IC_RIAVVIA, 104, 180, 42, c1);
    riga_adatta(158, 146, 312, 33, 20, C_TESTO, true, !c_e ? T(ST_ASSENTE) : pausa ? T(ST_PAUSA) : attivo ? T(ST_ATTIVO) : T(ST_FERMO), 0);
    blocco(158, 184, 312, 48, 20, 13, C_TENUE, false, !c_e ? (attivo ? T(TOLTO_ATTIVO) : T(ST_ASSENTE2)) : pausa ? T(ST_PAUSA2) : attivo ? T(ST_ATTIVO2) : T(FATTO2), true);
    int y = 244;
    voce(68, y, 400, T(S_SD), s == MODULO_OK ? T(INSTALLATO) : s == MODULO_ASSENTE ? T(ASSENTE) : s == MODULO_INCOMPLETO ? T(INCOMPLETO) : T(DIVERSO), s == MODULO_OK ? C_VERDE : s == MODULO_ASSENTE ? C_TESTO : C_GIALLO); y += 48;
    if (g_stato.volte_c_e) { char n[16]; snprintf(n, sizeof n, "%d", g_stato.volte); voce(68, y, 400, T(S_VOLTE), n, C_TESTO); y += 48; }
    if (c_e) { voce(68, y, 400, T(S_RIMOZIONE), g_stato.protetto ? T(PROTETTA) : T(LIBERA), C_TESTO); y += 48; }
    voce(68, y, 400, "BT Switch", testo_bt(b), colore_bt(b)); y += 48;
    char nota[640]; nota[0] = 0;
    if (c_e && !pausa) snprintf(nota, sizeof nota, "%s", T(AEREO));
    if (!g_stato.agente) { size_t n = strlen(nota); snprintf(nota + n, sizeof nota - n, "%s%s %s %s", n ? "\n" : "", T(AGENTE1), T(AGENTE2), T(AGENTE3)); }
    if (nota[0]) { int h = blocco(68, 0, 400, 616 - y, 20, 12, C_GIALLO, false, nota, false); blocco(68, 618 - h, 400, 616 - y, 20, 12, C_GIALLO, false, nota, true); }
    // pulsanti
    struct { u64 k; Icona i; const char *n, *d; bool p, x; } t[8]; int n = 0;
    #define TESS(...) t[n++] = (__typeof__(t[0])){ __VA_ARGS__ }
    const char* inst = s == MODULO_OK ? T(REINSTALLA) : s == MODULO_DIVERSO ? T(AGGIORNA) : T(INSTALLA);
    const char* desc = s == MODULO_OK ? T(D_REINST) : s == MODULO_DIVERSO ? T(D_AGGMOD) : T(D_INST);
    if (s != MODULO_OK) TESS(K_A, IC_SCARICA, inst, desc, true, false);
    if (riavvio) TESS(K_Y, IC_RIAVVIA, T(N_RIAVVIA), T(D_RIAVVIA), true, false);
    if (pausa) TESS(K_L, IC_RIPRENDI, T(RIPRENDI), T(D_RIPRENDI), s == MODULO_OK && !riavvio, false);
    else if (c_e) TESS(K_L, IC_PAUSA, T(N_PAUSA), T(D_PAUSA), s == MODULO_OK && !riavvio, false);
    TESS(K_ZR, IC_SCARICA, T(AGG_APRI), T(D_AGG), false, false);
    TESS(K_R, IC_BT, "BT Switch", T(D_BT), false, false);
    if (s == MODULO_OK) TESS(K_A, IC_RIPARA, inst, desc, false, false);
    if (c_e) TESS(K_X, IC_CESTINO, T(DISINSTALLA), T(D_TOGLI), false, true);
    TESS(K_PIU, IC_ESCI, T(ESCI), T(D_ESCI), false, false);
    if (g_registra && !g_fuoco) g_fuoco = t[0].k;
    int alte = (n + 1) / 2, h = alte > 3 ? 112 : 157, passo = h + 24;
    for (int i = 0; i < n; i++) tessera(524 + (i & 1) * 370, 116 + i / 2 * passo, 346, h, t[i].k, t[i].i, t[i].n, t[i].d, t[i].p, t[i].x);
    piede(a, NULL);
}

// Finestra sopra la schermata principale. I pulsanti stanno affiancati, o uno sotto l'altro se i testi sono lunghi.
typedef struct { u64 k; const char* t; Colore c; } Scelta;
static void finestra(const char* titolo, Colore c, const char* testo, const Scelta* s, int n, bool colonna, u64 fuoco, const Avviso* a) {
    g_registra = false; principale(&(Avviso){ -1, "" }); g_registra = true; g_npul = 0; scurisci();
    if (!g_fuoco) g_fuoco = fuoco;
    const int w = 800, x = 240; int ht = blocco(0, 0, w - 80, 120, 34, 22, c, true, titolo, false), hb = testo ? blocco(0, 0, w - 80, 170, 24, 16, C_TENUE, false, testo, false) : 0;
    int hs = colonna ? n * 76 + (n - 1) * 20 : 88, h = 40 + ht + (hb ? 14 + hb : 0) + 32 + hs + 40, y = (720 - h) / 2;
    riquadro(x, y, w, h, 26, C_CARTA); blocco(x + 40, y + 40, w - 80, 120, 34, 22, c, true, titolo, true);
    if (testo) blocco(x + 40, y + 54 + ht, w - 80, 170, 24, 16, C_TENUE, false, testo, true);
    int ys = y + h - 40 - hs, ws = (w - 80 - (n - 1) * 24) / n;
    for (int i = 0; i < n; i++) if (colonna) pulsante(x + 40, ys + i * 96, w - 80, 76, s[i].k, s[i].t, s[i].c); else pulsante(x + 40 + i * (ws + 24), ys, ws, 88, s[i].k, s[i].t, s[i].c);
    if (a->testo >= 0) piede(a, NULL);
}
static void attesa(const char* t, int per_cento) {
    scurisci(); riquadro(320, 270, 640, 180, 26, C_CARTA); riga_adatta(350, 318, 580, 28, 16, C_TESTO, true, t, 1);
    if (per_cento >= 0) { riquadro(370, 384, 540, 14, 7, C_GRIGIO); int w = 540 * per_cento / 100; if (w >= 14) riquadro(370, 384, w, 14, 7, C_TINTA); }
    mostra();
}

// Pagine con il testo a sinistra e i pulsanti a destra.
static void colonna_pulsanti(const Scelta* s, const Icona* ic, int n) {
    for (int i = 0; i < n; i++) tessera(868, 116 + i * 124, 372, 104, s[i].k, ic[i], s[i].t, NULL, s[i].c == C_PIENO, ic[i] == IC_CESTINO);
}
static void pagina_bt(int esito, const Avviso* a) {
    stato_leggi(); StatoModulo b = g_stato.bt; char p[1400]; int y = 144;
    testata("BT Switch", false, false); riquadro(40, 116, 800, 520, 22, C_CARTA);
    voce(68, y, 744, T(S_BT_SD), testo_bt(b), colore_bt(b)); y += 62; riquadro(68, y - 12, 744, 1, 0, C_LINEA);
    char g[420] = ""; if (!g_stato.menu) snprintf(g, sizeof g, "%s", T(BT_MENU));
    if (g_stato.modulo == MODULO_DIVERSO) { size_t n = strlen(g); snprintf(g + n, sizeof g - n, "%s%s", n ? "\n" : "", T(BT_PRIMA)); }
    int hg = g[0] ? blocco(68, 0, 744, 80, 21, 13, C_GIALLO, false, g, false) : 0;
    snprintf(p, sizeof p, "%s %s\n \n%s %s\n \n%s\n \n%s", T(BT_1), T(BT_2), T(BT_3), T(BT_4), T(BT_5), T(BT_6));
    blocco(68, y, 744, 610 - y - (hg ? hg + 12 : 0), 23, 13, C_TESTO, false, p, true);
    if (hg) blocco(68, 614 - hg, 744, 80, 21, 13, C_GIALLO, false, g, true);
    Scelta s[4]; Icona ic[4]; int n = 0;
    if (b != MODULO_OK) { s[n] = (Scelta){ K_A, b == MODULO_DIVERSO ? T(AGGIORNA) : T(INSTALLA), C_PIENO }; ic[n++] = IC_SCARICA; }
    if (b != MODULO_ASSENTE) { s[n] = (Scelta){ K_X, T(DISINSTALLA), C_TASTO }; ic[n++] = IC_CESTINO; }
    s[n] = (Scelta){ K_B, T(INDIETRO), C_TASTO }; ic[n++] = IC_INDIETRO;
    if (!g_fuoco) g_fuoco = b == MODULO_OK ? K_B : K_A;
    colonna_pulsanti(s, ic, n); piede(a, esito == 1 ? T(BT_FATTO) : esito == 2 ? T(BT_TOLTO) : NULL);
}
static void pagina_agg(const Avviso* a) {
    const Versione* v = aggiornamento(&g_elenco, beta_scelta()); bool letto = g_elenco.stabile.c_e, beta = beta_scelta(); int y = 144; char t[64];
    testata(T(AGG_APRI), false, false); riquadro(40, 116, 800, 520, 22, C_CARTA);
    if (letto) { riga_adatta(68, y, 744, 32, 18, v ? C_GIALLO : C_VERDE, true, !v ? T(AGG_NIENTE) : v == &g_elenco.beta ? T(AGG_C_BETA) : T(AGG_C_E), 0); y += 60; }
    voce(68, y, 744, T(S_AGG_QUI), VERSIONE, C_TESTO); y += 48;
    if (letto) { voce(68, y, 744, T(S_AGG_STABILE), g_elenco.stabile.testo, C_TESTO); y += 48; voce(68, y, 744, T(S_AGG_BETA), g_elenco.beta.c_e ? g_elenco.beta.testo : T(AGG_NESSUNA), C_TESTO); y += 48; }
    // interruttore delle beta, da toccare
    y += 16; base_pulsante(68, y, 744, 84, K_Y, C_TASTO); riga_adatta(94, y + 30, 520, 24, 14, C_TESTO, true, T(S_AGG_SCEGLI), 0);
    riquadro(652, y + 22, 76, 40, 20, beta ? C_PIENO : TM->sigla); riquadro(beta ? 692 : 656, y + 26, 32, 32, 16, C_BIANCO); y += 84 + 22;
    char p[400]; snprintf(p, sizeof p, "%s\n%s", T(AGG_INFO2), T(AGG_INFO1)); blocco(68, y, 744, 618 - y, 21, 13, C_TENUE, false, p, true);
    if (v) snprintf(t, sizeof t, "%s %s", T(AGG_FAI), v->testo); else snprintf(t, sizeof t, "%s", T(AGG_RIPETI));
    Scelta s[] = { { K_A, t, v ? C_PIENO : C_TASTO }, { K_B, T(INDIETRO), C_TASTO } }; Icona ic[] = { v ? IC_SCARICA : IC_RIPARA, IC_INDIETRO };
    if (!g_fuoco) g_fuoco = v ? K_A : K_B;
    colonna_pulsanti(s, ic, 2); piede(a, NULL);
}
// Tre temi con la loro miniatura e otto tinte: si vede subito l'effetto su tutta la pagina.
static void miniatura(int x, int y, int w, int h, const Tema* t, Colore pieno) {
    riquadro(x, y, w, h, 12, t->fondo); int m = w * 2 / 5; riquadro(x + 12, y + 12, m - 12, h - 24, 7, t->carta);
    int bx = x + m + 10, bw = w - m - 22, bh = (h - 32) / 2; riquadro(bx, y + 12, bw, bh, 6, pieno); riquadro(bx, y + 20 + bh, bw, bh, 6, t->tasto);
    riquadro(x + 22, y + 24, m - 40, 8, 4, t->testo); riquadro(x + 22, y + 40, (m - 40) * 2 / 3, 6, 3, t->tenue);
}
static void pagina_aspetto(const Avviso* a) {
    testata(T(ASPETTO), false, false); riquadro(40, 116, 1200, 404, 22, C_CARTA);
    riga(68, 138, 24, C_TESTO, true, T(S_TEMA));
    static const int ordine[] = { TEMA_AUTO, TEMA_CHIARO, TEMA_SCURO }; const char* nomi[] = { T(TEMA_CHIARO), T(TEMA_SCURO), T(TEMA_AUTO) };
    if (!g_fuoco) g_fuoco = K_TEMA(g_scelta);
    for (int i = 0; i < 3; i++) {
        int q = ordine[i], x = 72 + i * 388; const Tema* t = &k_temi[q == TEMA_AUTO ? g_console : q];
        base_pulsante(x, 180, 360, 176, K_TEMA(q), C_TASTO); miniatura(x + 16, 196, 328, 96, t, C_PIENO); bordo(x + 16, 196, 328, 96, 12, 2, TM->sigla);
        if (g_scelta == q) { riquadro(x + 20, 310, 32, 32, 16, C_PIENO); icona(IC_OK, x + 36, 326, 22, C_BIANCO); }
        riga_adatta(x + 64, 314, 280, 23, 13, C_TESTO, g_scelta == q, nomi[q], 0);
    }
    riga(68, 382, 24, C_TESTO, true, T(S_COLORE));
    for (int i = 0; i < N_TINTE; i++) {
        int x = 72 + i * 145; base_pulsante(x, 424, 121, 72, K_TINTA(i), k_tinte[i].piena);
        if (g_tinta == i) { riquadro(x + 42, 442, 36, 36, 18, C_BIANCO); icona(IC_OK, x + 60, 460, 26, k_tinte[i].piena); }
    }
    tessera(868, 544, 372, 92, K_B, IC_INDIETRO, T(INDIETRO), NULL, false, false);
    blocco(40, 560, 800, 70, 21, 13, C_TENUE, false, T(D_AUTO), true);
    piede(a, NULL);
}
static void percento(int p) {
    static int prima = -1; if (p / 5 == prima) return;
    prima = p / 5; g_registra = false; pagina_agg(&(Avviso){ -1, "" }); g_registra = true; attesa(T(AGG_SCARICO), p);
}
static void avviso_agg(Avviso* a, EsitoAgg r, Result rc) {
    static const int t[] = { -1, T_E_RETE, T_E_SERVER, T_E_ELENCO, T_E_FILE, T_E_SCRIVI };
    avviso_rc(a, t[r], rc); if (r == AGG_SCRIVI) snprintf(a->dettaglio, sizeof a->dettaglio, "Always-Online.nro");
}
static void schermo(Fase fase, int esito, const Avviso* a) {
    char p[420]; g_npul = 0;
    if (fase == BT) pagina_bt(esito, a);
    else if (fase == AGG) pagina_agg(a);
    else if (fase == ASPETTO) pagina_aspetto(a);
    else if (fase == CONFERMA) {
        stato_leggi(); snprintf(p, sizeof p, "%s%s%s", T(TOGLI_INFO), g_stato.protetto ? "\n" : "", g_stato.protetto ? T(TOGLI_PIN) : "");
        finestra(T(TOGLI_Q), C_TESTO, p, (Scelta[]){ { K_B, T(ANNULLA), C_GRIGIO }, { K_X, T(X_SI), C_PERICOLO } }, 2, false, K_B, a);
    } else if (fase == AVVISO_AGG) {
        const Versione* v = aggiornamento(&g_elenco, beta_scelta()); bool beta = v == &g_elenco.beta; char t[64]; if (!v) { principale(a); return; }
        snprintf(p, sizeof p, "%s: " VERSIONE "%s%s", T(S_AGG_QUI), beta ? "\n" : "", beta ? T(AGG_INFO2) : ""); snprintf(t, sizeof t, "%s %s", T(AGG_FAI), v->testo);
        finestra(beta ? T(AGG_C_BETA) : T(AGG_C_E), C_TESTO, p, (Scelta[]){ { K_A, t, C_PIENO }, { K_B, T(DOPO), C_GRIGIO } }, 2, true, K_B, a);
    } else if (fase == PAUSA_Q) {
        u32 cifre = 0; bool senza = R_SUCCEEDED(lunghezza_pin(&cifre)) && !cifre;
        snprintf(p, sizeof p, "%s\n%s", T(PAUSA_INFO), senza ? T(PAUSA_LIBERA) : T(TOGLI_PIN));
        finestra(T(PAUSA_Q), C_TESTO, p, (Scelta[]){ { K_B, T(ANNULLA), C_GRIGIO }, { K_A, T(PAUSA_SI), C_PIENO } }, 2, false, K_A, a);
    } else if (fase == SCELTA)
        finestra(T(PROT_Q1), C_TESTO, NULL, (Scelta[]){ { K_A, T(PROT_SI), C_PIENO }, { K_Y, T(PROT_NO), C_GRIGIO }, { K_B, T(ANNULLA), C_GRIGIO } }, 3, true, K_A, a);
    else if (fase == TOLTO) {
        bool attivo = in_esecuzione();
        if (attivo) finestra(T(TOLTO), C_VERDE, T(TOLTO_ATTIVO), (Scelta[]){ { K_A, T(RIAVVIA), C_PIENO }, { K_PIU, T(PIU_TARDI), C_GRIGIO } }, 2, true, K_PIU, a);
        else finestra(T(TOLTO), C_VERDE, T(TOLTO_FINE), (Scelta[]){ { K_PIU, T(ESCI), C_GRIGIO } }, 1, true, K_PIU, a);
    } else if (fase == INSTALLATO)
        finestra(T(FATTO), C_VERDE, T(FATTO2), (Scelta[]){ { K_A, T(RIAVVIA), C_PIENO }, { K_PIU, T(PIU_TARDI), C_GRIGIO } }, 2, true, K_PIU, a);
    else principale(a);
}

// --- tocco e frecce -------------------------------------------------------------
static bool g_attendi;        // dopo un'azione il dito va prima alzato
static u64 tocco(bool* cambia) {
    HidTouchScreenState st = { 0 }; u64 sopra = 0, fatto = 0;
    if (!hidGetTouchScreenStates(&st, 1)) st.count = 0;
    static bool giu; bool ora = st.count > 0;
    if (!ora) { if (giu && g_premuto && !g_attendi) fatto = g_premuto; if (g_premuto) *cambia = true; giu = g_attendi = false; g_premuto = 0; return fatto; }
    if (g_attendi) { giu = true; return 0; }
    for (int i = 0; i < g_npul; i++) { const Pulsante* p = &g_pul[i]; int x = st.touches[0].x, y = st.touches[0].y; if (x >= p->x && x < p->x + p->w && y >= p->y && y < p->y + p->h) sopra = p->k; }
    if (!giu) { giu = true; if (sopra) { g_premuto = g_fuoco = sopra; *cambia = true; } }
    else if (g_premuto && sopra != g_premuto) { g_premuto = 0; *cambia = true; }     // il dito e' scivolato via: niente
    return 0;
}
static void sposta(int dx, int dy) {
    const Pulsante* q = NULL; for (int i = 0; i < g_npul; i++) if (g_pul[i].k == g_fuoco) q = &g_pul[i];
    if (!q) return;
    int meglio = 1 << 30; u64 k = g_fuoco;
    for (int i = 0; i < g_npul; i++) {
        const Pulsante* p = &g_pul[i]; int ax = p->x + p->w / 2 - q->x - q->w / 2, ay = p->y + p->h / 2 - q->y - q->h / 2, avanti = dx * ax + dy * ay, lato = abs(dx ? ay : ax);
        if (avanti <= 8 || p == q) continue;
        int d = avanti + 2 * lato; if (d < meglio) { meglio = d; k = p->k; }
    }
    g_fuoco = k;
}

// "Piu' tardi" vale un giorno per quella versione. Una versione ancora piu' nuova si propone subito.
long long __attribute__((noinline)) ora_adesso(void) { return (long long)time(NULL); }
static bool rimandata(const Versione* v) {
    char t[64]; size_t n = strlen(v->testo); if (!leggi_riga(FILE_DOPO, "", t, sizeof t) || strncmp(t, v->testo, n) || t[n] != ' ') return false;
    long long d = ora_adesso() - strtoll(t + n + 1, NULL, 10); return d >= 0 && d < 24 * 3600;
}

int main(int argc, char** argv) {
    // Il percorso di questo file, per poterlo sostituire con una versione nuova.
    if (argc > 0 && argv[0] && !strncmp(argv[0], "sdmc:/", 6) && strlen(argv[0] + 5) < sizeof g_nro && esiste(argv[0] + 5)) strcpy(g_nro, argv[0] + 5);
    if (!grafica_avvia()) return 1;
    hidInitializeTouchScreen();
    scegli_lingua(); scegli_tema(); padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad; padInitializeDefault(&pad);
    Fase fase = NORMALE; int esito = 0; bool cambia = true; Avviso err = { -1, "" }; Errore e = { ERR_NESSUNO, 0 };
    Fase prima = NORMALE; static Elenco nuovo; bool da_dire = false; novita_avvia();
    while (appletMainLoop()) {
        if (fase != prima) { g_fuoco = 0; prima = fase; cambia = true; }
        if (cambia) {
            schermo(fase, esito, &err); cambia = false;
            // Se il pulsante scelto non c'e' piu', si riparte da quello principale.
            bool c_e = false; for (int i = 0; i < g_npul; i++) if (g_pul[i].k == g_fuoco) c_e = true;
            if (!c_e) { g_fuoco = 0; schermo(fase, esito, &err); }
        }
        padUpdate(&pad); u64 k = padGetButtonsDown(&pad) & 0xffffffffu;
        int dx = !!(k & HidNpadButton_AnyRight) - !!(k & HidNpadButton_AnyLeft), dy = !!(k & HidNpadButton_AnyDown) - !!(k & HidNpadButton_AnyUp);
        if (dx || dy) { sposta(dx, dx ? 0 : dy); cambia = true; }
        if (k & HidNpadButton_A) k = (k & ~(u64)HidNpadButton_A) | g_fuoco;       // A = il pulsante scelto
        k |= tocco(&cambia); if (k & ~(u64)(HidNpadButton_AnyLeft | HidNpadButton_AnyRight | HidNpadButton_AnyUp | HidNpadButton_AnyDown)) g_attendi = true;
        if (k & HidNpadButton_Plus) break;
        bool reb = false;
        if (k & ~(u64)(HidNpadButton_Minus | HidNpadButton_AnyLeft | HidNpadButton_AnyRight | HidNpadButton_AnyUp | HidNpadButton_AnyDown)) g_stato.letto = false;
        // Una versione nuova si annuncia solo sulla schermata principale e mai mentre si preme qualcosa.
        if (novita_pronta(&nuovo)) da_dire = true;
        if (da_dire && fase == NORMALE && err.testo < 0 && !g_premuto && !k) {
            const Versione* v = aggiornamento(&nuovo, beta_scelta()); da_dire = false;
            if (v && !rimandata(v)) { g_elenco = nuovo; g_agg = AGG_OK; fase = AVVISO_AGG; g_attendi = true; mostra(); continue; }
        }
        if (fase == AVVISO_AGG) {
            if (k & HidNpadButton_A) fase = AGG;                  // e la scarica qui sotto
            else {
                if (k & HidNpadButton_B) {
                    char t[64]; const Versione* v = aggiornamento(&g_elenco, beta_scelta()); snprintf(t, sizeof t, "%s %lld\n", v ? v->testo : "-", ora_adesso());
                    dopo_salva(t); fase = NORMALE; cambia = true;
                }
                mostra(); continue;
            }
        }
        if (k & HidNpadButton_Minus) { g_lingua = (g_lingua + 1) % N_LINGUE; lingua_salva(k_codici[g_lingua]); cambia = true; }
        if (fase == ASPETTO) {
            int s = g_scelta, t = g_tinta;
            if (k & HidNpadButton_B) { fase = NORMALE; err.testo = -1; cambia = true; }
            for (int i = 0; i < 3; i++) if (k & K_TEMA(i)) s = i;
            for (int i = 0; i < N_TINTE; i++) if (k & K_TINTA(i)) t = i;
            if (s != g_scelta || t != g_tinta) { g_scelta = s; g_tinta = t; err.testo = -1; cambia = true; if (!salva_tema()) avviso_file(&err, (Errore){ ERR_SCRIVI, "theme.txt" }); }
            mostra(); continue;
        }
        if ((k & HidNpadButton_ZL) && fase == NORMALE) { fase = ASPETTO; err.testo = -1; cambia = true; mostra(); continue; }
        if (fase == BT) {
            StatoModulo b = k & (HidNpadButton_A | HidNpadButton_X) ? bt_stato() : MODULO_OK;
            if (k & HidNpadButton_B) { fase = NORMALE; esito = 0; err.testo = -1; cambia = true; }
            else if ((k & HidNpadButton_A) && b != MODULO_OK) {
                attesa(T(IN_CORSO), -1);
                err.testo = -1; esito = 0; cambia = true;
                if (bt_installa(&e)) esito = 1; else avviso_file(&err, e);
            } else if ((k & HidNpadButton_X) && b != MODULO_ASSENTE) {
                err.testo = -1; esito = 0; cambia = true;
                if (bt_rimuovi(&e)) esito = 2; else avviso_file(&err, e);
            }
            mostra(); continue;
        }
        if ((k & HidNpadButton_R) && fase == NORMALE) { fase = BT; esito = 0; err.testo = -1; cambia = true; mostra(); continue; }
        if ((k & HidNpadButton_L) && fase == NORMALE) {
            // Riprendere rimette la protezione: non serve il PIN.
            err.testo = -1;
            if (modulo_in_pausa()) { if (!modulo_pausa(false, &e)) avviso_file(&err, e); cambia = true; }
            else if (modulo_stato() != MODULO_ASSENTE) { fase = PAUSA_Q; cambia = true; }
            mostra(); continue;
        }
        if (fase == AGG || ((k & HidNpadButton_ZR) && fase == NORMALE)) {
            bool controlla = fase != AGG;
            if (fase == AGG) {
                const Versione* v = aggiornamento(&g_elenco, beta_scelta());
                if (k & HidNpadButton_B) { fase = NORMALE; err.testo = -1; cambia = true; }
                else if (k & HidNpadButton_Y) { err.testo = -1; if (!beta_imposta(!beta_scelta())) avviso_file(&err, (Errore){ ERR_SCRIVI, "beta.txt" }); cambia = true; }
                else if ((k & HidNpadButton_A) && !v) controlla = true;
                else if (k & HidNpadButton_A) {
                    err.testo = -1; cambia = true;
                    novita_ferma(); g_agg = agg_scarica(v, g_nro, percento, &g_agg_rc);
                    if (g_agg == AGG_OK) {
                        // Riparte subito con la versione nuova, se chi lo ha avviato lo permette.
                        static char p[210], arg[214]; snprintf(p, sizeof p, "sdmc:%s", g_nro); snprintf(arg, sizeof arg, "\"%s\"", p);
                        if (envHasNextLoad()) envSetNextLoad(p, arg);
                        pagina_agg(&err); attesa(T(AGG_FATTO), 100); svcSleepThread(2500000000l);
                        break;
                    }
                    avviso_agg(&err, g_agg, g_agg_rc);
                }
            }
            if (controlla) {
                attesa(T(AGG_CERCO), -1); da_dire = false; novita_ferma();
                fase = AGG; err.testo = -1; cambia = true; g_agg = agg_controlla(&g_elenco, &g_agg_rc);
                if (g_agg != AGG_OK) avviso_agg(&err, g_agg, g_agg_rc);
            }
            mostra(); continue;
        }
        if (fase == PAUSA_Q) {
            if (k & HidNpadButton_B) { fase = NORMALE; cambia = true; }
            else if (k & HidNpadButton_A) {
                // Il PIN si chiede sempre, anche se la disinstallazione e' libera.
                Result rc = 0; EsitoPin p = chiedi_pin(&rc); fase = NORMALE; cambia = true; padUpdate(&pad);
                if (p == PIN_OK) { if (!modulo_pausa(true, &e)) avviso_file(&err, e); }
                else avviso_rc(&err, p == PIN_ANNULLATO ? T_E_PIN_NO : T_E_PIN_ERR, rc);
            }
            mostra(); continue;
        }
        if (fase == CONFERMA) {
            if (k & HidNpadButton_B) { fase = NORMALE; cambia = true; }
            else if (k & HidNpadButton_X) {
                Result rc = 0; EsitoPin p = modulo_protetto() ? chiedi_pin(&rc) : PIN_OK; fase = NORMALE; cambia = true; padUpdate(&pad);
                if (p == PIN_OK) { if (modulo_disinstalla(&e)) fase = TOLTO; else avviso_file(&err, e); }
                else if (p == PIN_ANNULLATO) avviso_rc(&err, T_E_PIN_NO, rc);
                else avviso_rc(&err, T_E_PIN_ERR, rc);
            }
            mostra(); continue;
        }
        bool installa = false, proteggi = false;
        if (fase == SCELTA) {
            if (k & HidNpadButton_B) { fase = NORMALE; cambia = true; }
            else if (k & (HidNpadButton_A | HidNpadButton_Y)) { installa = true; proteggi = (k & HidNpadButton_A) != 0; }
            k = 0;
        }
        if ((k & HidNpadButton_X) && fase == NORMALE && modulo_stato() != MODULO_ASSENTE) { err.testo = -1; fase = CONFERMA; cambia = true; k = 0; }
        if (k & HidNpadButton_A) {
            if (fase == INSTALLATO || (fase == TOLTO && in_esecuzione())) reb = true;
            else if (fase == NORMALE) {
                // La domanda ha senso solo se c'e' un PIN e la scelta non e' gia' stata fatta.
                u32 cifre = 0; err.testo = -1;
                if (!modulo_protetto() && R_SUCCEEDED(lunghezza_pin(&cifre)) && cifre) { fase = SCELTA; cambia = true; }
                else installa = true;
            }
        }
        if (installa) {
            attesa(T(IN_CORSO), -1); fase = NORMALE; cambia = true;
            if (modulo_installa(&e)) { fase = INSTALLATO; if (proteggi && !modulo_proteggi(&e)) avviso_file(&err, e); } else avviso_file(&err, e);
        }
        if ((k & HidNpadButton_Y) && fase == NORMALE && modulo_stato() == MODULO_OK && !in_esecuzione()) reb = true;
        if (reb) {
            attesa(T(RIAVVIO), -1);
            Result rc = riavvia();
            if (R_FAILED(rc)) { avviso_rc(&err, T_E_RIAVVIO, rc); cambia = true; }
            else svcSleepThread(5000000000l);
        }
        mostra();
    }
    novita_ferma(); grafica_chiudi(); return 0;
}
