/* Kontrollpanelen till vänster om bilden (panel.c). */
#ifndef PANEL_H
#define PANEL_H

#include <Windows.h>
#include "../karna/karna.h"

#define PANEL_B 232       /* panelens bredd i punkter */
#define PANEL_KNAPPAR 160

enum { PK_INGEN, PK_PAUS, PK_FART, PK_SPRAK, PK_KORT, PK_VISA_HISS, PK_VISA_VANING, PK_FRAMKALLA, PK_STYRLOGIK, PK_SLUMPEN, PK_CHEF, PK_REGI, PK_NOTIS, PK_GARDAGEN, PK_LJUD, PK_MUSIK, PK_VISNING, PK_KORT_VIK, PK_VY, PK_FILTER, PK_PERSON, PK_INST, PK_GARDAGEN_VISA, PK_HISS, PK_SPOLA, PK_INNE, PK_VANING_TRIG, PK_BESOK, PK_BRANDVAL, PK_KAOS, PK_KAMERA_MED, PK_BIO, PK_BRICKOR, PK_HJALP, PK_SLUTA, PK_KORT_STANG };   /* PK_SLUTA: sluta följa (arg 1 = stäng vyn) */   /* PK_VANING_TRIG: g = typen, arg = våningen */   /* PK_KORT_VIK: fäll ut/ihop informationsrutan nyckel */
enum { VK_JA = 1, VK_NEJ, VK_NASTA, VK_SLUT, VK_FOLJ, VK_IGEN, VK_NU };   /* VK_NU: guiden visar runt nu (visning:now) */   /* PK_VISNING: knappen i rundvisningens block */
typedef struct { Rect r; int handling, arg, g; char nyckel[12]; char tips[240]; } Knapp;   /* tips: verktygstipset, namn\nförklaring (data-hint) */   /* PK_KORT: g och arg till kort_gor */
typedef struct { int paus, fart, hiss, regi, ljud, musik, erbjud, spola, kanSpola, vaning, kamera, kaosArmad, brandval, brickor; long person; } PanelLage;   /* kamera: kameran följer personen (annars spåras hen bara) */   /* det main.c vet: farten och det som följs */

int panel_init(short hojd);
void panel_rita(WindowPtr win, const PanelLage *L);
const Knapp *panel_klick(Point p);    /* knappen under p, eller 0 */
void panel_tips_rita(WindowPtr win, const Knapp *k);   /* verktygstipset under knappen (showTip) */
void panel_gardagen(void);            /* dygnet är slut: spara siffrorna och händelserna till sammanfattningen */
void panel_gardagen_knapp(int arg);
int panel_stang_vy(void);
void panel_kort_stang(const char *nyckel);   /* stäng informationskortet (dismiss) */              /* Esc: stäng vyn som är öppen (1 = det fanns en) */   /* 0 = stäng, 1 = besluten, 2 = alla siffror */
void panel_visa_gardagen(void);
void panel_vy(int v);                /* öppna eller stäng en vy (Register, Logg, Inställningar, Resultat) */
void panel_filter(int f);
int panel_inne(int f, long *ut, int max);   /* de som är inne på våningen f (följ någon därinne) */            /* vyns filter */
void panel_notis_oppna(long id);
void panel_kort_oppna(const char *nyckel);   /* fäll ut eller ihop en informationsruta bland korten */   /* fäll ut eller ihop en informationsruta */

#endif
