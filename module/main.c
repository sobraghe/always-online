// Always Online: se la modalità aereo viene attivata, riaccende Wi-Fi, Bluetooth e NFC
// e rimette a posto le relative impostazioni di sistema.
// Non dipende da librerie esterne: usa solo le definizioni dei messaggi di libnx.
#include <switch/types.h>
#include <switch/sf/cmif.h>

#define VERSIONE "0.7"
#define SEC 1000000000ll
#define PERCORSO_PAUSA "/config/always-online/pause.txt"
#define PERCORSO_STATO "/config/always-online/status.txt"
// Lasciato dall'overlay BT Switch: il Bluetooth e' spento di proposito e va lasciato cosi'.
#define PERCORSO_BT "/config/bt-switch/bluetooth_off.txt"
#define FS_MAX 0x301
#define LUNG 1024

void* memset(void* d, int c, size_t n) { volatile u8* p = d; while (n--) *p++ = (u8)c; return d; }
void* memcpy(void* d, const void* s, size_t n) { volatile u8* p = d; const u8* q = s; while (n--) *p++ = *q++; return d; }

static Result connetti(Handle* h, const char* nome) {
    register u64 x0 __asm__("x0") = 0; register const char* x1 __asm__("x1") = nome;
    __asm__ volatile("svc #0x1f" : "+r"(x0), "+r"(x1) :: "x2","x3","x4","x5","x6","x7","x8","x9","x10","x11","x12","x13","x14","x15","x16","x17","cc","memory");
    *h = (Handle)(u64)x1; return (Result)x0;
}
Result svcSendSyncRequest(Handle h) {
    register u64 x0 __asm__("x0") = h;
    __asm__ volatile("svc #0x21" : "+r"(x0) :: "x1","x2","x3","x4","x5","x6","x7","x8","x9","x10","x11","x12","x13","x14","x15","x16","x17","cc","memory");
    return (Result)x0;
}
static void chiudi_handle(Handle h) {
    register u64 x0 __asm__("x0") = h;
    __asm__ volatile("svc #0x16" : "+r"(x0) :: "x1","x2","x3","x4","x5","x6","x7","x8","x9","x10","x11","x12","x13","x14","x15","x16","x17","cc","memory");
}
static void dormi(s64 ns) {
    register s64 x0 __asm__("x0") = ns;
    __asm__ volatile("svc #0xb" : "+r"(x0) :: "x1","x2","x3","x4","x5","x6","x7","x8","x9","x10","x11","x12","x13","x14","x15","x16","x17","cc","memory");
}

typedef struct { const void* in; u32 in_size; void* out; u32 out_size; Handle* sess; const char* path; const void* buf; u64 buf_size; bool pid; } Args;

// Un comando a un servizio (sessione normale, non "domain").
static Result comando(Handle h, u32 id, Args a) {
    void* tls = armGetTls();
    memset(tls, 0, 0x100);
    CmifRequest r = cmifMakeRequest(tls, (CmifRequestFormat){ .request_id = id, .data_size = a.in_size, .send_pid = a.pid,
        .num_in_pointers = a.path ? 1 : 0, .num_in_buffers = a.buf ? 1 : 0 });
    if (a.in_size) memcpy(r.data, a.in, a.in_size);
    if (a.path) cmifRequestInPointer(&r, a.path, FS_MAX);
    if (a.buf) cmifRequestInBuffer(&r, a.buf, a.buf_size, HipcBufferMode_NonSecure);
    Result rc = svcSendSyncRequest(h);
    if (R_FAILED(rc)) return rc;
    CmifResponse s = {0};
    rc = cmifParseResponse(&s, tls, false, a.out_size);
    if (R_FAILED(rc)) return rc;
    if (a.out_size) memcpy(a.out, s.data, a.out_size);
    if (a.sess) *a.sess = s.move_handles[0];
    return 0;
}
#define CMD(h, id, ...) comando((h), (id), (Args){ __VA_ARGS__ })

static void chiudi(Handle h) {
    if (!h) return;
    void* tls = armGetTls();
    memset(tls, 0, 0x100);
    cmifMakeCloseRequest(tls, 0);
    svcSendSyncRequest(h);
    chiudi_handle(h);
}

static Handle g_sm, g_fs, g_sd;
static char g_pausa[FS_MAX], g_stato[FS_MAX], g_btoff[FS_MAX], g_testo[LUNG];

static Result servizio(Handle* h, const char* nome) {
    u8 n[8] = {0};
    for (int i = 0; i < 8 && nome[i]; i++) n[i] = (u8)nome[i];
    return CMD(g_sm, 1, .in = n, .in_size = 8, .sess = h);
}

static void apri_sd(void) {
    u64 zero = 0;
    if (g_sd) return;
    if (!g_fs) {
        if (R_FAILED(servizio(&g_fs, "fsp-srv"))) { g_fs = 0; return; }
        if (R_FAILED(CMD(g_fs, 1, .in = &zero, .in_size = 8, .pid = true))) { chiudi(g_fs); g_fs = 0; return; }
    }
    if (R_FAILED(CMD(g_fs, 18, .sess = &g_sd))) g_sd = 0;
}

static bool file_esiste(const char* p) {   // p deve essere un buffer da FS_MAX byte
    u32 tipo = 0;
    return g_sd && R_SUCCEEDED(CMD(g_sd, 7, .path = p, .out = &tipo, .out_size = 4));
}

static u32 g_pos;
static void scrivi(const char* s) { while (*s && g_pos < LUNG) g_testo[g_pos++] = *s++; }
static void numero(u32 v) { char b[11]; int i = 10; b[i] = 0; do { b[--i] = (char)('0' + v % 10); v /= 10; } while (v); scrivi(b + i); }
static void esadecimale(u32 v) { scrivi("0x"); for (int i = 28; i >= 0; i -= 4) { u32 d = (v >> i) & 15; char c[2] = { (char)(d < 10 ? '0' + d : 'A' + d - 10), 0 }; scrivi(c); } }

typedef struct { u32 volte; Result wifi, imp, bt; bool letto, pausa, bt_off, bt_da_rifare; u8 imp_wifi, imp_bt, imp_nfc, radio_bt; } Stato;   // valori: 0 no, 1 si, 2 non letto

static bool uguali(const Stato* a, const Stato* b) {
    return a->volte == b->volte && a->wifi == b->wifi && a->imp == b->imp && a->bt == b->bt && a->letto == b->letto && a->pausa == b->pausa && a->bt_off == b->bt_off
        && a->imp_wifi == b->imp_wifi && a->imp_bt == b->imp_bt && a->imp_nfc == b->imp_nfc && a->radio_bt == b->radio_bt;
}
static void riga(const char* t, u8 v) { scrivi(t); scrivi(v == 1 ? "yes" : v == 0 ? "no" : "not read"); }
static void riga_err(const char* t, Result r) { scrivi(t); if (r) esadecimale(r); else scrivi("none"); }

// Stato leggibile sulla SD: serve a capire cosa succede durante la prova.
static void salva_stato(const Stato* s) {
    if (!g_sd) return;
    g_pos = 0;
    scrivi("Always Online " VERSIONE "\nModule started: yes");
    riga("\nWireless state read: ", s->letto);
    riga("\nPaused: ", s->pausa);
    riga("\nBluetooth off on purpose (BT Switch): ", s->bt_off);
    scrivi("\nAirplane mode undone: "); numero(s->volte); scrivi(" times since startup");
    riga("\nWi-Fi setting on: ", s->imp_wifi);
    riga("\nBluetooth setting on: ", s->imp_bt);
    riga("\nNFC setting on: ", s->imp_nfc);
    riga("\nBluetooth radio on (after the last fix): ", s->radio_bt);
    riga_err("\nWi-Fi error: ", s->wifi); riga_err("\nSettings error: ", s->imp); riga_err("\nBluetooth error: ", s->bt);
    scrivi("\n");
    while (g_pos < LUNG) g_testo[g_pos++] = ' ';
    struct { u32 opzione; u32 _p; u64 dim; } c = { 0, 0, LUNG };
    CMD(g_sd, 0, .in = &c, .in_size = sizeof(c), .path = g_stato);   // se esiste gia, l'errore e normale
    u32 modo = 2; Handle f = 0;
    if (R_FAILED(CMD(g_sd, 8, .in = &modo, .in_size = 4, .path = g_stato, .sess = &f))) return;
    s64 dim = LUNG;
    CMD(f, 3, .in = &dim, .in_size = 8);                              // il file della 0.1 puo avere un'altra misura
    struct { u32 opzione; u32 _p; s64 pos; u64 dim; } w = { 1, 0, 0, LUNG };  // 1 = flush
    CMD(f, 1, .in = &w, .in_size = sizeof(w), .buf = g_testo, .buf_size = LUNG);
    chiudi(f);
}

// Impostazioni salvate (set:sys): lettura e scrittura di un interruttore.
static u8 leggi_imp(Handle h, u32 cmd, Result* e) {
    u8 v = 0; Result rc = CMD(h, cmd, .out = &v, .out_size = 1);
    if (R_FAILED(rc)) { *e = rc; return 2; }
    return v & 1;
}
static void accendi_imp(Handle h, u32 cmd, u8* v, Result* e) {
    u8 si = 1; if (*v != 0) return;
    Result rc = CMD(h, cmd, .in = &si, .in_size = 1);
    if (R_FAILED(rc)) *e = rc; else *v = 1;
}

// Riaccende la radio Bluetooth (btm:sys, usato solo quando serve).
static void accendi_bt(Stato* s) {
    Handle b = 0, n = 0; u8 v = 0;
    s->bt = servizio(&b, "btm:sys");
    if (R_FAILED(s->bt)) return;
    s->bt = CMD(b, 0, .sess = &n);
    if (R_SUCCEEDED(s->bt)) {
        s->bt = CMD(n, 6, .out = &v, .out_size = 1);
        if (R_SUCCEEDED(s->bt) && !(v & 1)) {
            s->bt = CMD(n, 4);
            if (R_SUCCEEDED(s->bt)) { dormi(SEC); s->bt = CMD(n, 6, .out = &v, .out_size = 1); }
        }
        s->radio_bt = R_SUCCEEDED(s->bt) ? (v & 1) : 2;
        chiudi(n);
    }
    chiudi(b);
}

// Un controllo completo. Restituisce true se la modalità aereo era attiva.
static bool controlla(Stato* s) {
    Handle n = 0, g = 0, i = 0; u64 zero = 0; u8 acceso = 1, si = 1;
    Result rc = servizio(&n, "nifm:s");
    if (R_FAILED(rc)) rc = servizio(&n, "nifm:a");
    if (R_SUCCEEDED(rc)) rc = CMD(n, 5, .in = &zero, .in_size = 8, .pid = true, .sess = &g);
    if (R_SUCCEEDED(rc)) rc = CMD(g, 17, .out = &acceso, .out_size = 1);
    if (R_SUCCEEDED(rc)) s->letto = true; else acceso = 1;

    s->imp = servizio(&i, "set:sys");
    if (R_SUCCEEDED(s->imp)) {
        s->imp_wifi = leggi_imp(i, 73, &s->imp);
        s->imp_bt = leggi_imp(i, 88, &s->imp);
        s->imp_nfc = leggi_imp(i, 69, &s->imp);
    }
    // La modalità aereo spegne sempre il Wi-Fi. Il solo Bluetooth spento e' una scelta e non si tocca,
    // a meno che un ripristino precedente sia rimasto a meta'.
    bool aereo = !(acceso & 1) || s->imp_wifi == 0;
    bool bt = !s->bt_off && (aereo || s->bt_da_rifare);
    if (aereo) {
        // Prima la radio, poi l'impostazione salvata, come fanno gli altri homebrew.
        if (R_SUCCEEDED(rc)) rc = CMD(g, 16, .in = &si, .in_size = 1);
        if (i) { accendi_imp(i, 74, &s->imp_wifi, &s->imp); accendi_imp(i, 70, &s->imp_nfc, &s->imp); }
    }
    if (bt) {
        accendi_bt(s);
        if (i) accendi_imp(i, 89, &s->imp_bt, &s->imp);
    }
    s->bt_da_rifare = bt && (s->radio_bt != 1 || s->imp_bt == 0);
    s->wifi = rc;
    chiudi(i); chiudi(g); chiudi(n);
    return aereo;
}

void principale(void) {
    u64 zero = 0;
    dormi(20 * SEC);                       // lascia finire l'avvio della console
    if (R_FAILED(connetti(&g_sm, "sm:"))) return;
    if (R_FAILED(CMD(g_sm, 0, .in = &zero, .in_size = 8, .pid = true))) return;
    memcpy(g_pausa, PERCORSO_PAUSA, sizeof(PERCORSO_PAUSA));
    memcpy(g_stato, PERCORSO_STATO, sizeof(PERCORSO_STATO));
    memcpy(g_btoff, PERCORSO_BT, sizeof(PERCORSO_BT));
    Stato s = { .imp_wifi = 2, .imp_bt = 2, .imp_nfc = 2, .radio_bt = 2 }, prima = s;
    bool primo = true, era_aereo = false; int bt_acceso = 0;
    for (;;) {
        apri_sd();
        s.pausa = file_esiste(g_pausa); s.bt_off = file_esiste(g_btoff);
        if (!s.pausa) {
            bool aereo = controlla(&s);
            if (aereo && !era_aereo) s.volte++;   // conta una volta sola se resta attiva
            era_aereo = aereo;
            // Il segno di BT Switch vale finche' il Bluetooth e' spento. Se risulta acceso per due controlli di fila (l'overlay scrive
            // il segno un attimo prima di spegnerlo), qualcuno l'ha riacceso in un altro modo: il segno e' vecchio e si toglie.
            bt_acceso = s.bt_off && !aereo && R_SUCCEEDED(s.imp) && s.imp_bt == 1 ? bt_acceso + 1 : 0;
            if (bt_acceso >= 2) { if (R_SUCCEEDED(CMD(g_sd, 1, .path = g_btoff))) s.bt_off = false; bt_acceso = 0; }
        } else { era_aereo = false; bt_acceso = 0; }
        // Scrive sulla SD solo quando cambia qualcosa.
        if (primo || !uguali(&s, &prima)) { salva_stato(&s); primo = false; prima = s; }
        dormi(10 * SEC);
    }
}
