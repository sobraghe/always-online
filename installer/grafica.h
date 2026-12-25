#pragma once
#include <switch.h>
#include <stdbool.h>
// Disegno a 1280x720 con angoli morbidi, icone a tratti e il carattere di sistema della console.
typedef u32 Colore;
#define RGB(r,g,b) ((Colore)(0xff000000u | (u32)(b) << 16 | (u32)(g) << 8 | (u32)(r)))
typedef enum { IC_PAUSA, IC_RIPRENDI, IC_BT, IC_SCARICA, IC_RIPARA, IC_CESTINO, IC_LINGUA, IC_OK, IC_ESCI, IC_INDIETRO, IC_X, IC_RIAVVIA, IC_RADIO, IC_TEMA } Icona;
bool grafica_avvia(void);
void grafica_chiudi(void);
void mostra(void);                                   // porta sullo schermo e aspetta il fotogramma
void sfondo(Colore c);
void scurisci(void);
void riquadro(int x, int y, int w, int h, int r, Colore c);
void bordo(int x, int y, int w, int h, int r, int spessore, Colore c);
void icona(Icona i, int cx, int cy, int lato, Colore c);
void logo(int x, int y, int lato);
int larghezza(const char* t, int alt, bool grosso);
void riga(int x, int y, int alt, Colore c, bool grosso, const char* t);     // y = alto della riga
int riga_adatta(int x, int y, int w, int alt, int minimo, Colore c, bool grosso, const char* t, int dove); // dove: 0 sinistra, 1 centro, 2 destra
// Testo a capo da solo: rimpicciolisce finche' sta in w x h. Restituisce l'altezza usata.
int blocco(int x, int y, int w, int h, int alt, int minimo, Colore c, bool grosso, const char* t, bool disegna);
