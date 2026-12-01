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
void RA(long x, long y, long w, long h, unsigned long c, double alfa);
void R(long x, long y, long w, long h, unsigned long c);
void box(long x, long y, long w, long h, unsigned long fill);
void pill(long x, long y, long w, long h, unsigned long fill);
void lineA(long x0, long y0, long x1, long y1, unsigned long c, double alfa);
void line(long x0, long y0, long x1, long y1, unsigned long c);
int text_w(const char *s);
int text(double x, double y, const char *s, unsigned long c, int just, long kontur);

#endif
