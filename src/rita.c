/*
 * Pixelgrafiken: ritverktygen (pixcore.js, pixart.js) och huset som stillbild (pixbuilding.js, pixhall.js).
 *
 * Funktionerna följer JS-versionen rad för rad, så att de går att jämföra: R, box, pill, line, text, blend,
 * light och dark gör samma sak här. X() och Y() räknar om världens koordinater till bildens pixlar, och
 * jr() avrundar som Math.round i JS (halvor uppåt, även för negativa tal).
 *
 * Här ritas det som står still: himlen, stadssiluetten, marken, grunden, fasaden, rampen, schakten,
 * panoramahissens glasrör, bjälklagen, dörrarna och terrassen. Hallarna ändras hela tiden (ljuset, gallren,
 * skärmarna, folket i fönstren) och ritas varje bildruta i rita_hall.c; korgarna och folket i rita_liv.c.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "rita.h"
#include "palett.h"
#include "ritintern.h"

#define INK PAL_ink

Rityta *yta;
static int klipp_x0, klipp_y0, klipp_x1, klipp_y1;

/* ------------------------------------------------------------------ */
/* tal och färger                                                      */
/* ------------------------------------------------------------------ */

/* Math.round i JS */
long jr(double v) { return (long)floor(v + 0.5); }

/* världens x/y till bildens pixlar (hela huset ritas i en bild, så X0 = LAND_X0 och CY = 0) */
int X(double x) { return (int)jr((x - LAND_X0) / PX); }
int Y(double y) { return (int)jr(y / PX) - yta->cy; }

unsigned long blanda(unsigned long a, unsigned long b, double t)
{
	unsigned long ut = 0;
	int k;
	for (k = 16; k >= 0; k -= 8)
	{
		long A = (long)((a >> k) & 0xFF), B = (long)((b >> k) & 0xFF);
		long v = jr(A + (B - A) * t);
		if (v < 0) v = 0;
		if (v > 255) v = 255;
		ut |= (unsigned long)v << k;
	}
	return ut;
}
unsigned long dark(unsigned long c, double k) { return blanda(c, 0x1b1033, k); }
unsigned long light(unsigned long c, double k) { return blanda(c, 0xffffff, k); }

/* 0xRRGGBB till 16 bitar (xRRRRRGGGGGBBBBB) */
unsigned short pk(unsigned long c)
{
	return (unsigned short)((((c >> 19) & 0x1F) << 10) | (((c >> 11) & 0x1F) << 5) | ((c >> 3) & 0x1F));
}
unsigned long upk(unsigned short p)
{
	unsigned long r = (p >> 10) & 0x1F, g = (p >> 5) & 0x1F, b = p & 0x1F;
	return ((r << 3 | r >> 2) << 16) | ((g << 3 | g >> 2) << 8) | (b << 3 | b >> 2);
}

/* ------------------------------------------------------------------ */
/* ritverktygen                                                        */
/* ------------------------------------------------------------------ */

void klipp(int x, int y, int w, int h)
{
	klipp_x0 = x < 0 ? 0 : x;
	klipp_y0 = y < 0 ? 0 : y;
	klipp_x1 = x + w > BILD_B ? BILD_B : x + w;
	klipp_y1 = y + h > yta->h ? yta->h : y + h;
}
void klipp_av(void) { klipp(0, 0, BILD_B, yta->h); }

/* fylld rektangel, alfa 1 = täckande (fillRect med globalAlpha eller en rgba-färg) */
/* Himmelsmasken: varje pixel i stillbilden är himmel (2), stadssiluett (1) eller hus och mark (0). Den märks när
 * stillbilden ritas (markera = värdet som R skriver in) och läses av det som ska ligga bakom huset: solen och
 * stjärnorna ritas bara på himlen och molnen även framför siluetten (maskkrav = lägsta värdet som får ritas på). */
unsigned char rita_maske[BILD_H][BILD_B];
static int markera = -1;
int maskkrav;

static void RA_maskad(long x, long y, long x1, long y1, unsigned long c, double alfa)
{
	long i, j, a = (long)(alfa * 256 + 0.5), cr = (c >> 19) & 31, cg = (c >> 11) & 31, cb = (c >> 3) & 31;
	unsigned short p = pk(c);
	for (j = y; j < y1; j++)
	{
		unsigned short *rad = (unsigned short *)((char *)yta->pix + j * yta->radbyte);
		const unsigned char *m = rita_maske[j + yta->cy];
		for (i = x; i < x1; i++)
		{
			unsigned short q;
			long r, g, b;
			if (m[i] < maskkrav) continue;
			if (a >= 256) { rad[i] = p; continue; }
			q = rad[i]; r = (q >> 10) & 31; g = (q >> 5) & 31; b = q & 31;
			r += ((cr - r) * a) >> 8; g += ((cg - g) * a) >> 8; b += ((cb - b) * a) >> 8;
			rad[i] = (unsigned short)((r << 10) | (g << 5) | b);
		}
	}
}

double rita_alfa = 1;   /* (globalAlpha: det som ritas tonas, t.ex. text som försvinner) */
void RA(long x, long y, long w, long h, unsigned long c, double alfa)
{
	long x1 = x + w, y1 = y + h, i, j;
	unsigned short p = pk(c);
	alfa *= rita_alfa;
	if (x < klipp_x0) x = klipp_x0;
	if (y < klipp_y0) y = klipp_y0;
	if (x1 > klipp_x1) x1 = klipp_x1;
	if (y1 > klipp_y1) y1 = klipp_y1;
	if (x >= x1 || y >= y1) return;
	if (markera >= 0)
		for (j = y; j < y1; j++) memset(&rita_maske[j + yta->cy][x], markera, (size_t)(x1 - x));
	if (maskkrav) { if (alfa > 0) RA_maskad(x, y, x1, y1, c, alfa); return; }
	if (alfa >= 1)
	{
		for (j = y; j < y1; j++)
		{
			unsigned short *rad = (unsigned short *)((char *)yta->pix + j * yta->radbyte);
			for (i = x; i < x1; i++) rad[i] = p;
		}
		return;
	}
	/* genomskinligt: blanda direkt i 5 bitar per kanal med heltal (bara grafik – exaktheten spelar ingen roll,
	 * och flyttalsblandningen per pixel var för långsam för hallarnas kvällsljus) */
	{
		long a = (long)(alfa * 256 + 0.5), cr = (c >> 19) & 31, cg = (c >> 11) & 31, cb = (c >> 3) & 31;
		if (a <= 0) return;
		for (j = y; j < y1; j++)
		{
			unsigned short *rad = (unsigned short *)((char *)yta->pix + j * yta->radbyte);
			for (i = x; i < x1; i++)
			{
				unsigned short q = rad[i];
				long r = (q >> 10) & 31, g = (q >> 5) & 31, b = q & 31;
				r += ((cr - r) * a) >> 8; g += ((cg - g) * a) >> 8; b += ((cb - b) * a) >> 8;
				rad[i] = (unsigned short)((r << 10) | (g << 5) | b);
			}
		}
	}
}
void R(long x, long y, long w, long h, unsigned long c) { RA(x, y, w, h, c, 1); }

void box(long x, long y, long w, long h, unsigned long fill)
{
	R(x, y, w, h, INK);
	R(x + 1, y + 1, w - 2, h - 2, fill);
}
void pill(long x, long y, long w, long h, unsigned long fill)
{
	R(x + 1, y, w - 2, h, INK);
	R(x, y + 1, w, h - 2, INK);
	R(x + 1, y + 1, w - 2, h - 2, fill);
}
void lineA(long x0, long y0, long x1, long y1, unsigned long c, double alfa)
{
	long dx = labs(x1 - x0), dy = -labs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy, e2;
	int n;
	for (n = 0; n < 2000; n++)
	{
		RA(x0, y0, 1, 1, c, alfa);
		if (x0 == x1 && y0 == y1) break;
		e2 = 2 * err;
		if (e2 >= dy) { err += dy; x0 += sx; }
		if (e2 <= dx) { err += dx; y0 += sy; }
	}
}
void line(long x0, long y0, long x1, long y1, unsigned long c) { lineA(x0, y0, x1, y1, c, 1); }

/* ------------------------------------------------------------------ */
/* text i typsnittet 3x5 (Mac Roman)                                   */
/* ------------------------------------------------------------------ */

int text_w(const char *s)
{
	int w = 0, n = 0;
	const unsigned char *p;
	for (p = (const unsigned char *)oversatt_bild(s); *p; p++)
		if (glyfer[*p].w) { w += glyfer[*p].w + 1; n++; }
	return n ? w - 1 : 0;
}

/* glyfernas pixlar, förskjutna (dx, dy) från (x, y) */
static void text_pixlar(long x, long y, const char *s, unsigned long c, int dx, int dy)
{
	const unsigned char *p;
	int i, r;
	for (p = (const unsigned char *)oversatt_bild(s); *p; p++)
	{
		const Glyf *g = &glyfer[*p];
		if (!g->w) continue;
		for (i = 0; i < g->w; i++)
		{
			int bit = 1 << (g->w - 1 - i);
			if (g->acc & bit) R(x + i + dx, y + dy, 1, 1, c);
			for (r = 0; r < 5; r++) if (g->rad[r] & bit) R(x + i + dx, y + 1 + r + dy, 1, 1, c);
		}
		x += g->w + 1;
	}
}


/* rtext(g, str, x, y, color, align, 1, outline); y = överkanten (accentraden). kontur < 0 = ingen */
int rtext(double x, double y, const char *s, unsigned long c, int just, long kontur)
{
	static const int runt[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { -1, -1 }, { 1, -1 }, { -1, 1 } };
	int pad = kontur >= 0 ? 1 : 0, sw = text_w(s), k;
	long ox, oy;
	if (!sw) return 0;
	sw += pad * 2;
	ox = jr(x - (just == MITTEN ? jr(sw / 2.0) : just == HOGER ? sw : 0)) + pad;
	oy = jr(y) + pad;
	if (kontur >= 0) for (k = 0; k < 8; k++) text_pixlar(ox, oy, s, (unsigned long)kontur, runt[k][0], runt[k][1]);
	text_pixlar(ox, oy, s, c, 0, 0);
	return sw;
}

/* textSprite(str, color, scale, outline): texten (med en pixels kontur) förstorad scale gånger */
int rtext_skala(double x, double y, const char *s, unsigned long c, int just, long kontur, int scale)
{
	static signed char cell[16][256];
	int pad = kontur >= 0 ? 1 : 0, w = text_w(s), h = 6, W_ = w + pad * 2, H_ = h + pad * 2, cx = pad, i, r, k;
	long ox, oy, dx;
	const unsigned char *p;
	if (!w || W_ > 256) return 0;
	memset(cell, 0, sizeof(cell));
	for (p = (const unsigned char *)oversatt_bild(s); *p; p++)
	{
		const Glyf *g = &glyfer[*p];
		if (!g->w) continue;
		for (i = 0; i < g->w; i++)
		{
			int bit = 1 << (g->w - 1 - i);
			if (g->acc & bit) cell[pad][cx + i] = 2;
			for (r = 0; r < 5; r++) if (g->rad[r] & bit) cell[pad + 1 + r][cx + i] = 2;
		}
		cx += g->w + 1;
	}
	if (pad)
		for (r = 0; r < H_; r++) for (i = 0; i < W_; i++)
		{
			if (cell[r][i] != 2) continue;
			for (k = 0; k < 8; k++)
			{
				static const int d[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { -1, -1 }, { 1, -1 }, { -1, 1 } };
				int rr = r + d[k][1], ii = i + d[k][0];
				if (rr >= 0 && ii >= 0 && rr < H_ && ii < W_ && cell[rr][ii] == 0) cell[rr][ii] = 1;
			}
		}
	dx = just == MITTEN ? jr(W_ * scale / 2.0) : just == HOGER ? W_ * scale : 0;
	ox = jr(x - dx); oy = jr(y);
	for (r = 0; r < H_; r++) for (i = 0; i < W_; i++)
		if (cell[r][i]) R(ox + i * scale, oy + r * scale, scale, scale, cell[r][i] == 2 ? c : (unsigned long)kontur);
	return W_ * scale;
}

/* plain() i pixart.js: tecken utan glyf tas bort och mellanslag slås ihop */
void plain(const char *s, char *ut, int max)
{
	int n = 0, mell = 0;
	const unsigned char *p;
	for (p = (const unsigned char *)s; *p && n < max - 1; p++)
	{
		if (!glyfer[*p].w) continue;
		if (*p == ' ') { mell = 1; continue; }
		if (mell && n) ut[n++] = ' ';
		mell = 0;
		ut[n++] = (char)*p;
	}
	ut[n] = 0;
}

/* ------------------------------------------------------------------ */
/* små figurer                                                         */
/* ------------------------------------------------------------------ */

/* starSprite(c): en femuddig stjärna 19x19 med kontur */
void stjarna(long px, long py, unsigned long c)
{
	enum { N = 19 };
	static unsigned char inne[N][N];
	static int klar;
	int x, y, i, j;
	if (!klar)
	{
		double pts[10][2];
		for (i = 0; i < 10; i++)
		{
			double a = -M_PI / 2 + i * M_PI / 5, r = (i % 2) ? 5 : 9.5;
			pts[i][0] = 9 + cos(a) * r;
			pts[i][1] = 9.5 + sin(a) * r;
		}
		for (y = 0; y < N; y++) for (x = 0; x < N; x++)
		{
			double qx = x + 0.5, qy = y + 0.5;
			int ins = 0;
			for (i = 0, j = 9; i < 10; j = i++)
			{
				double xi = pts[i][0], yi = pts[i][1], xj = pts[j][0], yj = pts[j][1];
				if (((yi > qy) != (yj > qy)) && qx < (xj - xi) * (qy - yi) / (yj - yi) + xi) ins = !ins;
			}
			inne[y][x] = (unsigned char)ins;
		}
		klar = 1;
	}
	/* konturen: varje tom ruta bredvid en fylld (även utanför rutnätet) */
	for (y = 0; y < N; y++) for (x = 0; x < N; x++)
	{
		static const int nb[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
		int k;
		if (!inne[y][x]) continue;
		for (k = 0; k < 4; k++)
		{
			int nx = x + nb[k][0], ny = y + nb[k][1];
			if (nx < 0 || ny < 0 || nx >= N || ny >= N || !inne[ny][nx]) R(px + 1 + nx, py + 1 + ny, 1, 1, INK);
		}
	}
	for (y = 0; y < N; y++) for (x = 0; x < N; x++)
		if (inne[y][x]) R(px + 1 + x, py + 1 + y, 1, 1, y < 6 ? light(c, 0.25) : c);
}

/* STAIR_ICON: en vit trappa utan kontur */
void trappikon(long x, long y)
{
	static const char *rader[5] = { "....WW", "...WW.", "..WW..", ".WW...", "WW...." };
	int i, j;
	for (j = 0; j < 5; j++) for (i = 0; i < 6; i++) if (rader[j][i] == 'W') R(x + i, y + j, 1, 1, 0xffffff);
}

/* ------------------------------------------------------------------ */
/* husets härledda mått (pixbuilding.js)                               */
/* ------------------------------------------------------------------ */

#define BASE_Y (FLOOR_Y(0) + 6)
#define DECK_Y FLOOR_Y(TOP)
#define UX1 tower_x1[TOP]
#define SEAM_Y FLOOR_Y(SEAM_F)

static int shaft_top(int e) { return FLOOR_Y(hissar[e].topF + 1) + 4; }
static int shaft_bot(int e) { return FLOOR_Y(hissar[e].minF) + 4; }
static int har(unsigned long mask, int f) { return (int)((mask >> f) & 1); }
static int tower_x1_at(int y) { return y < SEAM_Y ? UX1 : BX1; }

/* hissen ovanpå i samma schakt (staplade zoner), annars -1 */
static int stacked_above(int e)
{
	int o;
	for (o = 0; o < HISSAR; o++)
		if (o != e && !hissar[o].facade && hissar[o].x == hissar[e].x && hissar[o].minF == hissar[e].topF + 1) return o;
	return -1;
}

/* schaktkolumnerna (vänsterkant) i ordning, och om en kolumn är en rampkolumn (inget schakt under entrén) */
static int kolumner[HISSAR], antal_kolumner;
static void rakna_kolumner(void)
{
	int e, k, i;
	antal_kolumner = 0;
	for (e = 0; e < HISSAR; e++)
	{
		if (hissar[e].facade) continue;
		for (k = 0; k < antal_kolumner && kolumner[k] != hissar[e].x; k++) ;
		if (k == antal_kolumner) kolumner[antal_kolumner++] = hissar[e].x;
	}
	for (k = 1; k < antal_kolumner; k++)
		for (i = k; i > 0 && kolumner[i - 1] > kolumner[i]; i--) { int t = kolumner[i]; kolumner[i] = kolumner[i - 1]; kolumner[i - 1] = t; }
}
static int rampkolumn(int x)
{
	int e;
	for (e = 0; e < HISSAR; e++) if (!hissar[e].facade && hissar[e].x == x && hissar[e].minF < LOBBY) return 0;
	return 1;
}
static int forsta_rampkolumn(void)
{
	int k;
	for (k = 0; k < antal_kolumner; k++) if (rampkolumn(kolumner[k])) return kolumner[k];
	return -1;
}
/* rampens nedersta våning: understa garaget (garagen är P2 och P1) */
#define RAMP_F 1

/* ------------------------------------------------------------------ */
/* himlen och staden                                                   */
/* ------------------------------------------------------------------ */

double nightness(double h)
{
	h = fmod(fmod(h, 24) + 24, 24);
	if (h < 6.6) return 1;
	if (h < 7.6) return 7.6 - h;
	if (h > 19) return (h - 19) / 0.8 < 1 ? (h - 19) / 0.8 : 1;
	return 0;
}

/* skyAt(h): färgen högst upp och längst ner (mix avrundar som blend) */
static void sky_at(double h, unsigned long *a, unsigned long *b)
{
	int i;
	h = fmod(fmod(h, 24) + 24, 24);
	for (i = 0; i < HIMMEL_PUNKTER - 1; i++)
	{
		const HimmelPunkt *p = &himmel_punkter[i], *q = &himmel_punkter[i + 1];
		if (h >= p->h && h <= q->h)
		{
			double t = (h - p->h) / (q->h - p->h);
			*a = blanda(p->a, q->a, t);
			*b = blanda(p->b, q->b, t);
			return;
		}
	}
	*a = 0x120d2e;
	*b = 0x2a1d55;
}

/* himlen med rastrerad övergång i 14 steg (skyCanvas) */
static void himlen(double timme)
{
	static const int BAYER[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
	enum { N = 14 };
	unsigned long a0, b0, a, b;
	unsigned short steg[N];
	int i, x, y;
	sky_at(timme, &a0, &b0);
	a = blanda(a0, 0x9aa4b0, 0.25);
	b = blanda(b0, 0x9aa4b0, 0.25);
	for (i = 0; i < N; i++) steg[i] = pk(blanda(a, b, (double)i / (N - 1)));
	for (y = 0; y < BILD_H; y++)
	{
		unsigned short *rad = (unsigned short *)((char *)yta->pix + y * yta->radbyte);
		double v = (double)y / (BILD_H - 1) * (N - 1), fr;
		int i0 = (int)floor(v);
		fr = v - i0;
		for (x = 0; x < BILD_B; x++)
		{
			int k = fr * 16 > BAYER[y & 3][x & 3] ? i0 + 1 : i0;
			rad[x] = steg[k < N - 1 ? k : N - 1];
		}
	}
}

/* stadssiluetten: JS slumpar den med Math.random vid varje start; här med en egen fast slump */
static unsigned long slump_s = 20261201;
static double vrand(double a, double b)
{
	slump_s = slump_s * 1103515245UL + 12345UL;
	return a + (b - a) * (double)((slump_s >> 8) & 0xFFFF) / 65536.0;
}
static void stadssiluetten(double n)
{
	unsigned long col = blanda(PAL_city, PAL_cityNight, n);
	double bx = -20;
	slump_s = 20261201;
	while (bx < W + 20)
	{
		double bw = vrand(40, 90), bh = vrand(300, 1200), win = vrand(0, 1);
		long x = X(bx), y = Y(GROUND_Y - bh), w = jr(bw / PX), bot = Y(GROUND_Y), wx, wy;
		bx += bw + vrand(-10, 6);
		if (x > BILD_B || x + w < 0 || bot < 0 || y > BILD_H) continue;
		R(x, y, w, bot - y, dark(col, 0.25));
		R(x + 1, y + 1, w - 2, bot - y - 1, col);
		for (wy = y + 4; wy < bot - 4; wy += 6)
			for (wx = x + 3; wx < x + w - 4; wx += 5)
				if ((((wx + LAND_X0 / PX) * 7 + wy * 13) % 10) / 10.0 < win) RA(wx, wy, 2, 3, 0xffffff, 0.3);
	}
}

/* ------------------------------------------------------------------ */
/* marken och grunden                                                  */
/* ------------------------------------------------------------------ */

static void grunden(void)
{
	long y0 = Y(BASE_Y), bx0 = X(BX0), bx1 = X(BX1), rock = y0 + 22, x, y;
	int i, e, k;
	R(0, rock, BILD_B, BILD_H - rock, 0x6f6c68);
	R(0, rock, BILD_B, 1, 0x4f4c48);
	for (i = 0; i < 40; i++)
	{
		x = X((i * 211) % W);
		y = rock + 4 + (i * 7) % 30;
		if (x > -8 && x < BILD_B) { R(x, y, 5, 1, 0x5d5a56); R(x + 5, y + 1, 3, 1, 0x5d5a56); }
	}
	R(bx0, y0, bx1 - bx0, 4, 0x9c978c);
	R(bx0, y0 + 4, bx1 - bx0, 1, INK);
	for (x = bx0 + 6; x < bx1 - 2; x += 22) { R(x, y0 + 5, 3, rock - y0 + 4, 0x8a857a); R(x + 3, y0 + 5, 1, rock - y0 + 4, 0x6d695f); }
	/* schaktgroparna med buffertar under hissarna som går ner till stationen */
	for (e = 0; e < HISSAR; e++)
	{
		long w = SHAFT_W / PX - 4, bxs[2];
		if (hissar[e].facade || hissar[e].minF != 0) continue;
		x = X(hissar[e].x) + 2;
		if (x > BILD_B || x + w < 0) continue;
		R(x - 1, y0, w + 2, 15, INK);
		R(x, y0, w, 14, 0x2a2f38);
		R(x, y0 + 12, w, 2, 0x3a4150);
		bxs[0] = x + jr(w * 0.25) - 2;
		bxs[1] = x + jr(w * 0.75) - 2;
		for (i = 0; i < 2; i++)
		{
			R(bxs[i], y0 + 5, 5, 7, INK);
			for (k = 0; k < 3; k++) R(bxs[i] + 1, y0 + 6 + k * 2, 3, 1, k % 2 ? 0x1a1a1a : 0xffd23f);
			R(bxs[i], y0 + 4, 5, 1, 0xb8bcc4);
		}
	}
}

static void marken(void)
{
	long gy = Y(GROUND_Y), y, x, ly, py, t0, t1;
	int i;
	R(0, gy + 7, BILD_B, BILD_H, PAL_dirt);
	for (y = Y(GROUND_Y + 50); y < BILD_H; y += 23) R(0, y, BILD_B, 5, PAL_dirtStripe);
	for (i = 0; i < 90; i++)
	{
		long wx = ((long)i * 137) % W, wy = GROUND_Y + 24 + ((long)i * 53) % (H - GROUND_Y - 30);
		R(X(wx), Y(wy), 3, 2, PAL_pebble);
	}
	/* ledningar, avloppsröret och tunnelbanans tunnel */
	ly = Y(GROUND_Y + 22);
	R(0, ly, BILD_B, 1, 0xffd23f);
	R(0, ly + 2, BILD_B, 1, 0x3f7cff);
	R(0, ly + 4, BILD_B, 1, 0xff5d52);
	py = Y(GROUND_Y + 44);
	R(0, py - 1, BILD_B, 9, INK);
	R(0, py, BILD_B, 7, 0x7d786d);
	R(0, py + 1, BILD_B, 1, 0xa8a395);
	R(0, py + 5, BILD_B, 1, 0x5b574e);
	for (x = -((LAND_X0 / PX) % 40); x < BILD_B; x += 40) R(x, py - 1, 2, 9, 0x5b574e);
	t0 = Y(FLOOR_Y(STATION + 1) + 18);
	t1 = Y(FLOOR_Y(STATION) + 2);
	R(0, t0 - 2, BILD_B, t1 - t0 + 4, INK);
	R(0, t0, BILD_B, t1 - t0, 0x1e2430);
	for (x = -((LAND_X0 / PX) % 10); x < BILD_B; x += 10) R(x, t0, 1, t1 - t0, 0x262d3b);
	R(0, t1 - 2, BILD_B, 1, 0x8a909a);
	grunden();
	/* trottoaren */
	R(0, gy, BILD_B, 7, PAL_walk);
	R(0, gy, BILD_B, 1, INK);
	R(0, gy + 7, BILD_B, 1, INK);
	for (x = -((LAND_X0 / PX) % 12); x < BILD_B; x += 12) R(x, gy + 1, 1, 6, PAL_walkLine);
}

/* ------------------------------------------------------------------ */
/* fasaden, rampen och schakten (drawShellStatic)                      */
/* ------------------------------------------------------------------ */

static void tegel(long x0, long y0, long x1, long y1)
{
	long y, x, start;
	if (x1 <= x0 || y1 <= y0) return;
	R(x0, y0, x1 - x0, y1 - y0, PAL_brick);
	start = y0 + ((6 - (y0 % 7) + 7) % 7);
	for (y = start; y < y1; y += 7)
	{
		long off = (y / 7) % 2 ? 6 : 0;
		R(x0, y, x1 - x0, 1, PAL_mortar);
		for (x = x0 + off; x < x1; x += 12) R(x, y - 6 > y0 ? y - 6 : y0, 1, y - y0 < 6 ? y - y0 : 6, PAL_mortar);
	}
}

static void rampband(long xa, long ya, long xb, long yb)
{
	long n = labs(xb - xa), i, s = xb > xa ? 1 : -1;
	for (i = 0; i <= n; i++)
	{
		long xx = xa + s * i, yy = jr(ya + (yb - ya) * ((double)i / n));
		R(xx, yy, 1, 4, 0x8c877c);
		R(xx, yy, 1, 1, 0xb8b2a5);
		R(xx, yy + 4, 1, 1, INK);
		if ((xx + 2) % 6 < 3) R(xx, yy + 2, 1, 1, 0xffe14d);
	}
}

static void rampen(void)
{
	int rx = forsta_rampkolumn();
	long rx0, rx1, top, bot, yE, y1, y0, x;
	if (rx < 0) return;
	rx0 = X(rx - 2);
	rx1 = X(BX1 - 4);
	top = Y(GROUND_Y + 8);
	bot = Y(FLOOR_Y(RAMP_F) - 2);
	yE = Y(GROUND_Y) + 2;
	y1 = Y(SURF(LOBBY - 1));
	y0 = Y(SURF(LOBBY - 2));
	R(rx0, top, rx1 - rx0, bot - top, PAL_basement);
	for (x = rx0 + 6; x < rx1 - 4; x += 28) R(x, top, 4, bot - top, dark(PAL_basement, 0.12));
	rampband(rx1 - 1, yE, rx0 + 18, y1 - 4);
	R(rx0 + 2, y1 - 4, 18, 4, 0x8c877c);
	rampband(rx0 + 18, y1 - 4, rx1 - 1, y0 - 4);
	R(rx1, yE - 1, X(BX1 + 7) - rx1 + 1, Y(GROUND_Y + 40) - yE, 0x2b2f36);
	pill(rx1 - 34, top + 2, 30, 9, PAL_sign);
	rtext(rx1 - 19, top + 3, "GARAGE", 0xffffff, MITTEN, -1);
}

/* tornets utsida: pilastern längs högerkanten och gesimserna vid varje bjälklag */
static void tornfasaden(void)
{
	const unsigned long slab = 0xc9c3b3, skugga = 0x8a8475;
	int f;
	for (f = LOBBY; f < FLOORS; f++)
	{
		long ex = X(tower_x1[f] + 7), yt = Y(FLOOR_Y(f + 1)), yb = Y(FLOOR_Y(f));
		R(ex - 4, yt, 3, yb - yt, slab);
		R(ex - 2, yt, 1, yb - yt, skugga);
		R(ex - 5, yb - 3, 8, 4, INK);
		R(ex - 4, yb - 2, 6, 2, slab);
		R(ex - 4, yb - 2, 6, 1, 0xffffff);
	}
	if (UX1 < BX1)
	{
		long ys = Y(SEAM_Y);
		R(X(UX1 + 7) - 1, ys - 4, X(BX1 + 7) - X(UX1 + 7) + 4, 4, INK);
		R(X(UX1 + 7), ys - 3, X(BX1 + 7) - X(UX1 + 7) + 2, 2, slab);
	}
}

static void panoramaroret(int e)
{
	long x = X(hissar[e].x), t = Y(shaft_top(e) - 8), b = Y(shaft_bot(e)), w = SHAFT_W / PX, y;
	int f, k;
	if (hissar[e].minF < LOBBY)
	{
		/* under gatan: röret går ner genom trottoaren till tunnelbanan */
		long gy = Y(GROUND_Y) + 7, sy, sw;
		static const int genom[2][2] = { { GROUND_Y + 21, 7 }, { GROUND_Y + 43, 11 } };
		R(x - 3, gy, w + 6, b - gy + 2, INK);
		R(x - 2, gy, w + 4, b - gy + 1, 0x2a2620);
		for (y = gy + 4; y < b; y += 9) { R(x - 2, y, 2, 1, 0x4a4338); R(x + w, y + 4, 2, 1, 0x4a4338); }
		for (k = 0; k < 2; k++)
		{
			long cx[2];
			int i;
			cx[0] = x - 4;
			cx[1] = x + w + 1;
			for (i = 0; i < 2; i++)
			{
				R(cx[i], Y(genom[k][0]) - 1, 3, genom[k][1], INK);
				R(cx[i] + 1, Y(genom[k][0]), 1, genom[k][1] - 2, 0xa8a395);
			}
		}
		R(x - 3, b, w + 6, 2, INK);
		R(x - 2, b, w + 4, 1, 0x8a909a);
		sy = Y(FLOOR_Y(hissar[e].minF) - 4) - 46;
		sw = text_w("TILL TAKET") + 6;
		box(x - sw - 2, sy, sw, 9, 0x93379e);
		rtext(x - sw / 2.0 - 2, sy + 2, "TILL TAKET", 0xffffff, MITTEN, -1);
		R(x - sw / 2 - 3, sy - 6, 3, 5, 0xffd23f);
		R(x - sw / 2 - 4, sy - 5, 5, 1, 0xffd23f);
	}
	RA(x + 3, t, w - 6, b - t, 0xbfeaff, 0.22);
	for (f = 0; f <= FLOORS; f++)
	{
		long fx;
		y = Y(FLOOR_Y(f));
		if (y <= t || y >= b) continue;
		R(x + 2, y - 1, w - 4, 2, INK);
		R(x + 2, y - 1, w - 4, 1, PAL_steel);
		lineA(x + 6, y - 4, x + 14, y - 22, 0xffffff, 0.35);
		lineA(x + 10, y - 4, x + 16, y - 16, 0xffffff, 0.25);
		fx = X(tower_x1_at(FLOOR_Y(f) - 1) + 7);
		if (fx < x && (f % 2 == 0 || x - fx < 20)) { R(fx, y - 2, x - fx + 2, 3, INK); R(fx, y - 1, x - fx + 2, 1, PAL_steel); }
	}
	for (k = 0; k < 2; k++)
	{
		long rx = k ? x + w - 4 : x + 2;
		R(rx - 1, t, 4, b - t, INK);
		R(rx, t, 2, b - t, PAL_steel);
	}
	R(x + 1, t - 2, w - 2, 3, INK);
	R(x + 2, t - 1, w - 4, 1, PAL_steel);
	for (f = 0; f < FLOORS; f++)
	{
		long bx;
		if (!har(hissar[e].serves, f)) continue;
		y = Y(FLOOR_Y(f) - 4);
		bx = X(tower_x1[f] + 7);
		box(bx, y - 2, x - bx + 1, 4, PAL_steel);
	}
}

static void fasaden(double nn)
{
	long x0 = X(LAND_X0 - 20), xs = X(SHAFT_X0 - 8), x1 = X(BX1 + 7), xu = X(UX1 + 7);
	long yd = Y(DECK_Y - 4), yr = Y(ROOF_Y - 4), ys = Y(SEAM_Y) - 2, yb = Y(BASE_Y);
	long wx0 = X(SHAFT_X0 - 5), wy0 = Y(ROOF_Y + 4), wy1 = Y(BASE_Y - 6);
	int k, f, e;

	R(x0, yd, xs - x0, yb - yd, INK);
	R(xs, yr, xu - xs + 1, yb - yr, INK);
	R(xs, ys, x1 - xs + 1, yb - ys, INK);
	R(x0, yd + 2, xs - x0, yb - yd - 4, PAL_shell);
	R(xs + 2, yr + 2, xu - xs - 3, yb - yr - 4, PAL_shell);
	R(xs + 2, ys + 2, x1 - xs - 3, yb - ys - 4, PAL_shell);
	tegel(wx0, wy0, X(UX1 - 4), ys + 4);
	tegel(wx0, ys + 4, X(BX1 - 4), wy1);

	/* fönster där inget schakt går */
	for (k = 0; k < antal_kolumner; k++)
	{
		int cx = kolumner[k];
		long x = X(cx);
		for (f = 0; f < FLOORS; f++)
		{
			int upptagen = 0, nw, i;
			long top, bot;
			for (e = 0; e < HISSAR; e++)
				if (!hissar[e].facade && hissar[e].x == cx && f >= hissar[e].minF && f <= hissar[e].topF + 1) upptagen = 1;
			if (upptagen || cx + SHAFT_W > tower_x1[f]) continue;
			top = Y(FLOOR_Y(f + 1) + 6);
			bot = Y(FLOOR_Y(f) - 6);
			if (f < LOBBY)
			{
				if (!rampkolumn(cx) || f < RAMP_F) R(x - 2, top - 1, SHAFT_W / PX + 4, bot - top + 2, PAL_basement);
				continue;
			}
			nw = (SHAFT_W - 6) / 32;
			for (i = 0; i < nw; i++)
			{
				long wx = x + jr(((SHAFT_W - nw * 32 + 6) / 2.0 + i * 32) / PX), wy = top + 11;
				box(wx, wy, 13, 20, blanda(PAL_glass, PAL_glassNight, nn));
				R(wx + 6, wy + 1, 1, 18, INK);
				R(wx + 1, wy + 9, 11, 1, INK);
				RA(wx + 2, wy + 2, 1, 6, 0xffffff, 0.5);
			}
		}
	}
	rampen();
	tornfasaden();

	/* schakten */
	for (e = 0; e < HISSAR; e++)
	{
		long x, t, b, w = SHAFT_W / PX, y;
		if (hissar[e].facade) continue;
		x = X(hissar[e].x);
		t = Y(shaft_top(e));
		b = Y(shaft_bot(e));
		R(x - 2, t, w + 5, b - t, PAL_shaftOuter);
		R(x, t, w, b - t, PAL_shaft);
		R(x + 1, t, 2, b - t, PAL_rail);
		R(x + w - 3, t, 2, b - t, PAL_rail);
		for (y = t; y < b; y += 8) { R(x + 1, y, 2, 1, PAL_railDot); R(x + w - 3, y, 2, 1, PAL_railDot); }
	}
	/* staplade zoner: mellanbjälklaget där låga zonens schakt slutar */
	for (e = 0; e < HISSAR; e++)
	{
		long x, y, w = SHAFT_W / PX, i;
		if (hissar[e].facade || stacked_above(e) < 0) continue;
		x = X(hissar[e].x);
		y = Y(shaft_top(e));
		R(x - 2, y - 1, w + 5, 4, INK);
		R(x - 1, y, w + 3, 2, PAL_slab);
		for (i = 4; i < w - 4; i += 6) R(x + i, y, 3, 1, 0xffe14d);
	}
	for (e = 0; e < HISSAR; e++) if (hissar[e].facade) panoramaroret(e);
}

/* ------------------------------------------------------------------ */
/* bjälklagen, dörrarna och terrassen                                  */
/* ------------------------------------------------------------------ */

static void bjalklagen(void)
{
	int f, e, k, i;
	for (f = 0; f <= FLOORS; f++)
	{
		long y = Y(FLOOR_Y(f)) - 2, a, edge;
		int hal[HISSAR][2], nh = 0;
		if (y < -4 || y > BILD_H + 4) continue;
		for (e = 0; e < HISSAR; e++)
		{
			if (hissar[e].facade || !(hissar[e].minF < f && f <= hissar[e].topF)) continue;
			hal[nh][0] = hissar[e].x;
			hal[nh][1] = hissar[e].x + SHAFT_W;
			nh++;
		}
		for (k = 1; k < nh; k++)
			for (i = k; i > 0 && hal[i - 1][0] > hal[i][0]; i--)
			{
				int t0 = hal[i][0], t1 = hal[i][1];
				hal[i][0] = hal[i - 1][0]; hal[i][1] = hal[i - 1][1];
				hal[i - 1][0] = t0; hal[i - 1][1] = t1;
			}
		edge = f < FLOORS ? tower_x1[f] : 0;
		if (f > 0 && tower_x1[f - 1] > edge) edge = tower_x1[f - 1];
		a = f == FLOORS ? SHAFT_X0 - 8 : LAND_X0 - 20;
		for (k = 0; k <= nh; k++)
		{
			long s0 = a, s1 = k < nh ? hal[k][0] : edge + 7, x, w;
			if (k < nh)
			{
				if (hal[k][1] > a) a = hal[k][1];
				if (s1 <= s0) continue;
			}
			x = X(s0);
			w = X(s1) - x;
			R(x, y, w, 4, INK);
			R(x, y + 1, w, 2, PAL_slab);
			R(x, y + 1, w, 1, PAL_slabHi);
		}
	}
	/* dörrkarmar vid varje hållplats */
	for (e = 0; e < HISSAR; e++)
	{
		if (hissar[e].facade) continue;
		for (f = 0; f < FLOORS; f++)
		{
			long x = X(hissar[e].x) + 1, y = Y(SURF(f) - CAR_H - 3), w = SHAFT_W / PX - 2, h = jr((CAR_H + 3) / (double)PX);
			if (!har(hissar[e].serves, f)) continue;
			R(x, y, w, 1, PAL_frame);
			R(x, y, 1, h, PAL_frame);
			R(x + w - 1, y, 1, h, PAL_frame);
		}
	}
}

/* landningsdörrarna: stängda skjutdörrar vid varje hållplats (dagsljus: ingen mörkning) */
static void dorrarna(void)
{
	const unsigned long C0 = 0x8a909a, C1 = 0xa7adb6, C2 = 0xc8ccd2, C3 = 0x959ba5, C4 = 0x5b6370;
	int e, f, d;
	for (e = 0; e < HISSAR; e++)
	{
		if (hissar[e].facade) continue;
		for (f = 0; f < FLOORS; f++)
		{
			long x = X(hissar[e].x) + 2, w = SHAFT_W / PX - 4, yb = Y(SURF(f)), h = jr(CAR_H / (double)PX) - 1, y = yb - h, half = w >> 1;
			if (!har(hissar[e].serves, f)) continue;
			R(x, y, w, h, C0);
			for (d = 0; d < 2; d++)
			{
				long dx = d ? half : 0;
				R(x + dx + 1, y + 1, half - 2, h - 2, C1);
				R(x + dx + 1, y + 1, half - 2, 1, C2);
				R(x + dx + 1, y + 1, 1, h - 2, C2);
				R(x + dx + 1, y + h - 6, half - 2, 5, C3);
			}
			R(x + half - 1, y, 2, h, C4);
		}
	}
}

/* ------------------------------------------------------------------ */
/* hela bilden                                                         */
/* ------------------------------------------------------------------ */

void rita_huset(Rityta *y, float timme)
{
	double n = nightness(timme);
	yta = y;
	yta->h = BILD_H; yta->cy = 0;
	klipp_av();
	rakna_kolumner();
	himlen(timme);
	memset(rita_maske, 2, sizeof(rita_maske));
	markera = 1;
	stadssiluetten(n);
	markera = 0;
	marken();
	fasaden(floor(n * 32 + 0.5) / 32);
	bjalklagen();
	dorrarna();
	markera = -1;
}
