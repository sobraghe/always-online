// Copia del modulo sulla SD. Solo file: nessuna scrittura nella memoria interna.
#include "installa.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "modulo_dati.h"

const char* g_radice = "sdmc:";
static const char k_toolbox[] = "{\"name\":\"Always Online\",\"tid\":\"" ID_MODULO "\",\"requires_reboot\":true}\n";

static void per(char* o, size_t n, const char* p) { snprintf(o, n, "%s%s", g_radice, p); }
bool esiste(const char* p) { char b[256]; struct stat s; per(b, sizeof b, p); return stat(b, &s) == 0; }

static bool uguale(const char* p, const void* dati, size_t n) {
    char b[256]; per(b, sizeof b, p);
    FILE* f = fopen(b, "rb"); if (!f) return false;
    const unsigned char* d = dati; unsigned char t[1024]; size_t fatti = 0, r; bool ok = true;
    while (ok && (r = fread(t, 1, sizeof t, f)) > 0) { if (fatti + r > n || memcmp(t, d + fatti, r)) ok = false; fatti += r; }
    if (ferror(f)) ok = false;
    fclose(f); return ok && fatti == n;
}

static bool cartella(const char* p) {
    char b[256]; struct stat s; per(b, sizeof b, p);
    if (stat(b, &s) == 0) return S_ISDIR(s.st_mode);
    return mkdir(b, 0777) == 0;
}

// Scrive un file nuovo accanto, lo rilegge e solo allora lo mette al posto del vecchio.
static bool scrivi_sicuro(const char* p, const void* dati, size_t n) {
    if (uguale(p, dati, n)) return true;
    char np[200], a[256], b[256]; snprintf(np, sizeof np, "%s.new", p); per(a, sizeof a, np); per(b, sizeof b, p);
    FILE* f = fopen(a, "wb"); if (!f) return false;
    bool ok = n == 0 || fwrite(dati, 1, n, f) == n;
    if (fclose(f)) ok = false;
    if (ok) ok = uguale(np, dati, n);
    if (!ok) { unlink(a); return false; }
    if (esiste(p)) unlink(b);        // sulla SD (FAT) rename non sostituisce un file esistente
    if (rename(a, b)) { unlink(a); return false; }
    return uguale(p, dati, n);
}

StatoModulo modulo_stato(void) {
    bool nsp = esiste(DIR_MODULO "/exefs.nsp"), flag = esiste(DIR_MODULO "/flags/boot2.flag");
    if (!nsp && !flag) return MODULO_ASSENTE;
    if (!nsp || !flag) return MODULO_INCOMPLETO;
    return uguale(DIR_MODULO "/exefs.nsp", modulo_nsp, modulo_nsp_dim) ? MODULO_OK : MODULO_DIVERSO;
}

static bool cancella(const char* p) { char b[256]; if (!esiste(p)) return true; per(b, sizeof b, p); return unlink(b) == 0 && !esiste(p); }

bool modulo_protetto(void) { return esiste(FILE_PROTETTO) || esiste(VECCHIA_CONF "/protetto.txt"); }

static const char k_protetto[] = "The parental controls PIN is required to uninstall Always Online.\n";

// Porta le scelte fatte con Sempre Online nella cartella nuova. La protezione per prima: non deve mai sparire a meta'.
static bool converti(Errore* e) {
    if (esiste(VECCHIA_CONF "/protetto.txt") && !esiste(FILE_PROTETTO) && !scrivi_sicuro(FILE_PROTETTO, k_protetto, sizeof k_protetto - 1)) { *e = (Errore){ ERR_SCRIVI, "protected.txt" }; return false; }
    if (esiste(VECCHIA_CONF "/pausa.txt") && !esiste(FILE_PAUSA) && !scrivi_sicuro(FILE_PAUSA, "", 0)) { *e = (Errore){ ERR_SCRIVI, "pause.txt" }; return false; }
    char l[8]; if (!esiste(FILE_LINGUA) && leggi_riga(VECCHIA_CONF "/lingua.txt", "", l, sizeof l)) lingua_salva(l);
    const char* f[] = { VECCHIO_NRO, VECCHIA_CONF "/protetto.txt", VECCHIA_CONF "/pausa.txt", VECCHIA_CONF "/lingua.txt", VECCHIA_CONF "/stato.txt", VECCHIA_CONF "/LEGGIMI.txt" };
    for (size_t i = 0; i < sizeof f / sizeof *f; i++) if (!cancella(f[i])) { *e = (Errore){ ERR_CANCELLA, f[i] }; return false; }
    char b[256]; per(b, sizeof b, VECCHIA_CONF); if (esiste(VECCHIA_CONF)) rmdir(b);
    return true;
}

bool modulo_installa(Errore* e) {
    if (!esiste("/atmosphere")) { *e = (Errore){ ERR_ATMOSPHERE, 0 }; return false; }
    // Su un'installazione da zero una pausa rimasta da prima non vale piu'. Si toglie qui e non quando si disinstalla:
    // fino al riavvio il modulo e' ancora in funzione, e prima di un volo deve restare in pausa.
    if (modulo_stato() == MODULO_ASSENTE && !modulo_pausa(false, e)) return false;
    const char* c[] = { "/atmosphere/contents", DIR_MODULO, DIR_MODULO "/flags", "/config", DIR_CONF };
    for (size_t i = 0; i < sizeof c / sizeof *c; i++) if (!cartella(c[i])) { *e = (Errore){ ERR_CREA, c[i] }; return false; }
    // boot2.flag per ultimo: finche' manca, il modulo non viene avviato.
    if (!scrivi_sicuro(DIR_MODULO "/exefs.nsp", modulo_nsp, modulo_nsp_dim)) { *e = (Errore){ ERR_SCRIVI, "exefs.nsp" }; return false; }
    if (!scrivi_sicuro(DIR_MODULO "/toolbox.json", k_toolbox, sizeof k_toolbox - 1)) { *e = (Errore){ ERR_SCRIVI, "toolbox.json" }; return false; }
    if (!esiste(DIR_MODULO "/flags/boot2.flag") && !scrivi_sicuro(DIR_MODULO "/flags/boot2.flag", "", 0)) { *e = (Errore){ ERR_SCRIVI, "boot2.flag" }; return false; }
    return converti(e);
}

bool modulo_proteggi(Errore* e) {
    if (scrivi_sicuro(FILE_PROTETTO, k_protetto, sizeof k_protetto - 1)) return true;
    *e = (Errore){ ERR_PROTEGGI, 0 }; return false;
}

bool modulo_disinstalla(Errore* e) {
    // boot2.flag per primo: senza, il modulo non parte piu' anche se il resto non si cancella.
    const char* f[] = { DIR_MODULO "/flags/boot2.flag", DIR_MODULO "/exefs.nsp", DIR_MODULO "/toolbox.json", FILE_STATO, FILE_PROTETTO, VECCHIA_CONF "/stato.txt", VECCHIA_CONF "/protetto.txt" };
    for (size_t i = 0; i < sizeof f / sizeof *f; i++) if (!cancella(f[i])) { *e = (Errore){ ERR_CANCELLA, f[i] }; return false; }
    // Le cartelle solo se vuote: file messi da altri restano dove sono.
    char b[256]; per(b, sizeof b, DIR_MODULO "/flags"); if (esiste(DIR_MODULO "/flags")) rmdir(b);
    per(b, sizeof b, DIR_MODULO); if (esiste(DIR_MODULO)) rmdir(b);
    return true;
}

bool modulo_in_pausa(void) { return esiste(FILE_PAUSA) || esiste(VECCHIA_CONF "/pausa.txt"); }
bool modulo_pausa(bool attiva, Errore* e) {
    if (attiva) {
        if (cartella("/config") && cartella(DIR_CONF) && scrivi_sicuro(FILE_PAUSA, "", 0)) return true;
        *e = (Errore){ ERR_SCRIVI, "pause.txt" }; return false;
    }
    const char* f[] = { FILE_PAUSA, VECCHIA_CONF "/pausa.txt" };
    for (size_t i = 0; i < 2; i++) if (!cancella(f[i])) { *e = (Errore){ ERR_CANCELLA, f[i] }; return false; }
    return true;
}

extern const unsigned char bt_ovl[], bt_ovl_fine[];
#define BT_DIM ((size_t)(bt_ovl_fine - bt_ovl))
StatoModulo bt_stato(void) { return !esiste(FILE_BT) ? MODULO_ASSENTE : uguale(FILE_BT, bt_ovl, BT_DIM) ? MODULO_OK : MODULO_DIVERSO; }
// Per aprirlo servono nx-ovlloader e un menu degli overlay (Ultrahand o Tesla).
bool bt_menu_presente(void) { return esiste("/atmosphere/contents/420000000007E51A/exefs.nsp") && esiste(DIR_OVERLAY "/ovlmenu.ovl"); }
bool bt_installa(Errore* e) {
    const char* c[] = { "/switch", DIR_OVERLAY };
    for (size_t i = 0; i < 2; i++) if (!cartella(c[i])) { *e = (Errore){ ERR_CREA, c[i] }; return false; }
    if (!scrivi_sicuro(FILE_BT, bt_ovl, BT_DIM)) { *e = (Errore){ ERR_SCRIVI, "bt-switch.ovl" }; return false; }
    return true;
}
bool bt_rimuovi(Errore* e) {
    // Senza l'overlay non ci sarebbe piu' il tasto per riaccendere il Bluetooth.
    if (esiste(FILE_BT_SPENTO)) { *e = (Errore){ ERR_BT_SPENTO, 0 }; return false; }
    if (!cancella(FILE_BT)) { *e = (Errore){ ERR_CANCELLA, FILE_BT }; return false; }
    char b[256]; per(b, sizeof b, DIR_BT); if (esiste(DIR_BT)) rmdir(b);
    return true;
}

bool lingua_salva(const char* c) {
    return cartella("/config") && cartella(DIR_CONF) && scrivi_sicuro(FILE_LINGUA, c, strlen(c));
}

bool tema_salva(const char* c) { return cartella("/config") && cartella(DIR_CONF) && scrivi_sicuro(FILE_TEMA, c, strlen(c)); }

bool beta_scelta(void) { return esiste(DIR_CONF "/beta.txt"); }
bool beta_imposta(bool si) {
    if (!si) return cancella(DIR_CONF "/beta.txt");
    return cartella("/config") && cartella(DIR_CONF) && scrivi_sicuro(DIR_CONF "/beta.txt", "", 0);
}
bool dopo_salva(const char* t) { return cartella("/config") && cartella(DIR_CONF) && scrivi_sicuro(FILE_DOPO, t, strlen(t)); }
bool nro_sostituisci(const char* p, const void* dati, size_t n) { return strlen(p) < 190 && scrivi_sicuro(p, dati, n); }

bool leggi_riga(const char* p, const char* inizio, char* out, size_t n) {
    char b[256], r[256]; per(b, sizeof b, p); FILE* f = fopen(b, "r"); if (!f) return false;
    bool ok = false; size_t l = strlen(inizio);
    while (!ok && fgets(r, sizeof r, f)) if (!strncmp(r, inizio, l)) { snprintf(out, n, "%s", r + l); out[strcspn(out, "\r\n")] = 0; ok = true; }
    fclose(f); return ok;
}
