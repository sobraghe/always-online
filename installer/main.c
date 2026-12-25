// Installatore di Always Online: installa o toglie il modulo dalla SD e propone il riavvio.
// Se la console ha un PIN del controllo parentale, chi installa sceglie se richiederlo per disinstallare.
#include <switch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "installa.h"
#include "lingue.h"
#include "carattere.h"
#include "schermo.h"
#include "aggiorna.h"
#define VERDE "\x1b[32;1m"
#define ROSSO "\x1b[31;1m"
#define GIALLO "\x1b[33;1m"
#define AZZURRO "\x1b[36;1m"
#define N "\x1b[0m"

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

// --- schermo ----------------------------------------------------------------
// I testi passano sempre come argomenti (%s), mai come formato.
static void etichetta(const char* t) {
    size_t w = 0; const int k[] = { T_SD, T_RIMOZIONE, T_ATTIVO };
    for (int i = 0; i < 3; i++) { size_t l = strlen(k_testi[g_lingua][k[i]]); if (l > w) w = l; }
    printf("  %s", t); for (size_t i = strlen(t); i < w + 2; i++) putchar(' ');
}
static void tasto(char k, const char* t) { printf("  %c  %s\n", k, t); }
static void colore(const char* c, const char* t) { printf("%s%s%s", c, t, N); }
#define RIGA "\n  ------------------------------------------------------------\n\n"

static void mostra_errore(const Avviso* a) {
    if (a->testo < 0) return;
    const char* t = k_testi[g_lingua][a->testo]; const char* p = strchr(t, '@');
    printf("  %s%s ", ROSSO, T(ERRORE));
    if (p) printf("%.*s%s%s", (int)(p - t), t, a->dettaglio, p + 1); else printf("%s", t);
    printf("%s\n\n", N);
}
static void valore_bt(StatoModulo b) {
    colore(b == MODULO_OK ? VERDE : b == MODULO_DIVERSO ? GIALLO : "", b == MODULO_OK ? T(INSTALLATO) : b == MODULO_DIVERSO ? T(BT_VECCHIO) : T(BT_ASSENTE)); printf("\n");
}
static void riga_lingua(void) { printf("\n  -  %s %s\n", T(LINGUA), k_nomi[g_lingua]); }

typedef enum { NORMALE, SCELTA, INSTALLATO, CONFERMA, TOLTO, BT, PAUSA_Q, AGG } Fase;
// Pagina di BT Switch. esito: 0 niente, 1 appena installato, 2 appena rimosso.
static void schermo_bt(int esito, const Avviso* a) {
    StatoModulo b = bt_stato();
    consoleClear();
    printf("\n  "); colore(AZZURRO, T(BT_TITOLO)); printf(RIGA);
    printf("  %s ", T(BT_SD)); valore_bt(b);
    printf("\n  %s\n  %s\n\n", T(BT_1), T(BT_2));
    printf("  %s\n  %s\n\n", T(BT_3), T(BT_4));
    printf("  %s\n  %s\n", T(BT_5), T(BT_6));
    if (!bt_menu_presente()) { printf("\n  "); colore(GIALLO, T(BT_MENU)); printf("\n"); }
    if (modulo_stato() == MODULO_DIVERSO) { printf("\n  "); colore(GIALLO, T(BT_PRIMA)); printf("\n"); }
    printf(RIGA);
    mostra_errore(a);
    if (esito) { printf("  "); colore(VERDE, esito == 1 ? T(BT_FATTO) : T(BT_TOLTO)); printf("\n\n"); }
    if (b != MODULO_OK) tasto('A', b == MODULO_DIVERSO ? T(AGGIORNA) : T(INSTALLA));
    if (b != MODULO_ASSENTE) tasto('X', T(DISINSTALLA));
    tasto('B', T(INDIETRO)); tasto('+', T(ESCI));
    riga_lingua();
}

// Pagina degli aggiornamenti.
static Elenco g_elenco; static EsitoAgg g_agg = AGG_OK; static Result g_agg_rc = 0;
static char g_nro[200] = "/switch/Always-Online.nro";
static void percento(int p) {
    static int prima = -1; int d = p / 5;
    if (d == prima) return;
    prima = d; printf("\r  %s %d%%  ", T(AGG_SCARICO), p); consoleUpdate(NULL);
}
static void riga_versione(const char* t, const char* v) {
    size_t w = 0; const int k[] = { T_AGG_QUI, T_AGG_STABILE, T_AGG_BETA };
    for (int i = 0; i < 3; i++) { size_t l = strlen(k_testi[g_lingua][k[i]]); if (l > w) w = l; }
    printf("  %s", t); for (size_t i = strlen(t); i < w + 2; i++) putchar(' ');
    printf("%s\n", v);
}
static void schermo_agg(const Avviso* a) {
    const Versione* v = aggiornamento(&g_elenco, beta_scelta()); bool letto = g_elenco.stabile.c_e;
    consoleClear();
    printf("\n  "); colore(AZZURRO, T(AGG_TITOLO)); printf(RIGA);
    riga_versione(T(AGG_QUI), VERSIONE);
    if (letto) { riga_versione(T(AGG_STABILE), g_elenco.stabile.testo); riga_versione(T(AGG_BETA), g_elenco.beta.c_e ? g_elenco.beta.testo : T(AGG_NESSUNA)); }
    printf("\n  %s\n  %s\n", T(AGG_INFO1), T(AGG_INFO2));
    printf(RIGA);
    mostra_errore(a);
    if (letto) { printf("  "); if (v) colore(GIALLO, v == &g_elenco.beta ? T(AGG_C_BETA) : T(AGG_C_E)); else colore(VERDE, T(AGG_NIENTE)); printf("\n\n"); }
    if (v) printf("  A  %s %s\n", T(AGG_FAI), v->testo);
    else tasto('A', T(AGG_RIPETI));
    printf("  Y  %s %s\n", T(AGG_SCEGLI), beta_scelta() ? T(SI) : T(NO));
    tasto('B', T(INDIETRO)); tasto('+', T(ESCI));
    riga_lingua();
}
static void avviso_agg(Avviso* a, EsitoAgg r, Result rc) {
    static const int t[] = { -1, T_E_RETE, T_E_SERVER, T_E_ELENCO, T_E_FILE, T_E_SCRIVI };
    avviso_rc(a, t[r], rc); if (r == AGG_SCRIVI) snprintf(a->dettaglio, sizeof a->dettaglio, "Always-Online.nro");
}

static void schermo(Fase fase, const Avviso* a) {
    StatoModulo s = modulo_stato(); bool attivo = in_esecuzione(); char v[96];
    consoleClear();
    printf("\n  "); colore(AZZURRO, T(TITOLO)); printf(RIGA);
    etichetta(T(SD));
    colore(s == MODULO_OK ? VERDE : s == MODULO_DIVERSO ? GIALLO : ROSSO, s == MODULO_OK ? T(INSTALLATO) : s == MODULO_ASSENTE ? T(ASSENTE) : s == MODULO_INCOMPLETO ? T(INCOMPLETO) : T(DIVERSO));
    printf("\n");
    if (s != MODULO_ASSENTE) { etichetta(T(RIMOZIONE)); printf("%s\n", modulo_protetto() ? T(PROTETTA) : T(LIBERA)); }
    etichetta(T(ATTIVO)); colore(attivo ? VERDE : GIALLO, attivo ? T(SI) : T(NO)); printf("\n");
    etichetta(T(BT_NOME)); valore_bt(bt_stato());
    if (attivo && (leggi_riga(FILE_STATO, "Airplane mode undone: ", v, sizeof v) || leggi_riga(VECCHIA_CONF "/stato.txt", "Modalita aereo annullata: ", v, sizeof v))) printf("\n  %s %d\n", T(VOLTE), atoi(v));
    if (modulo_in_pausa()) { printf("\n  "); colore(GIALLO, T(PAUSA)); printf("\n"); }
    else if (s != MODULO_ASSENTE && (fase == NORMALE || fase == INSTALLATO)) { printf("\n  "); colore(GIALLO, T(AEREO)); printf("\n"); }
    if (!esiste(DIR_AGENTE "/exefs.nsp")) { printf("\n  "); colore(GIALLO, T(AGENTE1)); printf("\n  %s\n  %s\n", T(AGENTE2), T(AGENTE3)); }
    printf(RIGA);
    mostra_errore(a);
    if (fase == CONFERMA) {
        printf("  "); colore(GIALLO, T(TOGLI_Q)); printf("\n  %s\n", T(TOGLI_INFO));
        if (modulo_protetto()) printf("  %s\n", T(TOGLI_PIN));
        printf("\n"); tasto('X', T(X_SI)); tasto('B', T(ANNULLA));
    } else if (fase == PAUSA_Q) {
        u32 cifre = 0; bool senza = R_SUCCEEDED(lunghezza_pin(&cifre)) && !cifre;
        printf("  "); colore(GIALLO, T(PAUSA_Q)); printf("\n  %s\n  %s\n\n", T(PAUSA_INFO), senza ? T(PAUSA_LIBERA) : T(TOGLI_PIN));
        tasto('A', T(PAUSA_SI)); tasto('B', T(ANNULLA));
    } else if (fase == SCELTA) {
        printf("  "); colore(GIALLO, T(PROT_Q1)); printf("\n\n");
        tasto('A', T(PROT_SI)); tasto('Y', T(PROT_NO)); tasto('B', T(ANNULLA));
    } else if (fase == TOLTO) {
        printf("  "); colore(VERDE, T(TOLTO)); printf("\n  %s\n\n", attivo ? T(TOLTO_ATTIVO) : T(TOLTO_FINE));
        if (attivo) tasto('A', T(RIAVVIA));
        tasto('+', T(ESCI));
    } else if (fase == INSTALLATO) {
        printf("  "); colore(VERDE, T(FATTO)); printf("\n  %s\n\n", T(FATTO2));
        tasto('A', T(RIAVVIA)); tasto('+', T(PIU_TARDI));
    } else {
        tasto('A', s == MODULO_OK ? T(REINSTALLA) : s == MODULO_DIVERSO ? T(AGGIORNA) : T(INSTALLA));
        if (s == MODULO_OK && !attivo) tasto('Y', T(RIAVVIA_ATT));
        if (s != MODULO_ASSENTE) tasto('X', T(DISINSTALLA));
        if (modulo_in_pausa()) tasto('L', T(RIPRENDI)); else if (s != MODULO_ASSENTE) tasto('L', T(PAUSA_APRI));
        tasto('R', T(BT_APRI));
        printf("  ZR %s\n", T(AGG_APRI));
        tasto('+', T(ESCI));
    }
    riga_lingua();
}

int main(int argc, char** argv) {
    // Il percorso di questo file, per poterlo sostituire con una versione nuova.
    if (argc > 0 && argv[0] && !strncmp(argv[0], "sdmc:/", 6) && strlen(argv[0] + 5) < sizeof g_nro && esiste(argv[0] + 5)) strcpy(g_nro, argv[0] + 5);
    consoleInit(NULL); ConsoleFont font = { k_carattere, 0, 255, 16, 16 }; consoleSetFont(NULL, &font); consoleSetWindow(NULL, 1, 1, 80, RIGHE);
    scegli_lingua(); padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad; padInitializeDefault(&pad);
    Fase fase = NORMALE; int esito = 0; bool cambia = true; Avviso err = { -1, "" }; Errore e = { ERR_NESSUNO, 0 };
    while (appletMainLoop()) {
        if (cambia) { if (fase == BT) schermo_bt(esito, &err); else if (fase == AGG) schermo_agg(&err); else schermo(fase, &err); cambia = false; }
        padUpdate(&pad); u64 k = padGetButtonsDown(&pad);
        if (k & HidNpadButton_Plus) break;
        bool reb = false;
        if (k & HidNpadButton_Minus) { g_lingua = (g_lingua + 1) % N_LINGUE; lingua_salva(k_codici[g_lingua]); cambia = true; }
        if (fase == BT) {
            StatoModulo b = k & (HidNpadButton_A | HidNpadButton_X) ? bt_stato() : MODULO_OK;
            if (k & HidNpadButton_B) { fase = NORMALE; esito = 0; err.testo = -1; cambia = true; }
            else if ((k & HidNpadButton_A) && b != MODULO_OK) {
                printf("\n  %s\n", T(IN_CORSO)); consoleUpdate(NULL);
                err.testo = -1; esito = 0; cambia = true;
                if (bt_installa(&e)) esito = 1; else avviso_file(&err, e);
            } else if ((k & HidNpadButton_X) && b != MODULO_ASSENTE) {
                err.testo = -1; esito = 0; cambia = true;
                if (bt_rimuovi(&e)) esito = 2; else avviso_file(&err, e);
            }
            consoleUpdate(NULL); continue;
        }
        if ((k & HidNpadButton_R) && fase == NORMALE) { fase = BT; esito = 0; err.testo = -1; cambia = true; consoleUpdate(NULL); continue; }
        if ((k & HidNpadButton_L) && fase == NORMALE) {
            // Riprendere rimette la protezione: non serve il PIN.
            err.testo = -1;
            if (modulo_in_pausa()) { if (!modulo_pausa(false, &e)) avviso_file(&err, e); cambia = true; }
            else if (modulo_stato() != MODULO_ASSENTE) { fase = PAUSA_Q; cambia = true; }
            consoleUpdate(NULL); continue;
        }
        if (fase == AGG || ((k & HidNpadButton_ZR) && fase == NORMALE)) {
            bool controlla = fase != AGG;
            if (fase == AGG) {
                const Versione* v = aggiornamento(&g_elenco, beta_scelta());
                if (k & HidNpadButton_B) { fase = NORMALE; err.testo = -1; cambia = true; }
                else if (k & HidNpadButton_Y) { err.testo = -1; if (!beta_imposta(!beta_scelta())) avviso_file(&err, (Errore){ ERR_SCRIVI, "beta.txt" }); cambia = true; }
                else if ((k & HidNpadButton_A) && !v) controlla = true;
                else if (k & HidNpadButton_A) {
                    err.testo = -1; cambia = true; printf("\n");
                    g_agg = agg_scarica(v, g_nro, percento, &g_agg_rc);
                    if (g_agg == AGG_OK) {
                        // Riparte subito con la versione nuova, se chi lo ha avviato lo permette.
                        static char p[210], arg[214]; snprintf(p, sizeof p, "sdmc:%s", g_nro); snprintf(arg, sizeof arg, "\"%s\"", p);
                        if (envHasNextLoad()) envSetNextLoad(p, arg);
                        printf("\n\n  "); colore(VERDE, T(AGG_FATTO)); printf("\n"); consoleUpdate(NULL); svcSleepThread(2500000000l);
                        break;
                    }
                    avviso_agg(&err, g_agg, g_agg_rc);
                }
            }
            if (controlla) {
                consoleClear(); printf("\n  "); colore(AZZURRO, T(AGG_TITOLO)); printf(RIGA "  %s\n", T(AGG_CERCO)); consoleUpdate(NULL);
                fase = AGG; err.testo = -1; cambia = true; g_agg = agg_controlla(&g_elenco, &g_agg_rc);
                if (g_agg != AGG_OK) avviso_agg(&err, g_agg, g_agg_rc);
            }
            consoleUpdate(NULL); continue;
        }
        if (fase == PAUSA_Q) {
            if (k & HidNpadButton_B) { fase = NORMALE; cambia = true; }
            else if (k & HidNpadButton_A) {
                // Il PIN si chiede sempre, anche se la disinstallazione e' libera.
                Result rc = 0; EsitoPin p = chiedi_pin(&rc); fase = NORMALE; cambia = true; padUpdate(&pad);
                if (p == PIN_OK) { if (!modulo_pausa(true, &e)) avviso_file(&err, e); }
                else avviso_rc(&err, p == PIN_ANNULLATO ? T_E_PIN_NO : T_E_PIN_ERR, rc);
            }
            consoleUpdate(NULL); continue;
        }
        if (fase == CONFERMA) {
            if (k & HidNpadButton_B) { fase = NORMALE; cambia = true; }
            else if (k & HidNpadButton_X) {
                Result rc = 0; EsitoPin p = modulo_protetto() ? chiedi_pin(&rc) : PIN_OK; fase = NORMALE; cambia = true; padUpdate(&pad);
                if (p == PIN_OK) { if (modulo_disinstalla(&e)) fase = TOLTO; else avviso_file(&err, e); }
                else if (p == PIN_ANNULLATO) avviso_rc(&err, T_E_PIN_NO, rc);
                else avviso_rc(&err, T_E_PIN_ERR, rc);
            }
            consoleUpdate(NULL); continue;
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
            printf("\n  %s\n", T(IN_CORSO)); consoleUpdate(NULL); fase = NORMALE; cambia = true;
            if (modulo_installa(&e)) { fase = INSTALLATO; if (proteggi && !modulo_proteggi(&e)) avviso_file(&err, e); } else avviso_file(&err, e);
        }
        if ((k & HidNpadButton_Y) && fase == NORMALE && modulo_stato() == MODULO_OK && !in_esecuzione()) reb = true;
        if (reb) {
            printf("\n  %s\n", T(RIAVVIO)); consoleUpdate(NULL);
            Result rc = riavvia();
            if (R_FAILED(rc)) { avviso_rc(&err, T_E_RIAVVIO, rc); cambia = true; }
            else svcSleepThread(5000000000l);
        }
        consoleUpdate(NULL);
    }
    consoleExit(NULL); return 0;
}
