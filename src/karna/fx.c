/*
 * Ljudeffekterna i bilden (S.fx i JS): korta ord som stiger uppåt och tonar bort när något händer ("KLONK!",
 * "PLASK!", "VOFF!" …). Simuleringen lägger till dem; grafiken (rita_liv.c) räknar ner dem och tar bort dem.
 * Påverkar aldrig simuleringen.
 */
#include <string.h>

#include "karna.h"

Fx fx_lista[FX_MAX];
int fx_n;

/* x, y i världens koordinater; size > 24 ritas större (som i JS) */
void fx_text(double x, double y, Text t, unsigned long color, double life, int size)
{
	Fx *f;
	if (fx_n >= FX_MAX) { memmove(fx_lista, fx_lista + 1, sizeof(Fx) * (FX_MAX - 1)); fx_n--; }
	f = &fx_lista[fx_n++];
	f->x = x; f->y = y; f->t = t; f->color = color; f->life = life; f->size = size ? size : 22; f->band = -99999;
}
void fx(double x, double y, const char *text, unsigned long color, double life, int size) { fx_text(x, y, Tx(text), color, life, size); }
void fx_tom(void) { fx_n = 0; }
