/* Texterna som visas (sv.js och lang.js i JS-versionen): en text är en svensk mall i Mac Roman med {0}, {1} …
 * och värdena. Den översätts när den visas (T_str), så att språket kan bytas när som helst. */
#ifndef TEXT_H
#define TEXT_H

#define TEXT_VARDEN 4
#define TEXT_VARDE 96
typedef struct { const char *mall; char v[TEXT_VARDEN][TEXT_VARDE]; } Text;

extern int sprak_en;                          /* 1 = engelska */
void T_satt(Text *t, const char *mall, ...);  /* värdena är strängar (const char *), så många som mallen har */
const char *T_str(const Text *t);             /* texten på valt språk (en av åtta roterande buffertar) */
const char *oversatt(const char *sv);               /* en hel text på valt språk (den svenska om mallen saknas) */
const char *taltext(long n);                      /* ett tal som text (roterande buffertar) */
const char *vaning_et(int f);                        /* våningens etikett (E, P1, 7 …) */
const char *klocka(double h);                 /* klockslaget hh:mm ur hour() */

#include <stdarg.h>
void T_vsatt(Text *t, const char *mall, va_list ap);
Text Tx(const char *mall, ...);               /* en ny text (som sv`…`) */

/* driftchefens beslut (decide i chief.js): nyckeln (storm, fire, heat3 …), incidenten, hissen (-1), texten,
 * skälet och repliken i kontrollrummet; info = chefen konstaterar något (inget beslut) */
typedef struct { char nyckel[12]; int inc, hiss, info; double t, h; Text text, skal; char vem[16]; } Beslut;
#define BESLUT_MAX 60
void beslut(const char *nyckel, int inc, int hiss, Text text, Text skal, Text say);
void beslut_info(const char *nyckel, int inc, int hiss, Text text, Text skal, Text say);
const Beslut *beslut_rad(int i);              /* 0 = det senaste */
const Beslut *beslut_nu(const char *nyckel);  /* beslutet som gäller för nyckeln, eller 0 */
void beslut_slut(const char *nyckel);         /* incidenten är över: beslutet gäller inte längre */
const char *chef_namn(double h);              /* driftchefen i tjänst (Gun-Britt eller Rune) */
typedef struct { Text text; double t0, until; int dec; } ChefSay;
extern ChefSay chef_say;                      /* repliken i kontrollrummet (until <= S.t: ingen) */
void beslut_tom(void);
int har_beslut(const char *nyckel);           /* finns ett beslut som gäller (chefens eller spelarens)? */
int chef_fri(const char *nyckel);             /* får chefen bestämma? (free i chief.js) */
int spelaren_bestammer(const char *nyckel);
void spelaren_valde(const char *nyckel, int inc, int hiss, Text text);
void chef_tillbaka(const char *nyckel);

/* loggen: sort som i JS (log(text, kind)), hiss = korgens färg (-1 = ingen), pid = personen (-1 = ingen) */
enum { LOGG_SYS, LOGG_ALERT, LOGG_CHIEF, LOGG_PERSON, LOGG_CAR, LOGG_PARK, LOGG_MOVE };
#define LOGG_MAX 120
typedef struct { double t, h; int sort, hiss; long pid, nr; Text text, skal; char vem[16]; } Logg;   /* skal/vem: chefens beslut */
void logg(int sort, int hiss, long pid, const char *mall, ...);
void logg_beslut(const char *vem, int hiss, const Text *text, const Text *skal);
const Logg *logg_rad(int i);                  /* 0 = den senaste; 0 om den inte finns */
int logg_radio(const Logg *L);                /* hör raden till driftradion? */
void logg_tom(void);
extern long logg_nr;

#endif
