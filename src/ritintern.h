/* Ritverktygen i rita.c (R, box, text …), för de andra ritfilerna (rita_liv.c). Inte för Toolbox-koden:
 * namnen är korta, som i JS-versionens pixcore.js. */
#ifndef RITINTERN_H
#define RITINTERN_H

#include "rita.h"

extern Rityta *yta;
enum { VANSTER, MITTEN, HOGER };

long jr(double v);
int X(double x);
int Y(double y);
unsigned long blanda(unsigned long a, unsigned long b, double t);
unsigned long dark(unsigned long c, double k);
unsigned long light(unsigned long c, double k);
unsigned short pk(unsigned long c);
unsigned long upk(unsigned short p);
void klipp(int x, int y, int w, int h);
void klipp_av(void);
extern double rita_alfa;   /* globalAlpha: 1 = täckande */
void RA(long x, long y, long w, long h, unsigned long c, double alfa);
void R(long x, long y, long w, long h, unsigned long c);
void box(long x, long y, long w, long h, unsigned long fill);
void pill(long x, long y, long w, long h, unsigned long fill);
void lineA(long x0, long y0, long x1, long y1, unsigned long c, double alfa);
void line(long x0, long y0, long x1, long y1, unsigned long c);
const char *oversatt_bild(const char *sv);   /* karna/text.c: texten på valt språk (tr i pixart.js) */
int text_w(const char *s);
int rtext(double x, double y, const char *s, unsigned long c, int just, long kontur);
void plain(const char *s, char *ut, int max);
int rtext_skala(double x, double y, const char *s, unsigned long c, int just, long kontur, int scale);
void stjarna(long px, long py, unsigned long c);
void trappikon(long x, long y);
double nightness(double h);

extern int maskkrav;
extern unsigned char rita_maske[BILD_H][BILD_B];

/* rita_liv.c */
struct Person;
void rita_person(struct Person *p, long px, long py, int front, int frame, int dir, int mood, int blink);
int led(long x, long y, const char *s, unsigned long c, unsigned long skugga);   /* skugga 0xFFFFFFFF = ingen */
int led_w(const char *s);
void ants(long x, long y, long w, long h, unsigned long c);
void rita_utseende(const void *look, long px, long py, int front, int frame, int dir, int mood, int child);
int lastfigur_storlek(const char *namn, int *w, int *h);
void rita_lastfigur(const char *namn, long x, long y, int dir);

/* rita_hall.c */
void rita_hallar(double timme, double anim);
void rita_rulltrappa(double anim);
void rita_dackskyltar(void);
void rita_displayer(void);
void rita_trappskylt(int f, int glow);

/* rita_tak.c */
void rita_himmel(double timme, double anim, double dt);
void rita_gatan_och_rampen(double timme, double anim, double dt);
void rita_terrassen(double timme);
void rita_taket_och_skenan(double timme, double anim, double dt);
void rita_gatan(double timme, double anim, double dt);
void rokpuff(long px, long py, int r, double alfa);   /* ett rökmoln (PUFF i pixcore.js) */

/* rita_inc.c: incidenterna i bilden */
struct Hiss;
int etikett(const char *s, double cx, long y, unsigned long fill, unsigned long color, int just);
void rita_lagor(long px, long py, int frame);
void rita_brandbil(long gy, double dt);
void rita_inc_hall(int f, long x0, long x1, long top, long bot);
void rita_inc_sent(double timme, double dt);
void rita_inc_boka_skyltar(void);   /* blåljusskyltarna i entrén bokar sin plats före folket */
void rita_inc_korg(struct Hiss *e, long x, long cw, long chh, long yt, long yb);
void rita_inc_boka_korg(struct Hiss *e, long x, long cw, long chh, long yt);   /* korgskyltarnas plats */
void rita_inc_linor(struct Hiss *e, long x, long cw, long st, long yt);
int rita_inc_linor_alla(struct Hiss *e, long x, long cw, long st, long sb, long cwX, long cwY, long yt);
void rita_inc_tid(double anim);
void rita_inc_banderoller(void);

/* rita_text.c: platsbokningen och bubblorna */
void plats_tom(void);
void plats_boka(long x, long y, long w, long h);
long plats_hitta(long x, long y, long w, long h, const int *steg, int n);   /* -9999 = ingen plats */
void bubbla(const char *s, long cx, long y0, unsigned long fill, int valfri);
void replik(char *ut, int max, const char *namn, const char *mall, const char *v);
int snprintf_lite(char *ut, int max, const char *s);
extern long chefX, chefY;   /* rita_hall.c: chefens huvud vid kontrollbordet (-1 = syns inte) */

#endif
