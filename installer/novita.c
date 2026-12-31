#include "novita.h"
static Thread s_t; static bool s_avviato; static int s_pronto; static Elenco s_e;

static void lavoro(void* x) {
    Result rc = 0; (void)x;
    if (agg_controlla(&s_e, &rc) == AGG_OK) __atomic_store_n(&s_pronto, 1, __ATOMIC_RELEASE);
}
void novita_avvia(void) {
    if (s_avviato) return;
    s_pronto = 0;
    if (R_FAILED(threadCreate(&s_t, lavoro, NULL, NULL, 0x10000, 0x3B, -2))) return;     // senza, resta la pagina Aggiornamenti
    if (R_FAILED(threadStart(&s_t))) { threadClose(&s_t); return; }
    s_avviato = true;
}
bool novita_pronta(Elenco* e) {
    if (!__atomic_load_n(&s_pronto, __ATOMIC_ACQUIRE)) return false;
    *e = s_e; s_pronto = 0; return true;
}
void novita_ferma(void) {
    if (!s_avviato) return;
    agg_interrompi(true); threadWaitForExit(&s_t); threadClose(&s_t); agg_interrompi(false);
    s_avviato = false; s_pronto = 0;
}
