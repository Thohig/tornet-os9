/* Personens läge i ord och färg (beskriv.c): stateInfo och noteDetail i describe.js. */
#ifndef BESKRIV_H
#define BESKRIV_H

#include "karna/karna.h"

unsigned long person_lage(Person *p, const char **etikett);   /* färgen; etikett = personalens på sin plats, annars 0 */
const char *person_lagestext(Person *p, char *buf);          /* etiketten för läget (svensk, versaler) */
void person_detalj(Person *p, char *ut, int max);            /* vad personen gör just nu, på valt språk */
Text hiss_linstatus(Hiss *e);                                /* linbrottet och linbytet just nu (cableStatus) */

#endif
