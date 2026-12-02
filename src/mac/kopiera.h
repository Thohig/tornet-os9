/* Bilden (en offscreen-GWorld i 16 bitar) till fönstret. */
#ifndef KOPIERA_H
#define KOPIERA_H

#include <QDOffscreen.h>

/* Kopierar src ur bilden till dst i fönstret, med srcCopy (förgrunden ska vara svart och bakgrunden vit).
 * Står skärmen i ett annat färgdjup än bilden går det via en mellanbild i skärmens djup: på en G4 med 32 bitar
 * tog CopyBits direkt från 16 till 32 bitar 361 ms per bild, men 16 till 32 bitar i minnet och sedan 32 till 32
 * till fönstret bara 38 ms (docs/steg7.md). Går mellanbilden inte att skapa kopieras det direkt. */
void kopiera_till_fonstret(PixMapHandle bild, const Rect *src, WindowPtr win, const Rect *dst);

#endif
