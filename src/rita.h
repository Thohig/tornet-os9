/* Pixelgrafiken: ritverktygen och huset som stillbild. Ren C utan Toolbox, så att den går att bygga
 * och prova på macOS också. Bilden är 16 bitar (xRRRRRGGGGGBBBBB) som QuickDraws 16-bitars GWorld. */
#ifndef RITA_H
#define RITA_H

#include "huset.h"

/* bildens storlek i pixlar: världen från LAND_X0 till W, och hela höjden */
#define BILD_B ((W - LAND_X0) / PX)
#define BILD_H (H / PX)

/* ritytan: pixlarna, avståndet mellan raderna i byte, hur många rader den har och vilken rad i hela bilden
 * som är dess översta (cy; 0 för stillbilden av hela huset) */
typedef struct { unsigned short *pix; long radbyte; int h, cy; } Rityta;

/* rita hela huset som det ser ut klockan timme (6-30, dygnet börjar kl 06) */
void rita_huset(Rityta *yta, float timme);

/* rita det som rör sig (himlen, hallarna, korgarna, folket, taket och gatan) ovanpå ytan; anim = grafikens klocka
 * i sekunder, dt = hur långt simuleringen gick sedan förra bildrutan (moln, fotgängare och snö),
 * follow_hiss / follow_person = det som följs (-1 = inget), markeras med en streckad ram */
void rita_liv(Rityta *yta, double anim, double dt, int follow_hiss, long follow_person);
extern long rita_synlig;
extern int rita_brickor;   /* namnbrickor på alla (tangenten T) */   /* bredden av bilden som syns i fönstret (bubblor och banderoller håller sig inom den) */

/* vad som finns i punkten (wx, wy) i världen: 2 = en person (*person), 1 = en hiss (*hiss), 4 = en våningskorridor
 * (*vaning), 3 = en våning (*vaning), 0 = inget */
int rita_traff(double wx, double wy, int *hiss, long *person, int *vaning);
/* musen över bilden (S.hover och S.hoverDoor i input.js), satt av main.c varje bildruta: personen (-1 = ingen) och
 * korridoren (-1 = ingen); rita_sparad = personen som spåras (S.sel) */
extern long rita_hover_person, rita_sparad;
extern int rita_hover_dorr;
/* porträttet i panelen: personens figur framifrån med kontur (färger, -1 = genomskinligt) */
#define PORTRATT_B 12
#define PORTRATT_H 24
struct Person;
void rita_portratt(struct Person *p, long ut[PORTRATT_H][PORTRATT_B]);

/* var kameran ska titta (världens y) för det som följs; 0 om det inte finns längre */
int folj_y(int hiss, long person, int vaning, double *y);

#endif
