/* Seedad slump i namngivna strömmar, exakt som rng.js: mulberry32, och varje ström seedas ur dygnets frö
 * och sitt namn (FNV-1a över namnets tecken, splitmix32-finalisering). Namnen skrivs i Latin-1 (ä = \344),
 * som är samma teckenkoder som JS-strängarnas för svenska bokstäver. */
#ifndef SLUMP_H
#define SLUMP_H

typedef unsigned long u32;

typedef struct { const char *namn; u32 s; } Strom;

/* seeda om alla strömmar som skapats (resetDay/rollDay) */
void slump_seed(u32 fro);

/* skapa en ström (en gång per namn, som stream() i rng.js) */
Strom *strom(const char *namn);

double s_rng(Strom *s);                      /* [0, 1) */
double s_rand(Strom *s, double a, double b); /* a + rng() * (b - a) */
long s_randi(Strom *s, long a, long b);      /* floor(rand(a, b + 1)) */
long s_pick(Strom *s, long n);               /* index i en lista med n element */
void s_shuffle(Strom *s, long *a, long n);   /* Fisher-Yates som shuffle() */

#endif
