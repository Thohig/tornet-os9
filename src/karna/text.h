/* Texterna som visas (sv.js och lang.js i JS-versionen): en text är en svensk mall i Mac Roman med {0}, {1} …
 * och värdena. Den översätts när den visas (T_str), så att språket kan bytas när som helst. */
#ifndef TEXT_H
#define TEXT_H

#define TEXT_VARDEN 7
#define TEXT_VARDE 128
typedef struct { const char *mall; char v[TEXT_VARDEN][TEXT_VARDE]; } Text;

extern int sprak_en;                          /* 1 = engelska */
void T_satt(Text *t, const char *mall, ...);  /* värdena är strängar (const char *), så många som mallen har */
const char *T_str(const Text *t);             /* texten på valt språk (en av åtta roterande buffertar) */
const char *oversatt(const char *sv);
const char *oversatt_bild(const char *sv);          /* text i bilden: som oversatt, och skyltar i versaler */               /* en hel text på valt språk (den svenska om mallen saknas) */
const char *taltext(long n);
const char *taltext1(double x);                   /* Math.round(x * 10) / 10 som text (3.4, 4) */                      /* ett tal som text (roterande buffertar) */
const char *vaning_et(int f);                        /* våningens etikett (E, P1, 7 …) */
const char *klocka(double h);                 /* klockslaget hh:mm ur hour() */

#include <stdarg.h>
void T_vsatt(Text *t, const char *mall, va_list ap);
const char *T_in(Text t);                     /* en text som värde i en annan (översätts för sig) */
const char *T_varde(const char *v);           /* ett värde på valt språk: en mall, eller en text ur T_in */
Text Tx(const char *mall, ...);               /* en ny text (som sv`…`) */

/* driftchefens beslut (decide i chief.js): nyckeln (storm, fire, heat3 …), incidenten, hissen (-1), texten,
 * skälet och repliken i kontrollrummet; info = chefen konstaterar något (inget beslut) */
typedef struct { char nyckel[12]; int inc, hiss, info; double t, h; Text text, skal; char vem[16]; } Beslut;
#define BESLUT_MAX 60
void beslut(const char *nyckel, int inc, int hiss, Text text, Text skal, Text say);
void beslut_info(const char *nyckel, int inc, int hiss, Text text, Text skal, Text say);
void beslut_av(const char *who, const char *nyckel, int inc, int hiss, Text text, Text skal, Text say);   /* (o.who: polisens insatsledare) */
const char *chef_say_vem(void);               /* vem repliken är från: who eller driftchefen i tjänst */
const Beslut *beslut_rad(int i);              /* 0 = det senaste */
const Beslut *beslut_nu(const char *nyckel);  /* beslutet som gäller för nyckeln, eller 0 */
void beslut_slut(const char *nyckel);         /* incidenten är över: beslutet gäller inte längre */
const char *chef_namn(double h);              /* driftchefen i tjänst (Gun-Britt eller Rune) */
typedef struct { Text text; double t0, until; int dec; char who[16]; } ChefSay;   /* who: någon annan än chefen (insatsledaren), "" = chefen */
extern ChefSay chef_say;                      /* repliken i kontrollrummet (until <= S.t: ingen) */
void beslut_tom(void);
int har_beslut(const char *nyckel);           /* finns ett beslut som gäller (chefens eller spelarens)? */
int chef_fri(const char *nyckel);             /* får chefen bestämma? (free i chief.js) */
int spelaren_bestammer(const char *nyckel);
void spelaren_valde(const char *nyckel, int inc, int hiss, Text text);
void chef_tillbaka(const char *nyckel);

/* loggen: sort som i JS (log(text, kind)), hiss = korgens färg (-1 = ingen), pid = personen (-1 = ingen) */
enum { LOGG_SYS, LOGG_ALERT, LOGG_CHIEF, LOGG_PERSON, LOGG_CAR, LOGG_PARK, LOGG_MOVE, LOGG_BUTTON, LOGG_ASSIGN, LOGG_REOPT };
#define LOGG_MAX 120
typedef struct { double t, h; int sort, hiss; long pid, nr; Text text, skal; char vem[16]; } Logg;   /* skal/vem: chefens beslut */
void logg(int sort, int hiss, long pid, const char *mall, ...);
void logg_beslut(const char *vem, int hiss, const Text *text, const Text *skal);
const Logg *logg_rad(int i);                  /* 0 = den senaste; 0 om den inte finns */
int logg_radio(const Logg *L);                /* hör raden till driftradion? */
void logg_tom(void);
extern long logg_nr;

/* informationsrutorna (notice i state.js): det som tog slut, med en sammanfattning; kind = INC_* eller NOTIS_* */
enum { NOTIS_DAG = 100, NOTIS_INFO, NOTIS_FLYTT, NOTIS_AMBULANS };   /* (de två sista: bara dygnets händelser) */
#define NOTIS_MAX 8
typedef struct { long id; int kind; Text title, text; double t0; int floor, car; char stangd; int act; long actArg; } Notis;
enum { NA_INGEN, NA_PERSON, NA_SERVICE, NA_GARDAGEN };   /* notisens knapp (act i notice): följ, beställ service, gårdagen */
void notis_knapp(int act, long arg);           /* knappen på notisen som just lades till */
void notis(int kind, Text title, Text text, int floor, int car);
const Notis *notis_rad(int i);                /* 0 = den senaste som inte är stängd; 0 om den inte finns */
void notis_stang(long id);
void notis_tom(void);
/* dygnets händelser till sammanfattningen (dayEvent i state.js) */
#define HANDELSE_MAX 40
typedef struct { double h; int kind; Text title, text; } Handelse;
void dag_handelse(int kind, Text title, Text text);
const Handelse *handelse_rad(int i);          /* i tidsordning; 0 om den inte finns */
void handelse_tom(void);
/* en incident är över: informationsrutan och dygnets händelse (och folk pratar om den, incidentOver) */
void incidentOverT(int type, Text title, Text text, int floor, int car);
/* dagböckerna (pev i people.js): en gemensam ring, filtreras per person när den visas */
#define DAGBOK_MAX 1600
typedef struct { long pid; double h; Text text; } Dagbok;   /* (sparas kompakt; dagbok_rad packar upp en rad) */
struct Person;
void pev(struct Person *p, const char *mall, ...);
const char *pnamn(struct Person *p);          /* namnet och id:t (pn i people.js) */
const Dagbok *dagbok_rad(long pid, int i);    /* personens i:te senaste rad, eller 0 */
void dagbok_tom(void);

#endif
