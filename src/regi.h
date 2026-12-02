/* Regissören (director.js): den automatiska kameran. Ren C utan Toolbox. Läser simuleringen men ändrar den aldrig. */
#ifndef REGI_H
#define REGI_H

#include "karna/text.h"

enum { TG_HISS = 1, TG_PERSON, TG_VANING, TG_PUTSARE, TG_GATAN, TG_BALK };   /* tagningens sort (kind i JS) */
typedef struct { char nyckel[16]; double score; int sort; long id; Text why; int urgent; double t0; } Tagning;

extern int regi_pa;                 /* spelaren vill ha regissören (VIEW.autoWant) */

/* varje bildruta: dt = verklig tid sedan förra, paus = spelet står still. Väljer tagning och klipper. */
void regi_tick(double dt, int paus);
/* var kameran ska (världens y), 0 = ingen tagning just nu */
int regi_y(double *y);
const Tagning *regi_tagning(void);  /* tagningen som visas, eller 0 */
const char *regi_visar(const Tagning *t);   /* tagningens text som den visas */
int regi_klipp(void);               /* klippte nyss (för LIVE-märket) */
/* ska regissören ta tillbaka kameran? fri = verkliga sekunder sedan spelaren tog den, foljer = spelaren följer
 * en hiss eller en person (då är det spelarens val) */
int regi_tillbaka(double fri, int foljer, int paus);
void regi_borja(void);              /* regissören tar kameran (tagningen väljs om) */
const char *regi_vem(void);         /* bildproducenten i tjänst (Ludde eller Siv) */
const char *regi_tanke(void);       /* vad hen tänker om tagningen */
const char *regi_gor(void);         /* vad hen gör (Följer hiss X …) */
double regi_slowmo(double dt, int paus);   /* uppspelningens fart i dramatiska ögonblick (1 = vanlig) */

#endif
