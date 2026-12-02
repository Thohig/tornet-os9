/*
 * Text i bilden (pixcore.js och pixfolk.js): platsbokningen, så att skyltar, pratbubblor och tankebubblor inte ritas
 * ovanpå varandra (reserve och place), och bubblorna själva. Skyltarna bokar sin plats först, sedan bubblorna en i
 * taget; en bubbla som krockar flyttas uppåt eller ritas inte alls.
 */
#include <string.h>

#include "ritintern.h"
#include "palett.h"
#include "karna/karna.h"

#define INK PAL_ink
#define TAGNA 192

static struct { short x, y, w, h; } tagna[TAGNA];
static int ntagna;

void plats_tom(void) { ntagna = 0; }
void plats_boka(long x, long y, long w, long h)
{
	if (ntagna >= TAGNA) return;
	tagna[ntagna].x = (short)x; tagna[ntagna].y = (short)y; tagna[ntagna].w = (short)w; tagna[ntagna].h = (short)h; ntagna++;
}
static int krock(long x, long y, long w, long h)
{
	int i;
	for (i = 0; i < ntagna; i++)
		if (x < tagna[i].x + tagna[i].w && x + w > tagna[i].x && y < tagna[i].y + tagna[i].h && y + h > tagna[i].y) return 1;
	return 0;
}
/* närmaste lediga y bland stegen (bokas), eller -9999 */
long plats_hitta(long x, long y, long w, long h, const int *steg, int n)
{
	int i;
	for (i = 0; i < n; i++) if (!krock(x, y + steg[i], w, h)) { plats_boka(x, y + steg[i], w, h); return y + steg[i]; }
	return -9999;
}
/* hur bred del av bilden som syns i fönstret (visibleX): fönstret kan vara smalare än bilden */
long rita_synlig = BILD_B;
/* bubblan hålls inom det som syns (keepIn) */
static long inom(long cx, long w)
{
	long x = cx - w / 2;
	if (x > rita_synlig - w - 1) x = rita_synlig - w - 1;
	if (x < 1) x = 1;
	return x;
}

static const int UPP[9] = { 0, -11, -22, -33, -44, -55, -66, -77, -88 };
static const int VALFRI[3] = { 0, -11, -22 };

/* repliken på två rader (bubble2): 1 = den fick plats */
static int bubbla2(const char *s, long cx, long y0, unsigned long fill)
{
	char a[256], b[256];
	int n = (int)strlen(s), i, cut = -1;
	long bw = 100000, w, x, y, h = 15;
	if (n > 255) return 0;
	for (i = 1; i < n; i++)
	{
		long m1, m2;
		if (s[i] != ' ') continue;
		memcpy(a, s, i); a[i] = 0;
		m1 = text_w(a); m2 = text_w(s + i + 1);
		if ((m1 > m2 ? m1 : m2) < bw) { bw = m1 > m2 ? m1 : m2; cut = i; }
	}
	if (cut < 0) return 0;
	memcpy(a, s, cut); a[cut] = 0; strcpy(b, s + cut + 1);
	w = bw + 6 < 260 ? bw + 6 : 260; x = inom(cx, w);
	y = plats_hitta(x, y0 - 6, w, h, UPP, 9);
	if (y == -9999) return 0;
	if (y + h < y0 + 9) R(cx, y + h, 1, y0 + 9 - y - h, INK);
	pill(x, y, w, h, fill);
	rtext(x + 3, y + 1, a, INK, VANSTER, -1);
	rtext(x + 3, y + 8, b, INK, VANSTER, -1);
	R(cx - 1, y0 + 9, 3, 1, INK); R(cx, y0 + 10, 1, 1, INK);
	return 1;
}
/* pratbubbla med en liten pil ner mot den som pratar (bubble); valfri = får utebli om den inte får plats */
void bubbla(const char *s, long cx, long y0, unsigned long fill, int valfri)
{
	long w = text_w(s) + 6, x, y;
	if (w > 260) w = 260;
	x = inom(cx, w);
	y = plats_hitta(x, y0, w, 9, valfri ? VALFRI : UPP, valfri ? 3 : 9);
	if (y == -9999 && (bubbla2(s, cx, y0, fill) || valfri)) return;
	if (y == -9999) { plats_boka(x, y0, w, 9); y = y0; }
	if (y < y0) R(cx, y + 9, 1, y0 - y, INK);
	pill(x, y, w, 9, fill);
	klipp(x + 1, y, w - 2, 9);
	rtext(x + 3, y + 1, s, INK, VANSTER, -1);
	klipp_av();
	R(cx - 1, y0 + 9, 3, 1, INK); R(cx, y0 + 10, 1, 1, INK);
}

/* en persons replik på valt språk: mallen översätts och {n}, {who} eller {0} får värdet */
void replik(char *ut, int max, const char *namn, const char *mall, const char *v)
{
	const char *m = oversatt(mall);
	int k = 0;
	k += snprintf_lite(ut, max, namn);
	if (k < max - 3) { ut[k++] = ':'; ut[k++] = ' '; ut[k++] = '"'; }
	for (; *m && k < max - 2; m++)
	{
		if (*m == '{')
		{
			const char *e = strchr(m, '}');
			if (e)
			{
				/* {1} = andra värdet (åtskilda av \037); värdet översätts för sig */
				char ett[64];
				int nr = m[1] >= '0' && m[1] <= '9' ? m[1] - '0' : 0, j = 0;
				const char *q = v, *o;
				while (nr > 0 && *q) { if (*q++ == '\037') nr--; }
				while (*q && *q != '\037' && j < 63) ett[j++] = *q++;
				ett[j] = 0;
				for (o = oversatt(ett); *o && k < max - 2; o++) ut[k++] = *o;
				m = e;
				continue;
			}
		}
		ut[k++] = *m;
	}
	ut[k++] = '"'; ut[k] = 0;
}
int snprintf_lite(char *ut, int max, const char *s)
{
	int k = 0;
	while (s[k] && k < max - 1) { ut[k] = s[k]; k++; }
	ut[k] = 0;
	return k;
}
