/*
 * Himlen, taket och gatan, ritade varje bildruta (pixbuilding.js: drawSkyAll, drawStreetPx, drawRampCarsPx,
 * drawDockTrucksPx, drawTerracePx; pixroof.js: drawRoofPx, drawCleanerPx, drawHoistPx, drawHeliPx, drawSnowPx;
 * pixcore.js: SUN, MOON, cloudSprite, wheelSprite, HELI).
 *
 * Solen, månen och stjärnorna ritas bara där stillbilden visar himmel, och molnen även framför stadssiluetten
 * (himmelsmasken i rita.c), så att de hamnar bakom huset som i JS. Stjärnorna, molnen och fotgängarna slumpas
 * med grafikens egen slump, som vrand i JS – den påverkar aldrig simuleringen.
 *
 * Brandbilen, turistbussen, kuppens skåpbil, stormen (regn, blixtar, linor som slår) och gondolen som fastnat
 * kommer med incidenterna i steg 4.
 */
#include <math.h>
#include <string.h>

#include "ritintern.h"
#include "palett.h"
#include "karna/karna.h"

#define INK PAL_ink
#define PERSON_W 12
#define PERSON_H 24
#define UX1 (tower_x1[TOP])
#define SEAM_Y (FLOOR_Y(SEAM_F))
#define PARK_Y (FLOOR_Y(TOP) + 34)
#define WARM_AT 0.8

int liv_bil(int i, double *x, double *slot, int *state, int *farg);
int liv_truck(double *x, int *state);
int liv_heli(double *y, int *state);
int flytt_info(int *state, double *t0, double *t1, double *dockWait, int *floor);
const char *flytt_lass(int st, int nr);
void gondol_info(double *y, int *crew, int *scrub);
int balk_info(double *y, double *t, int *item);
const char *moveItemFigur(int i);

static double klamp(double v, double a, double b) { return v < a ? a : v > b ? b : v; }

/* ---------- grafikens slump (vrand) ---------- */
static unsigned long vs = 1;
static double vrand(double a, double b)
{
	vs = (vs * 1103515245UL + 12345UL) & 0xFFFFFFFFUL;
	return a + (b - a) * (double)((vs >> 8) & 0xFFFF) / 65536.0;
}

/* ---------- rutnätsfigurer med kontur (fromCells) ---------- */
#define MAXCELL 64
static long cell[MAXCELL][MAXCELL];
static void celler_tomma(int w, int h) { int y, x; for (y = 0; y < h; y++) for (x = 0; x < w; x++) cell[y][x] = -1; }
/* figuren i cell[h][w] med övre vänstra hörnet i (px, py), med kontur runtom (pad 1) om kontur >= 0 */
static void rita_celler(long px, long py, int w, int h, long kontur, double alfa)
{
	int x, y, d;
	static const int nb[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
	int pad = kontur >= 0 ? 1 : 0;
	if (pad)
		for (y = 0; y < h; y++) for (x = 0; x < w; x++)
		{
			if (cell[y][x] < 0) continue;
			for (d = 0; d < 4; d++)
			{
				int nx = x + nb[d][0], ny = y + nb[d][1];
				if (nx < 0 || ny < 0 || nx >= w || ny >= h || cell[ny][nx] < 0) RA(px + 1 + nx, py + 1 + ny, 1, 1, (unsigned long)kontur, alfa);
			}
		}
	for (y = 0; y < h; y++) for (x = 0; x < w; x++)
		if (cell[y][x] >= 0) RA(px + pad + x, py + pad + y, 1, 1, (unsigned long)cell[y][x], alfa);
}

/* ---------- himlen ---------- */
typedef struct { double x, y, s, v; } Moln;
typedef struct { double x, y, r; } Stjarna;
static Moln moln[6];
static void moln_bygg(int i, double s);
static Stjarna stjarnor[50];
static int himmel_klar;

static void himmel_init(void)
{
	int i;
	for (i = 0; i < 6; i++) { moln[i].x = i * 190 + vrand(0, 80); moln[i].y = vrand(16, 110); moln[i].s = vrand(0.7, 1.2); moln[i].v = vrand(4, 9); moln_bygg(i, moln[i].s); }
	for (i = 0; i < 50; i++) { stjarnor[i].x = vrand(0, W); stjarnor[i].y = vrand(0, 130); stjarnor[i].r = vrand(0.8, 2); }
	himmel_klar = 1;
}

static void sol(long px, long py)
{
	int x, y;
	celler_tomma(15, 15);
	for (y = 0; y < 15; y++) for (x = 0; x < 15; x++)
	{
		double d = sqrt((double)(x - 7) * (x - 7) + (double)(y - 7) * (y - 7));
		int face = (y == 6 && ((x >= 3 && x <= 6) || (x >= 8 && x <= 11))) || (y == 7 && x == 7)
			|| (y == 10 && x >= 5 && x <= 9) || (y == 9 && (x == 4 || x == 10));
		if (d <= 7.2) cell[y][x] = face ? INK : d > 5.6 ? 0xffb627 : 0xffe14d;
	}
	rita_celler(px, py, 15, 15, INK, 1);
}

static void mane(long px, long py)
{
	int x, y;
	celler_tomma(20, 20);
	for (y = 0; y < 20; y++) for (x = 0; x < 20; x++)
		if (sqrt((x - 9.5) * (x - 9.5) + (y - 9.5) * (y - 9.5)) <= 9.5 && sqrt((x - 14.0) * (x - 14.0) + (y - 6.0) * (y - 6.0)) > 8)
			cell[y][x] = x < 6 ? 0xfff6c9 : 0xefe2a0;
	rita_celler(px, py, 20, 20, INK, 1);
}

/* molnens figurer räknas en gång (som once() i JS): 0 = tomt, 1 = vitt, 2 = skugga, 3 = kontur */
static unsigned char molnfigur[6][MAXCELL][MAXCELL];
static int molnB[6], molnH[6];

static void moln_bygg(int i, double s)
{
	static const double DELAR[4][3] = { { 0, 0, 18 }, { 18, -8, 20 }, { 36, 0, 16 }, { 16, 6, 16 } };
	int w = (int)ceil(76 * s / PX), h = (int)ceil(56 * s / PX), x, y, k, d;
	static const int nb[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
	memset(molnfigur[i], 0, sizeof(molnfigur[i]));
	if (w + 2 > MAXCELL || h + 2 > MAXCELL) { molnB[i] = 0; return; }
	for (y = 0; y < h; y++) for (x = 0; x < w; x++)
		for (k = 0; k < 4; k++)
		{
			double cx = (DELAR[k][0] + 20) * s / PX, cy = (DELAR[k][1] + 30) * s / PX, r = DELAR[k][2] * s / PX;
			if (sqrt((x + 0.5 - cx) * (x + 0.5 - cx) + (y + 0.5 - cy) * (y + 0.5 - cy)) <= r) { molnfigur[i][y + 1][x + 1] = y > h * 0.62 ? 2 : 1; break; }
		}
	for (y = 1; y <= h; y++) for (x = 1; x <= w; x++)
	{
		if (molnfigur[i][y][x] != 1 && molnfigur[i][y][x] != 2) continue;
		for (d = 0; d < 4; d++) if (!molnfigur[i][y + nb[d][1]][x + nb[d][0]]) molnfigur[i][y + nb[d][1]][x + nb[d][0]] = 3;
	}
	molnB[i] = w + 2; molnH[i] = h + 2;
}

static void moln_figur(int i, long px, long py)
{
	static const unsigned long F[4] = { 0, 0xffffff, 0xdfe7f5, INK };
	int x, y;
	if (!molnB[i] || py > yta->h || py + molnH[i] < 0) return;
	for (y = 0; y < molnH[i]; y++) for (x = 0; x < molnB[i]; x++) if (molnfigur[i][y][x]) R(px + x, py + y, 1, 1, F[molnfigur[i][y][x]]);
}

void rita_himmel(double h, double anim, double dt)
{
	double n = nightness(h), tt, w;
	int i;
	if (!himmel_klar) himmel_init();
	w = 1 + windAt() * 5;
	if (Y(160) < 0)   /* (solen, månen, stjärnorna och molnen ligger ovanför y = 160 och syns inte – molnen driver ändå) */
	{
		for (i = 0; i < 6; i++) { moln[i].x += moln[i].v * dt * w; if (moln[i].x > W + 80) moln[i].x = -80; }
		return;
	}
	maskkrav = 2;
	if (n > 0.05)
		for (i = 0; i < 50; i++)
		{
			Stjarna *s = &stjarnor[i];
			int tw = sin(anim * 3 + s->x) > 0.3;
			RA(X(s->x), Y(s->y), 1, 1, 0xffffdc, tw ? n : n * 0.5);
			if (s->r > 1.6 && tw) { RA(X(s->x) - 1, Y(s->y), 3, 1, 0xffffdc, n * 0.6); RA(X(s->x), Y(s->y) - 1, 1, 3, 0xffffdc, n * 0.6); }
		}
	tt = klamp((h - 6.5) / 13, 0, 1);
	if (n < 0.8)
	{
		double sx = W - 40 - tt * (W - 80), sy = 100 - sin(tt * M_PI) * 60;
		int k = (int)floor(anim * 2) % 2;
		for (i = 0; i < 8; i++)
		{
			double a = i * M_PI / 4 + k * M_PI / 8;
			R(X(sx) + jr(cos(a) * 11), Y(sy) + jr(sin(a) * 11), 2, 2, 0xffb627);
		}
		sol(X(sx) - 8, Y(sy) - 8);
	}
	else mane(X(870) - 10, Y(60) - 10);
	maskkrav = 1;
	for (i = 0; i < 6; i++)
	{
		Moln *c = &moln[i];
		c->x += c->v * dt * w;
		if (c->x > W + 80) c->x = -80;
		moln_figur(i, X(c->x) - jr(20 * c->s / PX), Y(c->y) - jr(30 * c->s / PX));
	}
	maskkrav = 0;
}

/* ---------- rampen och lastkajen ---------- */
static const unsigned long CAR_COLORS[8] = { 0xff5d52, 0x36c5d6, 0xffc93c, 0x7c5cff, 0x22c55e, 0xf97316, 0xe11d74, 0x94a3b8 };

static int rampkolumn(void)
{
	int k, e, best = -1;
	for (k = 0; k < HISSAR; k++)
	{
		int x = (int)hissdata[k].shaftX, ok = 1;
		if (hissdata[k].facade) continue;
		for (e = 0; e < HISSAR; e++) if (!hissdata[e].facade && (int)hissdata[e].shaftX == x && hissdata[e].minF < V_LOBBY) ok = 0;
		if (ok && (best < 0 || x < best)) best = x;
	}
	return best;
}

typedef struct { long rx0, rx1, top, bot, yE, y1, y0; } Ramp;
static int rampGeom(Ramp *g)
{
	int col = rampkolumn();
	if (col < 0) return 0;
	g->rx0 = X(col - 2); g->rx1 = X(BX1 - 4); g->top = Y(GROUND_Y + 8); g->bot = Y(FLOOR_Y(1) - 2);
	g->yE = Y(GROUND_Y) + 2; g->y1 = Y(SURF(V_LOBBY - 1)); g->y0 = Y(SURF(V_LOBBY - 2));
	return !(g->top > yta->h || g->bot < 0);
}

static void rampBilar(void)
{
	Ramp g;
	int i, n = 0, state, farg;
	double x, slot;
	if (!rampGeom(&g)) return;
	for (i = 0; liv_bil(i, &x, &slot, &state, &farg) && n < 2; i++)
	{
		double t, u;
		int onFirst;
		long xa, xb, ya, yb, cx, cy;
		if (state != 0 && state != 2) continue;   /* in eller ut */
		n++;
		t = state == 0 ? klamp((x + 140) / (slot + 140), 0, 1) : 1 - klamp((slot - x) / (slot + 170), 0, 1);
		onFirst = t < 0.5 || V_LOBBY < 2; u = onFirst ? t * 2 : (t - 0.5) * 2;
		xa = onFirst ? g.rx1 - 1 : g.rx0 + 18; xb = onFirst ? g.rx0 + 18 : g.rx1 - 1;
		ya = onFirst ? g.yE : g.y1 - 4; yb = onFirst ? g.y1 - 4 : g.y0 - 4;
		cx = jr(xa + (xb - xa) * u); cy = jr(ya + (yb - ya) * u);
		box(cx - 8, cy - 6, 17, 6, CAR_COLORS[farg & 7]); R(cx - 5, cy - 9, 10, 4, INK); R(cx - 4, cy - 8, 8, 3, 0xbfeaff);
		R(cx - 6, cy - 1, 3, 2, INK); R(cx + 4, cy - 1, 3, 2, INK);
	}
}

/* flytt: 0 = leveransbilen, 1 = flyttbilen, 2 = kuppens skåpbil (Fasad & Fönster AB) */
static long dockTruck(long x, long yb, int flytt, int open)
{
	int kupp = flytt == 2;
	unsigned long body = flytt ? 0xf4f1e8 : 0xffd23f;
	long w = flytt == 1 ? 40 : 32, hgt = flytt == 1 ? 15 : 12;
	if (kupp) flytt = 0;
	box(x, yb - hgt - 3, w - 9, hgt, body);
	box(x + w - 10, yb - 12, 10, 9, flytt ? 0xff8c42 : kupp ? 0x5b6b3a : 0xd4a017); R(x + w - 8, yb - 11, 6, 4, 0xbfeaff);
	R(x + 1, yb - 5, w - 2, 2, INK);
	R(x + 3, yb - 4, 5, 4, INK); R(x + 4, yb - 3, 3, 2, 0x5a5a5a);
	R(x + w - 8, yb - 4, 5, 4, INK); R(x + w - 7, yb - 3, 3, 2, 0x5a5a5a);
	if (flytt) { R(x + 2, yb - hgt + 1, w - 13, 3, 0xff8c42); rtext(x + (w - 9) / 2.0, yb - hgt + 5, "FLYTT", 0xff8c42, MITTEN, -1); }
	else if (kupp) { R(x + 2, yb - hgt - 1, w - 13, 1, 0x5b6b3a); rtext(x + (w - 9) / 2.0, yb - hgt + 2, "FASAD", 0x5b6b3a, MITTEN, -1); }
	else { R(x + 2, yb - hgt - 1, w - 13, 1, 0xc81e3a); rtext(x + (w - 9) / 2.0, yb - hgt + 2, "PAKET", INK, MITTEN, -1); }
	if (open) { R(x - 1, yb - hgt - 3, 2, hgt, INK); R(x - 3, yb - hgt - 2, 2, hgt - 2, dark(body, 0.25)); }
	return w;
}

static void dockDraw(Ramp *g, double u, int flytt, int open, double anim)
{
	long px, py;
	u = klamp(u, 0, 1);
	px = jr(g->rx1 + 6 + (g->rx0 + 3 - (g->rx1 + 6)) * u); py = jr(g->yE + (g->y1 - g->yE) * u);
	klipp(g->rx0, g->top, X(BX1 + 7) - g->rx0 + 30, g->bot - g->top);
	dockTruck(px, py, flytt, open && u >= 1);
	if (u < 1 && (long)floor(anim * 4) % 2) R(px - 1, py - 7, 1, 2, 0xff5d52);
	klipp_av();
}

static void lastkajen(double anim)
{
	Ramp g;
	double tx, t0, t1, dw;
	int ts, ms, mf, harT;
	if (!rampGeom(&g) || V_DOCK < 0) return;
	harT = liv_truck(&tx, &ts);
	if (harT) dockDraw(&g, (tx + 260) / 330, 0, ts == 1, anim);
	/* kuppen: skåpbilen (förvarningen: den backar in och blir stående med motorn igång) */
	if (S.heist.finns && S.heist.van != KV_GONE) dockDraw(&g, (S.heist.vanX + 260) / 330, 2, S.heist.van == KV_PARK, anim);
	else if (S.warn.finns && S.warn.type == INC_HEIST) dockDraw(&g, (S.t - S.warn.t0) / 4, 2, 0, anim);
	if (flytt_info(&ms, &t0, &t1, &dw, &mf))
	{
		if (ms == 1) dockDraw(&g, (S.t - t0) / 3 < 1 ? (S.t - t0) / 3 : 1, 1, 1, anim);
		else if (ms == 2 && S.t - t1 < 3) dockDraw(&g, 1 - (S.t - t1) / 3, 1, 0, anim);
		/* (väntar på gatan: lastkajen upptagen – utanför garageöppningen, om gatan är fri) */
		if (ms == 0 && dw > 0 && !S.tour.finns && !(harT && ts != 1) && !(S.heist.finns && S.heist.van != KV_PARK && S.heist.van != KV_GONE)) dockTruck(g.rx1 + 10, g.yE, 1, 0);
	}
}

/* ---------- gatan ---------- */
typedef struct { double x, v, depth; int dir, child; Utseende look; } Gangare;
static Gangare gangare[6];
static int ngangare;
static double gangT;

static const unsigned long SKIN[6] = { 0xffdbb8, 0xf6c48f, 0xd9a066, 0xa8693f, 0x7a4a2a, 0xffe4c8 };
static const unsigned long SHIRT[9] = { 0xff6fb5, 0x4dd2ff, 0x7cf06b, 0xffd23f, 0xff8c42, 0xb388ff, 0x2ec4b6, 0xff5d73, 0xffffff };
static const unsigned long PANTS[6] = { 0x2b2d6e, 0x3a3a3a, 0x6b4f2a, 0x1f6f8b, 0x5a2a6e, 0x2f5d3a };
static const unsigned long HAIR_NAT[6] = { 0x2a1a10, 0x5a3412, 0xd9a441, 0xb8461f, 0x1b1033, 0xe8e8e8 };
static const int ACC6[6] = { 0, 0, 1, 2, 3, 5 };
static long vpick(long n) { return (long)floor(vrand(0, 1) * n); }

static void ellips(long px, long py, int w, int h, unsigned long fill, long kontur, long shade)
{
	int x, y;
	double cx = (w - 1) / 2.0, cy = (h - 1) / 2.0;
	celler_tomma(w, h);
	for (y = 0; y < h; y++) for (x = 0; x < w; x++)
	{
		double dx = (x - cx) / (w / 2.0), dy = (y - cy) / (h / 2.0);
		if (dx * dx + dy * dy <= 1) cell[y][x] = shade >= 0 && dy > 0.35 ? shade : (long)fill;
	}
	rita_celler(px, py, w, h, kontur, 1);
}

/* Stadsturens buss vid hållplatsen (drawBusPx i pixbuilding.js) */
static void bussen(long gy, double n, double anim)
{
	long w = jr(BUS_LEN / PX), hh = 21, x = X(S.tour.x), y = gy + 4 - hh, y0;
	int standing = S.tour.ph != TB_IN && S.tour.ph != TB_OUT && fabs(S.tour.x - BUS_STOP_X) < 1;
	int shake = S.tour.honked && S.tour.ph == TB_BACK && sin(anim * 30) > 0.6, lit = S.power && n > 0.3;
	long wx, k;
	y0 = y - shake;
	box(x, y0, w, hh - 3, 0x008080);
	R(x + 1, y0 + 1, w - 2, 1, light(0x008080, 0.3));
	R(x + 1, y0 + 3, 4, 8, lit ? 0xffe9a8 : 0x9fd3ff); R(x + 1, y0 + 3, 1, 8, 0xffffff);
	for (wx = x + 13; wx + 6 < x + w - 2; wx += 7) R(wx, y0 + 3, 6, 5, lit ? 0xffe9a8 : 0x9fd3ff);
	R(x + 6, y0 + 3, 5, hh - 7, standing ? 0x1b1033 : 0x5fb3c9);
	R(x + 6, y0 + 3, 5, 1, INK);
	R(x + 12, y0 + 10, w - 14, 7, 0xffd23f);
	rtext(x + 12 + jr((w - 14) / 2.0), y0 + 11, "STADSTUREN", INK, MITTEN, -1);
	plats_boka(x + 12, y0 + 10, w - 14, 7);
	for (k = 0; k < 2; k++) { long hx = k ? x + w - 13 : x + 8; R(hx, y0 + hh - 5, 7, 5, INK); R(hx + 2, y0 + hh - 3, 3, 1, 0x7d786d); }
	if (lit) R(x - 2, y0 + hh - 8, 2, 2, 0xfff6a8);
}

static void gatan(double h, double anim, double dt)
{
	long gy = Y(GROUND_Y), sx0 = X(BX1 + 7), sx1 = BILD_B, tx, bx, lx, r;
	double n = nightness(h);
	int i, k;
	static const int TRAD[3][3] = { { -5, -24, 6 }, { 3, -26, 6 }, { -1, -31, 5 } };
	if (gy < -40 || gy - 60 > yta->h) { /* (fotgängarna går ändå) */ }
	else
	{
		tx = X(BX1 + 136);
		R(tx, gy - 14, 2, 14, 0x6b4a2b);
		for (k = 0; k < 3; k++) ellips(tx + TRAD[k][0] - TRAD[k][2] + 1, gy + TRAD[k][1] - TRAD[k][2] + 6, TRAD[k][2] * 2, TRAD[k][2] * 2, 0x389a5c, INK, 0x2f7d4a);
		bx = X(BX1 + 34);
		R(bx, gy - 24, 1, 24, INK); box(bx - 4, gy - 30, 9, 7, 0xffd23f); rtext(bx + 1, gy - 29, "B", INK, MITTEN, -1);
		R(bx + 4, gy - 6, 14, 2, 0x8a6a46); R(bx + 5, gy - 4, 1, 4, INK); R(bx + 16, gy - 4, 1, 4, INK);
		lx = sx1 - 6;
		R(lx, gy - 34, 2, 34, 0x3a3f48); R(lx - 6, gy - 35, 8, 2, 0x3a3f48); R(lx - 7, gy - 33, 4, 2, S.power && n > 0.3 ? 0xffe14d : 0x9aa3ad);
		if (S.power && n > 0.3) for (r = 0; r < 30; r++) { long w = 3 + jr(r * 0.6); RA(lx - 5 - (w >> 1), gy - 31 + r, w, 1, 0xffecaa, 0.1 * n); }
	}
	/* fotgängarna: fler i rusningen, nästan inga på natten (egna utseenden, inga dubbelgångare) */
	if (dt > 0)
	{
		double rate = n > 0.7 ? 0.1 : (h > 7 && h < 9.5) || (h > 16 && h < 18.5) ? 0.9 : 0.4;
		gangT -= dt;
		if (gangT <= 0 && ngangare < 6 && S.npeople)
		{
			Gangare *g = &gangare[ngangare++];
			gangT = vrand(1, 3) / rate;
			g->dir = vrand(0, 1) < 0.5 ? 1 : -1;
			g->look.skin = SKIN[vpick(6)]; g->look.shirt = SHIRT[vpick(9)]; g->look.pants = PANTS[vpick(6)];
			g->look.hair = (int)floor(vrand(0, 6)); g->look.hairC = HAIR_NAT[vpick(6)];
			g->look.tie = vrand(0, 1) < 0.3; g->look.tieC = SHIRT[vpick(9)]; g->look.stripe = vrand(0, 1) < 0.5; g->look.acc = ACC6[vpick(6)];
			g->x = g->dir > 0 ? BX1 - 10 : W + 10; g->v = vrand(24, 40); g->child = vrand(0, 1) < 0.1; g->depth = vrand(0, 3);
		}
		for (i = 0; i < ngangare; i++) gangare[i].x += gangare[i].dir * gangare[i].v * dt;
	}
	for (i = 0, k = 0; i < ngangare; i++) if (!(gangare[i].x < BX1 - 20 || gangare[i].x > W + 20)) gangare[k++] = gangare[i];
	ngangare = k;
	rita_brandbil(gy, dt);   /* (stegen syns uppe vid branden även när gatan är utanför bilden) */
	if (gy < -40 || gy - 60 > yta->h) return;
	if (S.tour.finns) bussen(gy, n, anim);
	klipp(sx0, gy - 40, sx1 - sx0, 48);
	for (i = 0; i < ngangare; i++)
	{
		Gangare *g = &gangare[i];
		int frame = (int)floor(g->x / 6) % 4 & 3;
		rita_utseende(&g->look, X(g->x) - PERSON_W / 2, gy + 3 + jr(g->depth) - PERSON_H, 0, frame, g->dir, 0, g->child);
	}
	klipp_av();
	(void)anim;
}

void rita_gatan_och_rampen(double h, double anim, double dt)
{
	rampBilar();
	lastkajen(anim);
	(void)h; (void)dt;
}

void rita_gatan(double h, double anim, double dt) { gatan(h, anim, dt); }

/* ---------- terrassen ---------- */
static int stackedAbove(int e)
{
	int o;
	for (o = 0; o < HISSAR; o++)
		if (o != e && !hissdata[o].facade && hissdata[o].shaftX == hissdata[e].shaftX && hissdata[o].minF == hissdata[e].topF + 1) return 1;
	return 0;
}

static const unsigned long VAXT[3] = { 0x389a5c, 0x2f7d4a, 0x4caf6a };
static void plant(long x, long y, int i)
{
	int k;
	box(x, y - 9, 9, 7, 0xa65e3a); R(x + 1, y - 9, 7, 1, 0xc27a54);
	for (k = 0; k < 4; k++) R(x - 1 + k * 3, y - 15 + (k % 2) * 2, 4, 6, VAXT[(k + i) % 3]);
	R(x + 3, y - 18, 3, 3, VAXT[(i + 1) % 3]);
}

void rita_terrassen(double h)
{
	long x0, x1, y, x, houses[HISSAR], from;
	long gapA[HISSAR + 1], gapB[HISSAR + 1];
	int nh = 0, ng = 0, k, i;
	if (UX1 >= BX1) return;
	x0 = X(UX1 + 7); x1 = X(BX1 + 7); y = Y(SEAM_Y) - 2;
	if (y < -40 || y > yta->h + 10) return;
	R(x0, y - 2, x1 - x0, 2, 0x94a3b8);
	for (x = x0; x < x1; x += 6) R(x, y - 2, 1, 2, 0x7a889e);
	R(x0 + 1, y - 16, x1 - x0 - 2, 1, INK);
	for (x = x0 + 3; x < x1 - 1; x += 10) R(x, y - 16, 1, 14, INK);
	for (k = 0; k < HISSAR; k++)
	{
		if (hissdata[k].facade || hissdata[k].maxF >= TOP || stackedAbove(k) || hissdata[k].shaftX < UX1) continue;
		houses[nh++] = X(hissdata[k].shaftX + 52);
	}
	for (k = 1; k < nh; k++) for (i = k; i > 0 && houses[i - 1] > houses[i]; i--) { long t = houses[i]; houses[i] = houses[i - 1]; houses[i - 1] = t; }
	from = x0 + 2;
	for (k = 0; k < nh; k++) { gapA[ng] = from; gapB[ng] = houses[k] - 13; ng++; from = houses[k] + 14; }
	gapA[ng] = from; gapB[ng] = x1 - 2; ng++;
	for (i = 0; i < ng; i++)
	{
		long w = gapB[i] - gapA[i];
		if (w >= 30)
		{
			long mx = jr((gapA[i] + gapB[i]) / 2.0);
			R(mx, y - 26, 1, 24, INK);
			box(mx - 10, y - 30, 21, 5, i % 2 ? 0xd4a017 : 0xbd6659); R(mx - 9, y - 30, 19, 1, 0xffffff);
			box(mx - 8, y - 7, 17, 3, 0x8a6a46); R(mx - 7, y - 4, 1, 2, INK); R(mx + 7, y - 4, 1, 2, INK);
			if (w >= 44) { plant(gapA[i] + 1, y, i); plant(gapB[i] - 10, y, i + 1); }
		}
		else if (w >= 10) plant(jr((gapA[i] + gapB[i]) / 2.0) - 4, y, i);
	}
	if (nightness(h) > 0.3 && S.power) for (x = x0 + 6; x < x1 - 4; x += 20) R(x, y - 18, 2, 2, 0xffe14d);
}

/* ---------- taket ---------- */
static void hjul(unsigned long color, int k, long px, long py)
{
	int x, y, i;
	double a0 = (k / 6.0) * (M_PI / 3);
	celler_tomma(15, 15);
	for (y = 0; y < 15; y++) for (x = 0; x < 15; x++)
	{
		double dx = x - 7, dy = y - 7, d = sqrt(dx * dx + dy * dy), a;
		int spoke = 0;
		if (d > 7.2) continue;
		if (d <= 2) { cell[y][x] = (long)color; continue; }
		if (d > 5.8) { cell[y][x] = PAL_wheelRim; continue; }
		a = atan2(dy, dx);
		for (i = 0; i < 3; i++)
		{
			double da = fabs(fmod(fmod(a - a0 - i * M_PI / 3, M_PI) + M_PI * 1.5, M_PI) - M_PI / 2);
			if (da * d < 0.8) spoke = 1;
		}
		cell[y][x] = spoke ? INK : PAL_wheelIn;
	}
	rita_celler(px, py, 15, 15, INK, 1);
}

void rokpuff(long px, long py, int r, double alfa)
{
	int x, y, w = r * 2;
	double c = (w - 1) / 2.0;
	celler_tomma(w, w);
	for (y = 0; y < w; y++) for (x = 0; x < w; x++)
	{
		double dx = (x - c) / (w / 2.0), dy = (y - c) / (w / 2.0);
		if (dx * dx + dy * dy <= 1) cell[y][x] = dy > 0.35 ? 0x4a4058 : 0x5a5068;
	}
	rita_celler(px, py, w, w, -1, alfa);
}

static void maskin(Hiss *e, double cx, double cy, double anim)
{
	int k = (int)floor(fmod(e->distance * 2.2, M_PI / 3) / (M_PI / 3) * 6), i;
	hjul(hissdata[e->id].farg, k, X(cx) - 8, Y(cy) - 8);
	if (e->heat >= WARM_AT * 0.85)
	{
		double kk = (e->heat - WARM_AT * 0.85) / 0.4 < 1 ? (e->heat - WARM_AT * 0.85) / 0.4 : 1;
		RA(X(cx) - 9, Y(cy) + 7, 18, 2, (255UL << 16) | ((unsigned long)jr(140 - kk * 100) << 8) | 40, 0.4 + kk * 0.5);
		for (i = 0; i < 3; i++)
		{
			double t = fmod(anim * 0.8 + i / 3.0, 1);
			rokpuff(X(cx) - 4 + i * 3, Y(cy) - 12 - jr(t * 12), 2 + (int)jr(t * 2), (1 - t) * (0.4 + kk * 0.6));
		}
	}
	if (e->hot)
		for (i = 0; i < 6; i++)
		{
			double t = fmod(anim * 1.2 + i / 6.0, 1);
			RA(X(cx) - 6 + i * 2 + jr(sin(anim * 6 + i) * 1.5), Y(cy) - 10 - jr(t * 10), 1, 2, 0xffdca0, 0.45);
		}
	/* förvarning: motorn brummar ansträngt och börjar glöda */
	if (S.warn.finns && S.warn.type == INC_HEAT && S.warn.car == e->id)
	{
		double k = klamp((S.t - S.warn.t0) / (S.warn.until - S.warn.t0), 0, 1);
		RA(X(cx) - 9, Y(cy) + 7, 18, 2, 0xff8c28, 0.2 + 0.5 * k * (0.6 + 0.4 * sin(anim * 9)));
		if (sin(anim * 5) > 0) etikett("BRUMMM\311", X(cx), Y(cy) - 20, 0xffe9a8, INK, MITTEN);
	}
	if (e->fan)
	{
		long fx = X(cx) + 11, fy = Y(cy) - 3;
		double a = anim * 14;
		box(fx - 4, fy - 4, 9, 9, PAL_steel);
		for (i = 0; i < 3; i++) { double b = a + i * 2.094; R(fx + jr(cos(b) * 2.5), fy + jr(sin(b) * 2.5), 1, 1, INK); }
		R(fx, fy, 1, 1, INK);
	}
}

static void taket(double h, double anim)
{
	double n = nightness(h), w;
	long bx, by, bw, bh, nb, i, ax, fl0, flen;
	int k, ts;
	if (Y(SEAM_Y) < -20 || Y(0) > yta->h) return;   /* (taket och terrassens maskinhus syns inte) */
	box(X(SHAFT_X0 - 8), Y(ROOF_Y - 50), jr((UX1 - SHAFT_X0 + 4) / (double)PX), 24, PAL_machine);
	R(X(SHAFT_X0 - 8) + 1, Y(ROOF_Y - 50) + 1, jr((UX1 - SHAFT_X0 + 4) / (double)PX) - 2, 1, PAL_machineHi);
	rtext(X(SHAFT_X0), Y(ROOF_Y - 50) + 2, "MASKINRUM", INK, VANSTER, -1);
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		double cx = hissdata[k].shaftX + 52;
		if (hissdata[k].facade) { box(X(UX1 + 4), Y(ROOF_Y - 26), jr((cx - UX1 + 2) / PX), 4, PAL_steel); maskin(e, cx, ROOF_Y - 20, anim); continue; }
		if (hissdata[k].maxF >= TOP) { maskin(e, cx, ROOF_Y - 20, anim); continue; }
		if (stackedAbove(k)) continue;
		{
			double y = FLOOR_Y(hissdata[k].topF + 1) + 4;
			box(X(cx) - 11, Y(y - 34), 23, 15, PAL_machine);
			maskin(e, cx, y - 19, anim);
		}
	}
	{
		double sx0 = SHAFT_X0 - 16, sx1 = UX1 + 16;
		R(X(sx0 + 60) - 1, Y(88), 3, Y(ROOF_Y - 50) - Y(88), INK);
		R(X(sx1 - 60) - 1, Y(88), 3, Y(ROOF_Y - 50) - Y(88), INK);
		bx = X(sx0); by = Y(16); bw = X(sx1) - bx; bh = 36;
	}
	box(bx, by, bw, bh, PAL_sign); R(bx + 1, by + 1, bw - 2, 1, PAL_signHi); R(bx + 1, by + bh - 2, bw - 2, 1, PAL_signLo);
	nb = (bw - 12) / 10;
	for (i = 0; i < nb; i++)
	{
		int on = S.power && ((long)floor(anim * 4) + i) % 3 == 0;
		R(bx + 6 + i * 10, by + 3, 2, 2, on ? PAL_bulbOn : PAL_bulbOff);
		R(bx + 6 + i * 10, by + bh - 5, 2, 2, on ? PAL_bulbOn : PAL_bulbOff);
	}
	ts = (int)((bw - 10) / text_w("SKYSKRAPAN"));
	if (ts > 4) ts = 4;
	if (ts < 1) ts = 1;
	rtext_skala(bx + bw / 2.0, by + jr((bh - 5 * ts) / 2.0) - 2 * ts, "SKYSKRAPAN", 0xffffff, MITTEN, INK, ts);
	ax = X(UX1 - 24);
	R(ax, Y(16), 2, Y(ROOF_Y - 50) - Y(16), INK); R(ax - 7, Y(60), 16, 2, INK); R(ax - 5, Y(80), 12, 2, INK);
	w = windAt(); fl0 = Y(40); flen = 5 + jr(w * 16);
	for (i = 0; i < flen; i++)
	{
		long wave = jr(sin(anim * (3 + w * 9) - i * 0.6) * (1.5 - w) * ((double)i / flen) * 2 + (1 - w) * i * 0.5);
		long hh = 4 - (i * 3 / flen);
		R(ax + 2 + i, fl0 + wave, 1, hh > 1 ? hh : 1, i % 6 < 3 ? 0xffe14d : 0x2a5db0);
	}
	{
		int blink = sin(anim * 4) > 0;
		if (blink) RA(ax - 4, Y(20) - 4, 10, 10, 0xff2d55, 0.35 + n * 0.3);
		box(ax - 2, Y(20) - 2, 6, 6, blink ? 0xff2d55 : 0x7a2033);
	}
}

/* ---------- gondolen ---------- */
static void gondolen(double anim)
{
	double gyw, wind;
	int crew, scrub, i;
	long wall = X(UX1 + 7), ay = Y(ROOF_Y - 10), ax0 = wall - 4, ax1 = wall + 26, gx, gw = 22, gy, sway;
	Person *hasse = 0;
	if (!HAS_TOWER) return;
	gondol_info(&gyw, &crew, &scrub);
	wind = S.storm.finns ? windAt() : 0;
	R(ax0, ay - 8, 2, 9, INK); R(ax0, ay - 1, ax1 - ax0 + 2, 3, INK); R(ax0 + 1, ay, ax1 - ax0, 1, PAL_steel);
	sway = jr(sin(anim * 2.6) * wind * 6);   /* (gondolen svajar i stormen, linorna snett från armen) */
	gx = wall + 3 + sway; gy = Y(gyw);
	if (gy < -20 || ay > yta->h + 20) return;
	line(gx + 3 - sway, ay + 2, gx + 3, gy - 12, 0x3a3f4a); line(gx + gw - 4 - sway, ay + 2, gx + gw - 4, gy - 12, 0x3a3f4a);
	if (crew)
		for (i = 0; i < S.npeople; i++)
		{
			Person *p = S.people[i];
			if (p->role == ROLL_FONSTERPUTSARE && p->state == P_OFFICE && p->spot && p->spot->win && p->spot->win != SYNS_HALL) { hasse = p; break; }
		}
	/* vinschen har kärvat (gondol.c): i repet firas Hasse ner bredvid gondolen */
	if (hasse && S.gondola.finns && S.gondola.ph == GO_STUCK && DEF(S.gondola.ropeY))
	{
		long ry = Y(S.gondola.ropeY), rx = gx + gw + 6;
		line(rx, ay + 2, rx, ry - PERSON_H + 2, 0xff8c42);
		rita_person(hasse, rx - PERSON_W / 2, ry - PERSON_H + 1, 1, 0, 1, 2, 0);
	}
	else if (hasse)
	{
		long bob = scrub ? jr(sin(anim * 5)) : 0;
		rita_person(hasse, gx + 4, gy - PERSON_H + 1 + bob, 0, 0, -1, wind > 0.5 ? 1 : 0, sin(anim * 0.9 + hasse->id * 1.7) > 0.985);
		if (scrub && wind < 0.5)
		{
			long sy = gy - 16 + jr(sin(anim * 4) * 6);
			line(gx + 6, gy - 11, wall + 1, sy, 0x8a5a2b); R(wall, sy - 3, 2, 7, INK); R(wall + 1, sy - 2, 1, 5, 0x36c5d6);
			if (sin(anim * 7) > 0.6) R(wall - 2 + jr(vrand(0, 3)), sy + jr(vrand(-8, 8)), 1, 1, 0xffffff);
		}
	}
	if (gondolaStuck()) { box(gx + gw / 2 - 3, gy - 22, 7, 7, 0xffd23f); rtext(gx + gw / 2.0, gy - 21, "!", INK, MITTEN, -1); }
	R(gx, gy - 12, gw, 1, INK); R(gx, gy - 12, 1, 12, INK); R(gx + gw - 1, gy - 12, 1, 12, INK);
	R(gx + gw - 7, gy - 5, 4, 4, INK); R(gx + gw - 6, gy - 4, 2, 3, 0x3f7cff);
	box(gx - 1, gy - 6, gw + 2, 7, PAL_steel);
	rtext(gx + gw / 2.0, gy - 5, "PUTS", INK, MITTEN, -1);
	if (scrub)
		for (i = 0; i < 3; i++)
		{
			double k = fmod(anim * 0.9 + i / 3.0, 1);
			RA(gx + 4 + i * 6, gy + 2 + jr(k * 40), 1, 2, 0x78c8ff, 1 - k);
		}
}

/* ---------- hissbalken, lastluckorna och terrassens lass ---------- */
int balk_halted(void);
static void hissbalken(double anim)
{
	double hy_w, ht;
	int item, fas, ms, mf, f, i;
	double t0, t1, dw;
	long wall = X(UX1 + 7);
	int on = flytt_info(&ms, &t0, &t1, &dw, &mf) && ms == 1;
	if (!HAS_TOWER) return;
	fas = balk_info(&hy_w, &ht, &item);
	for (f = 0; f < V_FLOORS; f++)
	{
		long yy;
		int open;
		if (!(vaningsdata[f].tags & TAG_HATCH)) continue;
		yy = Y(FLOOR_Y(f)) - 1;
		if (yy < -40 || yy > yta->h + 40) continue;
		open = on && mf == f && (fas == 2 || fas == 3 || flytt_lass(4, 0));
		R(wall - 6, yy - 22, 7, 22, INK); R(wall - 5, yy - 21, 5, 21, open ? 0x2b2f36 : 0x8a5a2b);
		if (!open) R(wall - 2, yy - 11, 1, 2, 0xffd23f);
		if (open)
		{
			const char *fig = flytt_lass(4, 0);
			int w, h;
			if (fig && lastfigur_storlek(fig, &w, &h)) rita_lastfigur(fig, wall - 8 - w + 4, yy - h + 1, -1);
		}
	}
	if (on)
	{
		long ty = Y(SEAM_Y) - 2, x = X(BX1) - 30;
		const char *fig;
		for (i = 0; (fig = flytt_lass(6, i)) != 0; i++)
		{
			int w, h;
			if (!lastfigur_storlek(fig, &w, &h)) continue;
			rita_lastfigur(fig, x - w, ty - h + 1, 1);
			x -= w + 3;
		}
		for (i = 0; i < S.npeople; i++)
		{
			Person *p = S.people[i];
			if (p->role == ROLL_LASTARE && p->state == P_OFFICE && p->spot && p->spot->win && p->spot->win != SYNS_HALL)
			{
				rita_person(p, X(BX1) - 22, ty - PERSON_H + 1, 0, 0, 1, 0, 0);
				break;
			}
		}
	}
	if (fas == 0) return;
	{
		long ay = Y(ROOF_Y - 10), bx0 = wall - 6, bx1 = wall + 34, tip, hx, hy, x;
		double out = fas == 1 ? klamp(ht / 4, 0, 1) : fas == 5 && hy_w <= PARK_Y + 1e-6 ? klamp(1 - ht / 4, 0, 1) : 1;
		tip = jr(bx0 + (bx1 - bx0) * out);
		R(bx0, ay - 13, tip - bx0 + 2, 4, INK); R(bx0 + 1, ay - 12, tip - bx0, 2, 0xffd23f);
		for (x = bx0 + 3; x < tip - 2; x += 6) R(x, ay - 12, 2, 2, INK);
		R(tip - 2, ay - 10, 5, 5, INK); R(tip - 1, ay - 9, 3, 3, PAL_steel);
		if (out < 1) return;
		hy = Y(hy_w); hx = tip + jr(sin(anim * 2.1) * (S.storm.finns ? windAt() : 0) * 8);   /* (kroken svänger i blåsten) */
		if (hy < -60 || ay > yta->h + 60) return;
		line(tip - 1, ay - 7, hx - 1, hy - 8, 0x3a3f4a); line(tip + 1, ay - 7, hx + 1, hy - 8, 0x3a3f4a);
		R(hx - 2, hy - 9, 5, 4, INK); R(hx - 1, hy - 8, 3, 2, PAL_steel);
		R(hx, hy - 5, 1, 3, INK); R(hx - 1, hy - 3, 1, 1, INK);
		if (item >= 0)
		{
			const char *fig = moveItemFigur(item);
			int w, h;
			if (fig && lastfigur_storlek(fig, &w, &h))
			{
				long lx = hx - jr(w / 2.0), ly = hy + 2;
				line(hx, hy - 2, lx + 1, ly, 0xff8c42); line(hx, hy - 2, lx + w - 2, ly, 0xff8c42);
				rita_lastfigur(fig, lx, ly, 1);
			}
		}
		if (balk_halted() && sin(anim * 5) > -0.2) etikett(balk_halted() == 3 ? "VINDSTOPP" : "STOPP", hx, hy - 24, 0xff5d52, 0xffffff, MITTEN);
	}
	(void)anim;
}

/* ---------- helikoptern ---------- */
static const char *const HELI[10] = {
	"..................KK......", "..........RRRRRRRRRRR.....", "........RRRRRRRRRRRRRRR...", "TTTTTTTRRRRRRRRRRRRRBBBB..",
	"T......RRRYYYRRRRRRRBBBBB.", ".......RRRRRRRRRRRRRRBBBB.", "........RRRRRRRRRRRRRRRR..", "..........RRRRRRRRRRRR....",
	"...........K.......K......", ".........KKKKKKKKKKKKK....",
};
static void helikoptern(double anim)
{
	double hy;
	int state, x, y, i;
	long px, py, span, bot_y;
	if (!liv_heli(&hy, &state) || V_ROOF < 0) return;
	bot_y = (long)(FLOOR_Y(V_ROOF) - 4);
	px = X(476); py = Y(bot_y - 30 + hy);
	celler_tomma(26, 10);
	for (y = 0; y < 10; y++) for (x = 0; x < 26; x++)
	{
		char c = HELI[y][x];
		cell[y][x] = c == 'R' ? 0xff2d55 : c == 'B' ? 0xbfeaff : c == 'Y' ? 0xffe14d : c == 'T' ? 0x1b1033 : c == 'K' ? INK : -1;
	}
	rita_celler(px - 17, py - 8, 26, 10, INK, 1);
	span = jr(28 * fabs(cos(anim * (state == 1 ? 4 : 25))));
	R(px - span + 2, py - 10, span * 2, 2, INK); R(px - span + 3, py - 10, span * 2 - 2, 1, 0x94a3b8);
	R(px + 2, py - 9, 2, 2, INK);
	rtext(px - 2, py - 2, "VIP", 0xffe14d, VANSTER, INK);
	if (state != 1)
		for (i = 0; i < 4; i++)
		{
			double k = fmod(anim * 2 + i / 4.0, 1);
			long r = jr(15 + k * 25);
			RA(px - r, Y(bot_y) - 2 - i, 4, 1, 0xffffff, 0.6); RA(px + r, Y(bot_y) - 2 - i, 4, 1, 0xffffff, 0.6);
		}
}

/* ---------- snön en kall dag ---------- */
typedef struct { double x, y, v, p; } Flinga;
static Flinga snoflingor[200];
static int nsno;

static int utanfor(double x, double y)
{
	return y < ROOF_Y - 6 || x > BX1 + 8 || (x > UX1 + 8 && y < SEAM_Y - 6) || (y > GROUND_Y + 2 && x > BX1);
}

static void snon(double anim, double dt)
{
	double c = S.weatherCold, w = windAt(), camY = yta->cy * (double)PX, viewH = yta->h * (double)PX;
	int want, i;
	if (c <= 0) { nsno = 0; return; }
	want = (int)jsround(40 + c * 120);
	if (want > 200) want = 200;
	while (nsno < want)
	{
		Flinga *f = &snoflingor[nsno++];
		f->x = vrand(LAND_X0, W); f->y = vrand(camY - 40, camY + viewH); f->v = vrand(18, 40); f->p = vrand(0, 6);
	}
	if (nsno > want) nsno = want;
	for (i = 0; i < nsno; i++)
	{
		Flinga *f = &snoflingor[i];
		f->y += f->v * dt; f->x += (sin(anim + f->p) * 8 + w * 90) * dt;
		if (f->y > camY + viewH + 20 || f->x > W + 10) { f->y = camY - vrand(0, 40); f->x = vrand(LAND_X0 - 100, W); }
		if (utanfor(f->x, f->y)) RA(X(f->x), Y(f->y), 1, 1, 0xffffff, 0.85);
	}
}

void rita_taket_och_skenan(double h, double anim, double dt)
{
	helikoptern(anim);
	snon(anim, dt);
	taket(h, anim);
	gondolen(anim);
	hissbalken(anim);
}
