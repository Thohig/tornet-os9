/* Ljudet (sound.js, score.js, music.js): en egen synt och mixer i ren C. Läser simuleringen men ändrar den aldrig.
 * Mac OS-delen (mac/ljud_mac.c) hämtar färdiga buffertar med ljud_mixa från huvudslingan. */
#ifndef LJUD_H
#define LJUD_H

#define LJUD_SR 22050          /* samplingsfrekvensen (Hz), stereo 16 bitar */

/* det ljudet behöver veta om bilden: kamerans övre kant och höjd (världens y), och hissen man lyssnar på */
typedef struct { double camY, viewH; int lyssna; int paus; } LjudVy;

void ljud_init(void);
void ljud_satt(int ljud, int musik);  /* slå på/av ljudet och musiken */
int ljud_pa(void);
int musik_pa(void);
void ljud_bildruta(const LjudVy *v);  /* varje bildruta: titta efter förändringar, lägg ut toner */
void ljud_mixa(short *ut, int n);     /* n stereoramar, varvat vänster/höger */
double ljud_tid(void);                /* syntens klocka: sekunder som har mixats */
void ljud_rundvisning(int intro, int talar);   /* rundvisningen pågår (Berit nynnar), guiden pratar (musiken sänks) */

#endif
