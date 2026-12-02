/* Starten (start_mac.c): spelarens val mellan gångerna, uppstarten och välkomstrutan. */
#ifndef START_MAC_H
#define START_MAC_H

#include <Windows.h>

enum { VAL_STRATEGI, VAL_SLUMPEN, VAL_CHEFEN, VAL_FELKNAPPAR, VAL_UNDERHALL, VAL_REGI, VAL_SPRAK,
	VAL_UPPSTART, VAL_VALKOMST, VAL_RUNDVISNING, VAL_ANTAL };   /* de tre sista: har visats (boot, seen, offer) */
typedef struct { int v[VAL_ANTAL]; } Val;

void val_standard(Val *v);
void val_las(Val *v);          /* förra gångens val (standardvärdena om filen saknas) */
void val_spara(const Val *v);
void start_uppstart(WindowPtr win);                                /* DOS-svart, en tangent hoppar över */
int start_valkomst(WindowPtr win, int hjalp, const char *guide);   /* 1 = spelaren bad guiden visa runt */
extern void (*start_rita_om)(void);   /* ritar om fönstret bakom rutan (main.c) */

#endif
