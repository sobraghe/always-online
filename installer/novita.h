#pragma once
#include "aggiorna.h"
// Controlla in sottofondo se c'e' una versione nuova, senza far aspettare chi apre l'app.
void novita_avvia(void);
bool novita_pronta(Elenco* e);      // vero una volta sola, quando l'elenco e' arrivato ed e' valido
void novita_ferma(void);            // interrompe il controllo e aspetta che finisca: prima di usare aggiorna.c e prima di uscire
