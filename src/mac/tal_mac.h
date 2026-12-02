/* Guidens röst (tal_mac.c, Speech Manager). */
#ifndef TAL_MAC_H
#define TAL_MAC_H

void tal_bildruta(int ljudPa, int paus);  /* läser upp en ny replik på rundvisningen */
void tal_tyst(void);
void tal_igen(void);                      /* säg det igen */
int tal_pratar(void);
void tal_stopp(void);

#endif
