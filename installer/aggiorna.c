// Cerca e scarica le versioni nuove. HTTPS con il servizio ssl della console: certificato e nome del server
// sono sempre verificati, e il file scaricato deve avere dimensione e SHA-256 dell'elenco.
#include "aggiorna.h"
#include "lingue.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <poll.h>
#include <netdb.h>
#include <sys/socket.h>
#define DIM_MAX (8u << 20)

// --- elenco delle versioni ------------------------------------------------------
#define STABILE 10000                                        // quarto numero: quello della beta, o questo se e' definitiva
static bool versione_leggi(const char* s, int v[4]) {
    v[3] = STABILE;
    for (int i = 0; i < 4; i++) {
        if (*s < '0' || *s > '9') return false;
        int n = 0, c = 0;
        while (*s >= '0' && *s <= '9') { n = n * 10 + (*s++ - '0'); if (++c > 4) return false; }
        v[i] = n;
        if (i < 2) { if (*s++ != '.') return false; continue; }
        if (!*s) return i == 2 || n > 0;
        if (i == 3 || strncmp(s, "-beta.", 6)) return false;
        s += 6;
    }
    return false;
}
static int confronta(const int a[4], const int b[4]) { for (int i = 0; i < 4; i++) if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1; return 0; }
static int cifra(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }

bool elenco_leggi(char* t, Elenco* e) {
    memset(e, 0, sizeof *e);
    char *riga, *resto = t;
    while ((riga = strtok_r(resto, "\r\n", &resto))) {
        char* p; char* c[4]; int n = 0;
        if (*riga == '#') continue;
        for (char* x = strtok_r(riga, " \t", &p); x && n < 4; x = strtok_r(NULL, " \t", &p)) c[n++] = x;
        if (n < 4) continue;
        Versione* v = !strcmp(c[0], "stable") ? &e->stabile : !strcmp(c[0], "beta") || !strcmp(c[0], "preview") ? &e->beta : NULL;
        if (!v) continue;
        Versione w = { 0 }; char* fine;
        if (strlen(c[1]) >= sizeof w.testo || !versione_leggi(c[1], w.v)) return false;
        strcpy(w.testo, c[1]);
        unsigned long d = strtoul(c[2], &fine, 10); if (*fine || d < 0x1000 || d > DIM_MAX) return false;
        w.dim = d;
        if (strlen(c[3]) != 64) return false;
        for (int i = 0; i < 32; i++) { int a = cifra(c[3][i * 2]), b = cifra(c[3][i * 2 + 1]); if (a < 0 || b < 0) return false; w.sha[i] = a << 4 | b; }
        w.c_e = true; if (v != &e->beta || !v->c_e || confronta(w.v, v->v) > 0) *v = w;
    }
    return e->stabile.c_e;
}

const Versione* aggiornamento(const Elenco* e, bool beta) {
    int qui[4]; if (!versione_leggi(VERSIONE, qui)) return NULL;
    const Versione* m = NULL;
    if (e->stabile.c_e && confronta(e->stabile.v, qui) > 0) m = &e->stabile;
    if (beta && e->beta.c_e && confronta(e->beta.v, m ? m->v : qui) > 0) m = &e->beta;
    return m;
}

// --- HTTPS -----------------------------------------------------------------------
typedef struct { int fd; bool ctx_ok, conn_ok; SslContext ctx; SslConnection conn; } Tls;
#define ERR_LOCALE MAKERESULT(Module_Libnx, LibnxError_IoError)

static int collega(const char* host) {
    struct addrinfo cerca = { 0 }, *l = NULL; cerca.ai_family = AF_INET; cerca.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, "443", &cerca, &l) || !l) return -1;
    int fd = -1;
    for (struct addrinfo* a = l; a && fd < 0; a = a->ai_next) {
        fd = socket(a->ai_family, a->ai_socktype, a->ai_protocol); if (fd < 0) continue;
        // connect non bloccante, per non aspettare piu' di 10 secondi
        int f = fcntl(fd, F_GETFL, 0); bool ok = false; fcntl(fd, F_SETFL, f | O_NONBLOCK);
        if (!connect(fd, a->ai_addr, a->ai_addrlen)) ok = true;
        else if (errno == EINPROGRESS) {
            struct pollfd p = { fd, POLLOUT, 0 }; int e = 0; socklen_t n = sizeof e;
            ok = poll(&p, 1, 10000) == 1 && !getsockopt(fd, SOL_SOCKET, SO_ERROR, &e, &n) && !e;
        }
        fcntl(fd, F_SETFL, f);
        if (!ok) { close(fd); fd = -1; }
    }
    freeaddrinfo(l);
    if (fd >= 0) { struct timeval t = { 20, 0 }; setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t); setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &t, sizeof t); }
    return fd;
}
static void tls_chiudi(Tls* t) {
    if (t->conn_ok) sslConnectionClose(&t->conn);
    if (t->ctx_ok) sslContextClose(&t->ctx);
    if (t->fd >= 0) close(t->fd);
    t->conn_ok = t->ctx_ok = false; t->fd = -1;
}
static Result tls_apri(Tls* t, const char* host) {
    memset(t, 0, sizeof *t); t->fd = collega(host); if (t->fd < 0) return ERR_LOCALE;
    Result rc = sslCreateContext(&t->ctx, SslVersion_Auto); t->ctx_ok = R_SUCCEEDED(rc);
    if (R_SUCCEEDED(rc)) { rc = sslContextCreateConnection(&t->ctx, &t->conn); t->conn_ok = R_SUCCEEDED(rc); }
    if (R_SUCCEEDED(rc)) rc = sslConnectionSetOption(&t->conn, SslOptionType_DoNotCloseSocket, true);
    if (R_SUCCEEDED(rc) && socketSslConnectionSetSocketDescriptor(&t->conn, t->fd) == -1 && errno != ENOENT) rc = ERR_LOCALE;
    if (R_SUCCEEDED(rc)) rc = sslConnectionSetHostName(&t->conn, host, strlen(host));
    if (R_SUCCEEDED(rc)) rc = sslConnectionSetVerifyOption(&t->conn, SslVerifyOption_PeerCa | SslVerifyOption_HostName);
    if (R_SUCCEEDED(rc)) rc = sslConnectionDoHandshake(&t->conn, NULL, NULL, NULL, 0);
    if (R_FAILED(rc)) tls_chiudi(t);
    return rc;
}
static Tls s_t = { .fd = -1 }; static bool s_basta;
void agg_interrompi(bool si) {
    __atomic_store_n(&s_basta, si, __ATOMIC_SEQ_CST); int fd = __atomic_load_n(&s_t.fd, __ATOMIC_SEQ_CST);
    if (si && fd >= 0) shutdown(fd, SHUT_RDWR);
}

// GET con al massimo 4 passaggi (GitHub rimanda i file a un altro server). Solo https.
// In dati finiscono al massimo max byte; se la risposta e' piu' lunga o incompleta e' un errore.
static Result scarica(const char* url0, u8* dati, size_t max, size_t* letti, void (*avanti)(int)) {
    static char url[4096], testa[32768]; Tls* const t = &s_t;
    if (strlen(url0) >= sizeof url) return ERR_LOCALE;
    strcpy(url, url0);
    for (int giro = 0; giro < 4; giro++) {
        if (strncmp(url, "https://", 8)) return ERR_LOCALE;
        char host[128]; const char* h = url + 8; size_t n = strcspn(h, "/?#:");
        if (!n || n >= sizeof host || h[n] != '/') return ERR_LOCALE;
        memcpy(host, h, n); host[n] = 0;
        if (__atomic_load_n(&s_basta, __ATOMIC_SEQ_CST)) return ERR_LOCALE;
        Result rc = tls_apri(t, host); if (R_FAILED(rc)) return rc;
        int m = snprintf(testa, sizeof testa, "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: Always-Online/" VERSIONE "\r\nAccept: */*\r\nConnection: close\r\n\r\n", h + n, host);
        if (m < 0 || (size_t)m >= sizeof testa) { tls_chiudi(t); return ERR_LOCALE; }
        for (int s = 0; s < m && R_SUCCEEDED(rc);) { u32 w = 0; rc = sslConnectionWrite(&t->conn, testa + s, m - s, &w); if (R_SUCCEEDED(rc) && !w) rc = ERR_LOCALE; s += w; }
        // intestazione
        size_t q = 0; char* corpo = NULL;
        while (R_SUCCEEDED(rc) && !corpo) {
            u32 r = 0; if (q >= sizeof testa - 1) { rc = ERR_LOCALE; break; }
            rc = sslConnectionRead(&t->conn, testa + q, sizeof testa - 1 - q, &r);
            if (R_SUCCEEDED(rc) && !r) rc = ERR_LOCALE;
            if (R_SUCCEEDED(rc)) { q += r; testa[q] = 0; corpo = strstr(testa, "\r\n\r\n"); }
        }
        if (R_FAILED(rc)) { tls_chiudi(t); return rc; }
        *corpo = 0; corpo += 4;
        int stato = strncmp(testa, "HTTP/1.", 7) || strlen(testa) < 12 ? 0 : atoi(testa + 9);
        const char *luogo = NULL, *lung = NULL; bool a_pezzi = false; char* resto = strstr(testa, "\r\n");
        while (resto) {
            char* r = resto + 2; resto = strstr(r, "\r\n"); if (resto) *resto = 0;
            char* v = strchr(r, ':'); if (!v) continue;
            *v++ = 0; v += strspn(v, " \t");
            if (!strcasecmp(r, "Location")) luogo = v;
            else if (!strcasecmp(r, "Content-Length")) lung = v;
            else if (!strcasecmp(r, "Transfer-Encoding")) a_pezzi = true;
        }
        if (stato == 301 || stato == 302 || stato == 303 || stato == 307 || stato == 308) {
            bool ok = luogo && strlen(luogo) < sizeof url; if (ok) strcpy(url, luogo);
            tls_chiudi(t); if (!ok) return ERR_LOCALE;
            continue;
        }
        size_t tot = lung ? strtoul(lung, NULL, 10) : 0;
        if (stato != 200 || a_pezzi || !tot || tot > max) { tls_chiudi(t); return stato && stato != 200 ? MAKERESULT(Module_HomebrewLoader, stato) : ERR_LOCALE; }
        size_t f = q - (corpo - testa); if (f > tot) f = tot;
        memcpy(dati, corpo, f);
        while (f < tot && R_SUCCEEDED(rc)) {
            u32 r = 0; size_t k = tot - f; if (k > 0x8000) k = 0x8000;
            rc = sslConnectionRead(&t->conn, dati + f, k, &r); if (R_SUCCEEDED(rc) && !r) rc = ERR_LOCALE;
            f += r; if (avanti) avanti((int)(f * 100 / tot));
        }
        tls_chiudi(t); *letti = f; return rc;
    }
    return ERR_LOCALE;
}

static EsitoAgg rete_apri(Result* rc) {
    NifmInternetConnectionStatus s = 0; NifmInternetConnectionType c = 0; u32 f = 0;
    *rc = nifmInitialize(NifmServiceType_User);
    if (R_SUCCEEDED(*rc)) { *rc = nifmGetInternetConnectionStatus(&c, &f, &s); nifmExit(); }
    if (R_FAILED(*rc) || s != NifmInternetConnectionStatus_Connected) return AGG_SENZA_RETE;
    *rc = socketInitialize(NULL); if (R_FAILED(*rc)) return AGG_SERVER;
    *rc = sslInitialize(1); if (R_FAILED(*rc)) { socketExit(); return AGG_SERVER; }
    return AGG_OK;
}
static void rete_chiudi(void) { sslExit(); socketExit(); }

EsitoAgg agg_controlla(Elenco* e, Result* rc) {
    static char testo[4097]; size_t n = 0; memset(e, 0, sizeof *e);
    EsitoAgg r = rete_apri(rc); if (r != AGG_OK) return r;
    *rc = scarica(FILE_ELENCO, (u8*)testo, sizeof testo - 1, &n, NULL); rete_chiudi();
    if (R_FAILED(*rc)) return AGG_SERVER;
    testo[n] = 0; if (elenco_leggi(testo, e)) return AGG_OK;
    memset(e, 0, sizeof *e); return AGG_ELENCO;
}

EsitoAgg agg_scarica(const Versione* v, const char* nro, void (*avanti)(int), Result* rc) {
    char url[160]; u8 sha[32]; size_t n = 0; u8* d = malloc(v->dim); *rc = 0; if (!d) return AGG_FILE;
    EsitoAgg r = rete_apri(rc);
    if (r == AGG_OK) {
        snprintf(url, sizeof url, FILE_NRO, v->testo);
        *rc = scarica(url, d, v->dim, &n, avanti); rete_chiudi();
        if (R_FAILED(*rc)) r = AGG_SERVER;
        else {
            sha256CalculateHash(sha, d, n);
            if (n != v->dim || memcmp(sha, v->sha, 32) || memcmp(d + 0x10, "NRO0", 4)) r = AGG_FILE;
            else if (!nro_sostituisci(nro, d, n)) r = AGG_SCRIVI;
        }
    }
    free(d); return r;
}
