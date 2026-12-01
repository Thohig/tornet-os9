/* Pixelgrafiken: ritverktygen och huset som stillbild. Ren C utan Toolbox, så att den går att bygga
 * och prova på macOS också. Bilden är 16 bitar (xRRRRRGGGGGBBBBB) som QuickDraws 16-bitars GWorld. */
#ifndef RITA_H
#define RITA_H

#include "huset.h"

/* bildens storlek i pixlar: världen från LAND_X0 till W, och hela höjden */
#define BILD_B ((W - LAND_X0) / PX)
#define BILD_H (H / PX)

/* ritytan: pixlarna och avståndet mellan raderna i byte */
typedef struct { unsigned short *pix; long radbyte; } Rityta;

/* rita hela huset som det ser ut klockan timme (6-30, dygnet börjar kl 06) */
void rita_huset(Rityta *yta, float timme);

#endif
