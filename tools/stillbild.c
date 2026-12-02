/* Ritar huset på macOS och skriver bilden som PPM, så att grafiken går att granska utan Mac OS 9.
 *
 *   cc -std=gnu89 -Wall -ffp-contract=off -Isrc -Isrc/karna -o build-host/stillbild tools/stillbild.c src/rita.c src/karna/[a-z]*.c -lm
 *   build-host/stillbild 12 > build-host/huset.ppm      (timmen: 6-30)
 */
#include <stdio.h>
#include <stdlib.h>

#include "rita.h"

int main(int argc, char **argv)
{
	static unsigned short pix[BILD_H][BILD_B];
	Rityta yta;
	int x, y;
	float timme = argc > 1 ? (float)atof(argv[1]) : 12;

	yta.pix = &pix[0][0];
	yta.radbyte = BILD_B * 2; yta.h = BILD_H; yta.cy = 0;
	rita_huset(&yta, timme);

	printf("P6\n%d %d\n255\n", BILD_B, BILD_H);
	for (y = 0; y < BILD_H; y++)
		for (x = 0; x < BILD_B; x++)
		{
			unsigned p = pix[y][x], r = (p >> 10) & 31, g = (p >> 5) & 31, b = p & 31;
			putchar((int)(r << 3 | r >> 2));
			putchar((int)(g << 3 | g >> 2));
			putchar((int)(b << 3 | b >> 2));
		}
	return 0;
}
