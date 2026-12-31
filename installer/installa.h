#pragma once
#include <stdbool.h>
#include <stddef.h>
// Radice della SD: sulla console "sdmc:", nelle prove su PC una cartella temporanea.
extern const char* g_radice;
#define ID_MODULO "4200000000A1F0FF"
#define DIR_MODULO "/atmosphere/contents/" ID_MODULO
#define DIR_AGENTE "/atmosphere/contents/4200000000504741"

typedef enum { MODULO_ASSENTE, MODULO_INCOMPLETO, MODULO_DIVERSO, MODULO_OK } StatoModulo;
StatoModulo modulo_stato(void);
bool esiste(const char* percorso);
// Esito dell'ultima operazione: il testo lo sceglie main.c nella lingua giusta.
typedef enum { ERR_NESSUNO, ERR_ATMOSPHERE, ERR_CREA, ERR_SCRIVI, ERR_CANCELLA, ERR_PROTEGGI, ERR_BT_SPENTO } CodiceErrore;
typedef struct { CodiceErrore codice; const char* percorso; } Errore;
bool modulo_installa(Errore* e);
#define DIR_CONF "/config/always-online"
#define FILE_PROTETTO DIR_CONF "/protected.txt"
#define FILE_PAUSA DIR_CONF "/pause.txt"
#define FILE_STATO DIR_CONF "/status.txt"
// Nomi usati fino alla 0.4, quando si chiamava Sempre Online: vengono convertiti all'installazione.
#define VECCHIA_CONF "/config/sempre-online"
#define VECCHIO_NRO "/switch/Sempre-Online.nro"
bool modulo_protetto(void);
// Scelta di chi installa: chiedere il PIN del controllo parentale per disinstallare.
bool modulo_proteggi(Errore* e);
bool modulo_disinstalla(Errore* e);
// Pausa: finche' il file esiste il modulo non annulla la modalita' aereo. Il PIN lo chiede main.c.
bool modulo_in_pausa(void);
bool modulo_pausa(bool attiva, Errore* e);
// BT Switch: overlay facoltativo per Ultrahand, indipendente dal modulo.
#define DIR_OVERLAY "/switch/.overlays"
#define FILE_BT DIR_OVERLAY "/bt-switch.ovl"
#define DIR_BT "/config/bt-switch"
#define FILE_BT_SPENTO DIR_BT "/bluetooth_off.txt"    // lo scrive l'overlay finche' il Bluetooth e' spento
StatoModulo bt_stato(void);
bool bt_menu_presente(void);
bool bt_installa(Errore* e);
bool bt_rimuovi(Errore* e);
#define FILE_LINGUA DIR_CONF "/language.txt"
bool lingua_salva(const char* codice);
#define FILE_TEMA DIR_CONF "/theme.txt"
bool tema_salva(const char* tema);
bool beta_scelta(void);                 // chi vuole provare le versioni beta lo sceglie
bool beta_imposta(bool si);
#define FILE_DOPO DIR_CONF "/later.txt"
bool dopo_salva(const char* testo);     // versione rimandata e quando
bool nro_sostituisci(const char* percorso, const void* dati, size_t n);
bool leggi_riga(const char* percorso, const char* inizio, char* out, size_t n);
