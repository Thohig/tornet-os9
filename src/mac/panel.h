/* Kontrollpanelen till vänster om bilden (panel.c). */
#ifndef PANEL_H
#define PANEL_H

#include <Windows.h>
#include "../karna/karna.h"

#define PANEL_B 232       /* panelens bredd i punkter */
#define PANEL_KNAPPAR 48

enum { PK_INGEN, PK_PAUS, PK_FART, PK_SPRAK };
typedef struct { Rect r; int handling, arg; } Knapp;
typedef struct { int paus, fart, hiss; long person; } PanelLage;   /* det main.c vet: farten och det som följs */

int panel_init(short hojd);
void panel_rita(WindowPtr win, const PanelLage *L);
int panel_klick(Point p, int *arg);   /* PK_*, arg = knappens värde */

#endif
