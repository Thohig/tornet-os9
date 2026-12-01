/* Kontrollsumman över dygnet (summa.h): siffrorna som heltal och flyttalens bitar, så att minsta skillnad syns. */
#include <stdio.h>
#include <string.h>

#include "karna.h"
#include "summa.h"

static unsigned long blanda(unsigned long h, unsigned long v) { return ((h ^ v) * 0x01000193UL) & 0xFFFFFFFFUL; }

void kontrollsumma(char *ut, int max)
{
	unsigned long h = 0x811c9dc5UL;
	int k, i;
	unsigned char prov[8];
	double ett = 1.0;
	int stor;
	memcpy(prov, &ett, 8);
	stor = prov[0] == 0x3f;   /* big-endian (PowerPC) eller little-endian (macOS på ARM/Intel) */
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		double v[4];
		v[0] = e->pos; v[1] = e->wear; v[2] = e->heat; v[3] = e->kwh;
		for (i = 0; i < 4; i++)
		{
			unsigned char b[8], r[8];
			int j;
			memcpy(b, &v[i], 8);
			for (j = 0; j < 8; j++) r[j] = stor ? b[j] : b[7 - j];
			for (j = 0; j < 8; j++) h = blanda(h, r[j]);
		}
		h = blanda(h, (unsigned long)e->trips);
	}
	h = blanda(h, (unsigned long)S.stats.served);
	h = blanda(h, (unsigned long)S.stats.waitN);
	h = blanda(h, (unsigned long)S.nextId);
	snprintf(ut, max, "%08lx (resor %ld, personer %ld, v\212ntan %.6f, energi %.6f)", h, S.stats.served, S.nextId - 1,
	         S.stats.waitSum, S.stats.energy);
}
