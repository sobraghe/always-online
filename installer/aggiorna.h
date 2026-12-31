#pragma once
#include <switch.h>
#include <stdbool.h>
#include <stddef.h>
#include "installa.h"
// Aggiornamenti da GitHub. updates.txt, nel repository, elenca una versione per canale:
//   stable  0.9.1        719803 <sha256>
//   preview 0.10.0-beta.1 800000 <sha256>
// Le beta di una versione si chiamano X.Y.Z-beta.N e vengono prima di X.Y.Z. Il loro canale e' "preview" perche' le versioni
// fino alla 0.9.0 leggono solo numeri X.Y.Z: ignorano un canale sconosciuto, ma con "beta" rifiuterebbero tutto l'elenco.
typedef struct { bool c_e; int v[4]; char testo[20]; size_t dim; u8 sha[32]; } Versione;
typedef struct { Versione stabile, beta; } Elenco;
typedef enum { AGG_OK, AGG_SENZA_RETE, AGG_SERVER, AGG_ELENCO, AGG_FILE, AGG_SCRIVI } EsitoAgg;
#define FILE_BETA DIR_CONF "/beta.txt"
#define FILE_ELENCO "https://raw.githubusercontent.com/sobraghe/always-online/main/updates.txt"
#define FILE_NRO "https://github.com/sobraghe/always-online/releases/download/v%s/Always-Online.nro"
bool elenco_leggi(char* testo, Elenco* e);                       // modifica il testo
const Versione* aggiornamento(const Elenco* e, bool beta);       // NULL = niente di piu' recente
EsitoAgg agg_controlla(Elenco* e, Result* rc);
void agg_interrompi(bool si);                                    // da un altro thread: chiude il collegamento in corso
EsitoAgg agg_scarica(const Versione* v, const char* percorso_nro, void (*avanti)(int per_cento), Result* rc);
