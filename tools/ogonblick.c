/* Ritar ett ögonblick ur ett lugnt dygn (huset, korgarna och folket) som PPM, för att granska grafiken på macOS.
 *   cc -std=gnu89 -ffp-contract=off -Isrc -Isrc/karna -o build-host/ogonblick tools/ogonblick.c src/rita.c src/rita_liv.c src/rita_hall.c src/rita_tak.c src/karna/[a-z]*.c -lm
 *   build-host/ogonblick 101 8.5 > build-host/ogonblick.ppm      (frö, klockslag)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rita.h"
#include "karna/karna.h"

int main(int argc, char **argv)
{
	static unsigned short pix[BILD_H][BILD_B], bak[BILD_H][BILD_B];
	Rityta yta;
	int x, y, k;
	double h = argc > 2 ? atof(argv[2]) : 8.5;
	newSim(argc > 1 ? strtoul(argv[1], 0, 10) : 101);
	while (hour() < h) step(DT);
	yta.pix = &bak[0][0]; yta.radbyte = BILD_B * 2; yta.h = BILD_H; yta.cy = 0;
	rita_huset(&yta, (float)h);
	/* tio sekunder bildrutor, så att fotgängarna hinner komma ut på gatan */
	yta.pix = &pix[0][0];
	for (k = 0; k < 300; k++)
	{
		memcpy(pix, bak, sizeof(pix));
		yta.h = BILD_H; yta.cy = 0;
		step(DT);
		rita_liv(&yta, S.t, DT, -1, -1);
	}
	printf("P6\n%d %d\n255\n", BILD_B, BILD_H);
	for (y = 0; y < BILD_H; y++)
		for (x = 0; x < BILD_B; x++)
		{
			unsigned p = pix[y][x], r = (p >> 10) & 31, g = (p >> 5) & 31, b = p & 31;
			putchar((int)(r << 3 | r >> 2)); putchar((int)(g << 3 | g >> 2)); putchar((int)(b << 3 | b >> 2));
		}
	return 0;
}
