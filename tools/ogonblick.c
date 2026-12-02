/* Ritar ett ögonblick ur ett dygn (huset, korgarna, folket och incidenterna) som PPM, för att granska grafiken på macOS.
 *   cc -std=gnu89 -ffp-contract=off -Isrc -Isrc/karna -o build-host/ogonblick tools/ogonblick.c src/rita*.c src/beskriv.c src/karna/[a-z]*.c -lm
 *   build-host/ogonblick 101 8.5 > build-host/ogonblick.ppm            (frö, klockslag; ett lugnt dygn)
 *   build-host/ogonblick 1 15.1 normal > build-host/ogonblick.ppm      (läget: lugn, normal eller kaos)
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
	const char *lage = argc > 3 ? argv[3] : "lugn";
	if (getenv("EN")) sprak_en = 1;   /* EN=1: engelska */
	newSimLage(argc > 1 ? strtoul(argv[1], 0, 10) : 101, strcmp(lage, "normal") == 0 ? LAGE_NORMAL : strcmp(lage, "kaos") == 0 ? LAGE_KAOS : LAGE_LUGN);
	{
		/* BUSS=klockslag skickar Stadsturen, VISNING=klockslag beställer en rundvisning (direkt) */
		int buss = 0, visn = 0;
		while (hour() < h)
		{
			if (getenv("BUSS") && !buss && hour() >= atof(getenv("BUSS"))) { buss = 1; spawnBus(); }
			if (getenv("VISNING") && !visn && hour() >= atof(getenv("VISNING"))) { visn = 1; orderVisning(1); }
			step(DT);
		}
	}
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
	{
		int y0 = argc > 4 ? atoi(argv[4]) : 0, n = argc > 5 ? atoi(argv[5]) : BILD_H - y0;   /* (bara raderna y0 … y0 + n) */
		printf("P6\n%d %d\n255\n", BILD_B, n);
		for (y = y0; y < y0 + n; y++)
		for (x = 0; x < BILD_B; x++)
		{
			unsigned p = pix[y][x], r = (p >> 10) & 31, g = (p >> 5) & 31, b = p & 31;
			putchar((int)(r << 3 | r >> 2)); putchar((int)(g << 3 | g >> 2)); putchar((int)(b << 3 | b >> 2));
		}
	}
	return 0;
}
