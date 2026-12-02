/*
 * Hallarna (pixhall.js) och våningsdisplayerna (pixbuilding.js), ritade varje bildruta som i JS-versionen:
 * väggen, panelerna och golvet i våningens färg, korridoren med en glimt av rummet (och skuggor som går förbi),
 * gallret när verksamheten har stängt, inredningen, entrén med karuselldörr, reception och godisautomat,
 * rulltrappan till mellanplanet, driftcentralen med en skärm per hiss, personalrummet, perrongen med tåget,
 * pannrummets dörr, skyltarna, destinationsterminalen, kvällsljuset och våningsdisplayerna vid schakten.
 *
 * Brand och vattenläcka (lågor, rök, pölar, larmlampor) kommer med incidenterna i steg 4. Det driftchefen
 * säger rullar som en textremsa i driftcentralens skylt.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ritintern.h"
#include "palett.h"
#include "karna/karna.h"

#define INK PAL_ink
#define PERSON_W 12
#define PERSON_H 24

int crewAlarm(void);
int tag_info(double *x, int *state, double *doors);
int nextTrainMin(void);
int trainIsDone(void);

static double anim;
static int OCC[V_FLOORS], OCC_IN[V_FLOORS];

static double klamp(double v, double a, double b) { return v < a ? a : v > b ? b : v; }
static int tema(int f) { return vaningsdata[f].tema; }
static int floorOpen_(int f, double h) { return floorOpen(f, h); }
static int harTider(int f) { return vaningsdata[f].oppnar >= 0; }

/* hur många som är på varje våning (i hallen, och inne i rummen) – en gång per bildruta */
static void countOcc(void)
{
	int i;
	memset(OCC, 0, sizeof(OCC)); memset(OCC_IN, 0, sizeof(OCC_IN));
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->dead) continue;
		if (p->state != P_RIDE && p->state != P_AWAY && p->state != P_INCAR && p->state != P_ASSEMBLY) OCC[p->floor]++;
		if ((p->state == P_OFFICE && !(p->spot && p->spot->win)) || p->state == P_INSTAIRS) OCC_IN[p->floor]++;
	}
}

/* folk som syns på sin plats i ett fönster (spot.win) */
static int inWindow(Person *p) { return p->state == P_OFFICE && p->spot && p->spot->win && p->spot->win != SYNS_HALL; }
static double winY(Person *p)
{
	const Plats *s = p->spot;
	if (s->win == SYNS_RECEPTION) return SURF(p->floor) - PX * 24;
	return SURF(p->floor) - PX * (PERSON_H + (s->k == PLATS_STAND ? 4 : s->win == SYNS_CONTROL ? -5 : -1));
}
static int sitters(int f, int win, Person **ut)
{
	int i, n = 0;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (!p->dead && p->floor == f && inWindow(p) && p->spot->win == win) ut[n++] = p;
	}
	return n;
}

static const Lastfigur *glimt(int th)
{
	int i;
	const char *namn = tema_namn[th];
	for (i = 0; i < GLIMTAR; i++) if (strcmp(glimtar[i].namn, namn) == 0) return &glimtar[i];
	return 0;
}

/* ---------- kvällsljuset och gallret ---------- */
static int alwaysLit(int th)
{
	return th == TEMA_LOBBY || th == TEMA_APARTMENTS || th == TEMA_GARAGE || th == TEMA_DOCK || th == TEMA_STATION || th == TEMA_SKY;
}
static void nightLight(int f, int th, long x0, long x1, long top, long bot, double n)
{
	long lx, r;
	unsigned long warm;
	double a;
	if (n < 0.05) return;
	RA(x0, top, x1 - x0, bot - top, 0x121646, 0.3 * n);
	if (!S.power || !(OCC[f] > 0 || alwaysLit(th))) return;
	warm = th == TEMA_APARTMENTS ? 0xffd68c : 0xfff0be;
	a = 0.11 * n;
	for (lx = x0 + 40; lx < x1 - 8; lx += 52)
	{
		R(lx - 3, top, 7, 1, INK); R(lx - 2, top + 1, 5, 1, 0xfff3b0);
		for (r = 0; r < bot - top - 5; r++)
		{
			long w = 5 + jr(r * 0.7);
			RA(lx - (w >> 1), top + 2 + r, w, 1, warm, a);
		}
		RA(lx - 14, bot - 4, 29, 1, warm, a * 2);
	}
}

static void closedGate(int f, long cx, long cy, long cw, long ch)
{
	long x, y;
	double o = vaningsdata[f].oppnar;
	char tid[8];
	int hh = (int)floor(o);
	for (x = cx + 1; x < cx + cw; x += 3) R(x, cy, 1, ch, 0x8a909a);
	for (y = cy + 2; y < cy + ch; y += 6) R(cx, y, cw, 1, 0x6b7280);
	tid[0] = (char)('0' + hh / 10); tid[1] = (char)('0' + hh % 10); tid[2] = ':';
	tid[3] = o - hh > 0 ? '3' : '0'; tid[4] = '0'; tid[5] = 0;
	pill(cx - 1, cy + 4, cw + 2, 9, 0xff5d52); rtext(cx + cw / 2.0, cy + 5, "ST\200NGT", 0xffffff, MITTEN, -1);
	pill(cx + 2, cy + 14, cw - 4, 9, 0xffffff); rtext(cx + cw / 2.0, cy + 15, tid, 0xc81e3a, MITTEN, -1);
}

/* glimten av rummet längst in i korridoren, och ibland en skugga som går förbi */
static void glimpse(int f, int th, long ix, long iy, long iw, long ih, double n)
{
	const Lastfigur *L = glimt(th);
	int x, y;
	klipp(ix, iy, iw, ih);
	if (L)
	{
		long gx = ix + jr((iw - L->w) / 2.0), gy = iy + ih - L->h;
		for (y = 0; y < L->h; y++) for (x = 0; x < L->w; x++) if (L->pix[y * L->w + x] >= 0) R(gx + x, gy + y, 1, 1, (unsigned long)L->pix[y * L->w + x]);
	}
	if (th == TEMA_APARTMENTS && n > 0.4) RA(ix, iy, iw, ih, 0x6fa8ff, 0.12 + 0.12 * fabs(sin(anim * 5.3 + f)));
	if (th == TEMA_SERVER && sin(anim * 9 + f) > 0.6) R(ix + 4, iy + ih - 6, 1, 1, 0x7cf06b);
	if (OCC_IN[f] > 0)
	{
		double per = 7 + (f % 3) * 2, t = fmod(anim / per + f * 0.37, 1);
		if (t < 0.45)
		{
			double k = t / 0.45;
			int dir = f % 2 ? 1 : -1;
			long sx = dir > 0 ? ix - 4 + jr(k * (iw + 8)) : ix + iw + 4 - jr(k * (iw + 8)), by = iy + ih - 1, bob = (long)floor(anim * 8) % 2;
			RA(sx - 1, by - 9 - bob, 3, 3, 0x1b1033, 0.55); RA(sx - 2, by - 6 - bob, 5, 6 + bob, 0x1b1033, 0.55);
		}
	}
	klipp_av();
}

/* ---------- inredningen ---------- */
static const unsigned long PICS[6] = { 0xff5d52, 0x3f7cff, 0xffe14d, 0x7cf06b, 0xff4fa3, 0x38d9a9 };
static const unsigned long GRON[3] = { 0x389a5c, 0x2f7d4a, 0x4caf6a };

static void plantPot(long px, long bot, int big)
{
	int k;
	box(px, bot - 9, 7, 6, 0xa65e3a); R(px + 1, bot - 9, 5, 1, 0xc27a54);
	for (k = 0; k < (big ? 4 : 3); k++) R(px - 2 + k * 3, bot - 16 - (big ? 4 : 0) + (k % 2) * 3, 3, 8 + (big ? 3 : 0), GRON[k % 3]);
}

#define BENCH_X0 362
#define BENCH_X1 398
#define BENCH_SEAT 8

static void stationHall(long bot)
{
	long bx = X(BENCH_X0), bw = X(BENCH_X1) - bx, kx, kw, ky, tx, tw, ty;
	int k, r;
	static const unsigned long KIOSK[4] = { 0xf2f2f2, 0xffd23f, 0xf2f2f2, 0xff4fa3 };
	R(bx, bot - BENCH_SEAT - 8, bw, 2, 0x8a6a46); R(bx, bot - BENCH_SEAT - 8, bw, 1, 0xb08a5a);
	R(bx + 2, bot - BENCH_SEAT - 6, 1, 6, 0x6b4a2b); R(bx + bw - 3, bot - BENCH_SEAT - 6, 1, 6, 0x6b4a2b);
	R(bx, bot - BENCH_SEAT, bw, 2, 0xb08a5a); R(bx, bot - BENCH_SEAT + 2, bw, 1, 0x6b4a2b);
	R(bx + 1, bot - BENCH_SEAT + 3, 1, BENCH_SEAT - 3, INK); R(bx + bw - 2, bot - BENCH_SEAT + 3, 1, BENCH_SEAT - 3, INK);
	kx = X(398); kw = X(446) - kx; ky = bot - 26;
	box(kx, ky, kw, 23, 0x3b6ea5);
	for (k = 0; k < kw + 2; k++) R(kx - 1 + k, ky - 3, 1, 3, (k / 3) % 2 ? 0xffffff : 0xc81e3a);
	R(kx - 1, ky - 3, kw + 2, 1, INK);
	R(kx + 1, ky + 1, kw - 2, 7, 0xffffff); rtext(kx + kw / 2.0, ky + 2, "KIOSK", 0xc81e3a, MITTEN, -1); plats_boka(kx, ky, kw, 8);
	R(kx + 2, ky + 9, kw - 4, 7, S.power ? 0xfff3b0 : 0x5a5a5a);
	for (k = 0; k < 4; k++) R(kx + 3 + k * 5, ky + 10 + (k % 2), 4, 5 - (k % 2), KIOSK[k]);
	R(kx - 1, ky + 16, kw + 2, 2, 0x8a6a46); R(kx - 1, ky + 16, kw + 2, 1, 0xb08a5a);
	tx = X(454); tw = X(476) - tx; ty = bot - 29;
	box(tx, ty, tw, 13, 0xffffff); R(tx + 1, ty + 1, tw - 2, 2, 0x2a5db0);
	for (r = 0; r < 4; r++) R(tx + 2, ty + 5 + r * 2, tw - 4 - (r % 2) * 3, 1, 0x5b6b80);
	R(tx + jr(tw / 2.0), ty + 13, 1, bot - 3 - ty - 13, INK);
}

static void hallProps(int f, int th, long top, long bot)
{
	long base, py, wx;
	int k;
	unsigned long c1, c2;
	if (th == TEMA_ROOF) return;
	base = X(DOOR_X) + 60 + (f * 7) % 14;
	if (th == TEMA_STATION) { stationHall(bot); return; }
	if (th == TEMA_GARAGE || th == TEMA_DOCK)
	{
		long px, y, i;
		for (i = 0; i < 2; i++)
		{
			px = base + i * 46;
			R(px, bot - 14, 3, 11, 0xffd23f);
			for (y = bot - 13; y < bot - 3; y += 4) R(px, y, 3, 2, INK);
		}
		box(base + 12, top + 20, 22, 9, PAL_sign); rtext(base + 23, top + 22, th == TEMA_DOCK ? "KAJ" : "P", 0xffffff, MITTEN, -1);
		return;
	}
	py = top + 20; c1 = PICS[f % 6]; c2 = PICS[(f + 2) % 6];
	box(base, py, 16, 11, 0x6b4a2b); R(base + 1, py + 1, 14, 9, 0xfff8e0);
	R(base + 2, py + 6, 12, 3, c1); R(base + 4 + (f % 5), py + 2, 4, 4, c2);
	if (th == TEMA_APARTMENTS)
	{
		for (k = 0; k < 3; k++) { box(base + 22 + k * 7, py + 2, 6, 5, 0x9aa3ad); R(base + 24 + k * 7, py + 3, 2, 1, INK); }
		R(base + 2, bot - 4, 18, 1, 0x8a2a2a);
		plantPot(base + 50, bot, 0);
		return;
	}
	if (th == TEMA_SKY)
	{
		box(base + 22, bot - 10, 26, 7, 0x4695b8); R(base + 22, bot - 13, 26, 4, INK); R(base + 23, bot - 12, 24, 2, 0x5aa9cc);
		plantPot(base + 54, bot, 1);
		return;
	}
	wx = base + 26;
	box(wx, bot - 12, 7, 9, 0xd4d0c8); box(wx + 1, bot - 20, 5, 8, 0xbfeaff); R(wx + 2, bot - 18, 3, 1, 0xffffff); R(wx + 2, bot - 9, 2, 1, 0x3f7cff);
	plantPot(base + 40, bot, (f % 2) == 0);
}

static void lobbyFloor(long x0, long x1, long bot)
{
	long x;
	R(x0, bot - 3, x1 - x0, 3, 0xd4d0c8);
	for (x = x0; x < x1; x += 4) R(x, bot - 3 + ((x - x0) / 4) % 2, 4, 1, 0x8a8475);
	R(x0, bot - 3, x1 - x0, 1, 0xffffff);
}

static void revolvingDoor(long cx, long cy, long cw, long ch, double h)
{
	double n = nightness(h), a;
	int frost = (int)jsround(S.weatherCold * 6), k, busy = 0, i;
	R(cx, cy, cw, ch, blanda(0xbfe3f2, 0x26324a, n));
	R(cx, cy + ch - 6, cw, 6, blanda(0xc0c0c0, 0x4a5060, n));
	if (n > 0.4) { R(cx + cw - 6, cy + 4, 1, ch - 10, INK); R(cx + cw - 8, cy + 3, 5, 2, 0xffe14d); }
	for (k = 0; k < frost; k++)
	{
		RA(cx + k, cy, frost - k, 1, 0xffffff, 0.7); RA(cx + cw - frost + k, cy + k, frost - k, 1, 0xffffff, 0.7);
		RA(cx, cy + ch - 7 - k, frost - k, 1, 0xffffff, 0.55);
	}
	for (i = 0; i < S.npeople; i++)
		if (S.people[i]->floor == V_LOBBY && (S.people[i]->state == P_EXITING || S.people[i]->state == P_TOQUEUE)) { busy = 1; break; }
	a = fmod(busy ? anim * 2.2 : 0, M_PI / 2);
	for (k = 0; k < 4; k++)
	{
		double c = cos(a + k * M_PI / 2);
		long wx = cx + cw / 2 + jr(c * (cw / 2.0 - 3));
		if (sin(a + k * M_PI / 2) < 0) continue;
		R(wx, cy + 1, 1, ch - 2, 0x606878); RA(wx + 1, cy + 1, 1, ch - 2, 0xffffff, 0.5);
	}
	R(cx + cw / 2, cy, 1, ch, INK);
	R(cx, cy, cw, 2, PAL_steel); R(cx, cy + ch - 1, cw, 1, PAL_steel);
	lineA(cx + 3, cy + ch - 4, cx + 9, cy + 4, 0xffffff, 0.55);
}

static void lobbyProps(long top, long bot)
{
	long dx = X(DOOR_X) + 46, vx, lx, k;
	Person *rec[8], *berit = 0;
	int nrec = sitters(V_LOBBY, SYNS_RECEPTION, rec), i;
	static const unsigned long GODIS[3] = { 0xffd23f, 0x7cf06b, 0xff4fa3 };
	if (nrec) rita_person(rec[0], X(rec[0]->spot->x) - PERSON_W / 2, Y(winY(rec[0])), 1, 0, 1, 0, sin(anim * 0.9 + rec[0]->id * 1.7) > 0.985);
	vx = dx + 24;
	box(vx, bot - 22, 9, 19, 0xc81e3a); R(vx + 1, bot - 21, 7, 9, 0xbfeaff);
	for (k = 0; k < 3; k++) R(vx + 2 + k * 2, bot - 20 + (k % 2) * 3, 1, 2, GODIS[k]);
	R(vx + 2, bot - 9, 5, 2, INK); R(vx + 6, bot - 15, 1, 1, S.power ? 0x7cf06b : 0x3a3f48);
	box(dx, bot - 14, 20, 11, 0x8a6a46); R(dx + 1, bot - 13, 18, 1, 0xb08a5a); R(dx + 2, bot - 9, 16, 1, 0x6b4a2b);
	box(dx + 12, bot - 19, 6, 5, 0xd4d0c8); R(dx + 13, bot - 18, 4, 3, S.power ? 0x38d9a9 : 0x2b2f36);
	R(dx + 3, bot - 16, 3, 2, 0xffe14d);
	if (!nrec)
		for (i = 0; i < S.npeople; i++) if (S.people[i]->role == ROLL_RECEPTIONIST && !S.people[i]->dead) { berit = S.people[i]; break; }
	if (berit && berit->onBreak)
	{
		int lunch = berit->breakWhy && (strstr(berit->breakWhy, "Lunch") || strstr(berit->breakWhy, "lunch"));
		pill(dx, bot - 21, 21, 8, 0xffffff); rtext(dx + 10, bot - 20, lunch ? "LUNCH" : "FIKA", 0xc81e3a, MITTEN, -1);
	}
	plats_boka(dx, bot - 22, 20, 19);
	box(dx - 10, bot - 9, 7, 6, 0xa65e3a);
	for (k = 0; k < 3; k++) R(dx - 11 + k * 3, bot - 15 + (k % 2) * 2, 3, 6, GRON[k]);
	lx = X(DOOR_X) + 56;
	R(lx, top, 1, 5, INK); R(lx - 5, top + 5, 11, 1, 0xd4a017);
	for (k = -4; k <= 4; k += 4) R(lx + k, top + 6, 1, 2, S.power ? 0xfff3b0 : 0x5a5a5a);
}

/* ---------- pannrummet ---------- */
static void boilerBox(long *dx, long *dw)
{
	long w = text_w("PANNA") + 4, a;
	if (w < 22) w = 22;
	a = jr(X(K_BOILER_X) - w / 2.0);
	if (a < X(DOOR_X) + 19 + 33 + 3) a = X(DOOR_X) + 19 + 33 + 3;
	*dx = a; *dw = w;
}
static void boilerDoor(long top, long bot)
{
	long dx, dw, dh, dy, x, wx, wy;
	boilerBox(&dx, &dw);
	dh = bot - top - 21 < 26 ? bot - top - 21 : 26; dy = bot - 3 - dh;
	R(dx - 2, dy - 4, dw + 4, 2, 0x8a6a46); R(dx - 2, dy - 4, dw + 4, 1, 0xb08a5a);
	box(dx, dy, dw, dh, 0x7a828c); R(dx + 1, dy + 1, dw - 2, 1, 0x9aa3ad);
	R(dx + dw - 5, dy + dh / 2, 2, 2, 0xffd23f);
	for (x = dx + 1; x < dx + dw - 1; x++) R(x, dy + dh - 4, 1, 3, ((x - dx) / 2) % 2 ? INK : 0xffd23f);
	R(dx + 1, dy + 3, dw - 2, 7, 0xffffff); rtext(dx + dw / 2.0, dy + 4, "PANNA", INK, MITTEN, -1);
	wx = dx + 2; wy = dy + dh - 10;   /* (ratten är röd när huvudkranen är stängd – vattenläckan) */
	{
		int shut = S.leak.finns && S.leak.shut;
		box(wx - 2, wy - 2, 6, 6, shut ? 0xc0392b : 0x5a2a2a); R(wx, wy, 2, 2, shut ? 0xff6b5a : 0x8a3a3a);
	}
	plats_boka(dx, dy, dw, 12);
}

/* ---------- driftcentralen ---------- */
static const Plats *postSpot(int f, int post)
{
	int i;
	for (i = 0; i < platser[f].n; i++) if (platser[f].p[i].post == post) return &platser[f].p[i];
	return 0;
}
static int chefPaRast(void)
{
	int i;
	for (i = 0; i < S.npeople; i++)
	{
		Person *q = S.people[i];
		if (q->role == ROLL_DRIFTCHEF && !q->dead && q->onBreak) return 1;
	}
	return 0;
}

static void controlRoom(long top, long bot)
{
	long wx, ww, wy, wh, lx, mw, my, mh, mx0, dy, px, qx, tx, ty, bdx, bdw;
	int power = S.power, alarmed = crewAlarm(), blink = (long)floor(anim * 3) % 2 == 0, k, i, nhere;
	const Plats *desk = postSpot(V_CONTROL, POST_CHIEF), *prod = postSpot(V_CONTROL, POST_PRODUCER);
	Person *here[16], *P = 0, *Q = 0;
	static const unsigned long LAMPOR[3] = { 0x7cf06b, 0xffe14d, 0xff5d52 };
	wx = X(DOOR_X) + 76;
	if (V_CONTROL == V_DOCK) { boilerBox(&bdx, &bdw); if (bdx + bdw + 3 > wx) wx = bdx + bdw + 3; }
	ww = X(INNER_X1) - 14 - wx < 108 ? X(INNER_X1) - 14 - wx : 108;
	wy = top + 18; wh = bot - 3 - wy;
	if (ww < 50 || !desk) return;
	box(wx - 2, wy - 2, ww + 4, wh + 3, PAL_steel);
	R(wx, wy, ww, wh, power ? 0x1d2433 : 0x0d1018);
	/* skylten i fönstrets överkant: när chefen säger något rullar det som en textremsa */
	{
		int say = S.chiefOn && chef_say.until > S.t;
		R(wx, wy, ww, 7, say ? 0x000000 : 0x000080);
		klipp((int)wx + 1, (int)wy, (int)ww - 9, 7);
		if (say)
		{
			char stor[300], str[300];
			long tw, room = ww - 10, off;
			int j;
			snprintf(stor, sizeof(stor), "%s", T_str(&chef_say.text));
			for (j = 0; stor[j]; j++)
			{
				unsigned char c = (unsigned char)stor[j];
				stor[j] = (char)(c >= 'a' && c <= 'z' ? c - 32 : c == 0x8C ? 0x81 : c == 0x8A ? 0x80 : c == 0x9A ? 0x85 : c == 0x8E ? 0x83 : c);
			}
			plain(stor, str, sizeof(str));
			tw = text_w(str);
			off = tw <= room ? 0 : (long)floor(fmod((S.t - chef_say.t0) * 22, (double)(tw + 24))) - 12;
			rtext(wx + 2 - (off > 0 ? off : 0), wy + 1, str, chef_say.dec ? 0xffd23f : 0x7dff9a, VANSTER, -1);
		}
		else rtext(wx + 3, wy + 1, "DRIFTCENTRAL", 0xffffff, VANSTER, -1);
		klipp_av();
	}
	plats_boka(wx - 2, wy - 2, ww + 4, 9);
	lx = wx + ww - 6;
	if (alarmed)
	{
		double sp = sin(anim * 9);
		box(lx, wy + 1, 4, 4, sp > 0 ? 0xff2d55 : 0x7a2033);
		if (sp > 0.2) RA(wx, wy + 6, ww, wh - 6, 0xff2d55, 0.14);
	}
	else box(lx, wy + 1, 4, 4, 0x4a2a33);
	mw = (ww - 6) / HISSAR - 1;
	if (mw > 12) mw = 12;
	if (mw < 6) mw = 6;
	my = wy + 9; mh = 10;
	mx0 = wx + jr((ww - HISSAR * (mw + 1)) / 2.0);
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		long x = mx0 + k * (mw + 1), cx, ddy;
		int bad = e->mode == M_BROKEN || e->mode == M_SNAPPED || e->mode == M_DEAD;
		double kk;
		unsigned long dot;
		box(x, my, mw, mh, 0x3a3f48);
		if (!power) { R(x + 1, my + 1, mw - 2, mh - 2, 0x15171c); continue; }
		R(x + 1, my + 1, mw - 2, mh - 2, bad && blink ? 0x5a0f1a : 0x0b1a10);
		R(x + 1, my + 1, mw - 2, 1, hissdata[k].farg);
		cx = x + mw / 2;
		R(cx, my + 2, 1, mh - 3, 0x1f3a28);
		kk = klamp((e->pos - e->minF) / (hissdata[k].topF - e->minF > 1 ? hissdata[k].topF - e->minF : 1), 0, 1);
		ddy = my + mh - 2 - jr(kk * (mh - 4));
		dot = bad ? 0xff2d55 : e->hot ? 0xff9f1c : e->mode == M_SERVICE || e->hold ? 0xffe14d : e->sleep ? 0x2f6b47 : light(hissdata[k].farg, 0.35);
		R(cx - 1, ddy - 1, 3, 2, dot);
	}
	dy = wy + wh - 6;
	nhere = sitters(V_CONTROL, SYNS_CONTROL, here);
	for (i = 0; i < nhere; i++) { if (here[i]->spot == desk) P = here[i]; if (here[i]->spot == prod) Q = here[i]; }
	px = X(desk->x) - PERSON_W / 2; qx = prod ? X(prod->x) - PERSON_W / 2 : 0;
	klipp(wx, wy + 6, ww, wh - 6);
	R(px + 1, dy - 7, 2, 7, 0x3a3f48); R(px + 1, dy - 1, 9, 1, 0x3a3f48);
	if (prod) { R(qx + PERSON_W - 3, dy - 7, 2, 7, 0x3a3f48); R(qx + 1, dy - 1, 9, 1, 0x3a3f48); }
	if (prod)
	{
		long mx = qx - 11;
		box(mx, dy - 9, 10, 9, 0xd4d0c8); R(mx + 1, dy - 8, 8, 6, power ? 0x10243a : 0x15171c);
		if (power) { R(mx + 2, dy - 6, 6, 2, 0x3f7cff); if (Q && (long)floor(anim * 1.5) % 2) R(mx + 7, dy - 8, 1, 1, 0xff2d55); }
	}
	for (i = 0; i < nhere; i++)
	{
		Person *p = here[i];
		long bob = alarmed ? jr(sin(anim * 3 + p->id)) : 0;
		long sx = X(p->spot->x) - PERSON_W / 2, sy = Y(winY(p)) - (alarmed ? 5 : 0) + bob;
		rita_person(p, sx, sy, alarmed, 0, p->spot->face ? p->spot->face : 1, alarmed ? 1 : 0, sin(anim * 0.8 + p->id) > 0.97);
		if (p == P) { chefX = sx + PERSON_W / 2; chefY = sy; }
	}
	if (!P) { R(px + 2, dy - 12, 6, 6, 0x3a3f48); R(px + 3, dy - 11, 4, 4, 0x5a6070); }
	if (prod && !Q) { R(qx + 3, dy - 12, 6, 6, 0x3a3f48); R(qx + 4, dy - 11, 4, 4, 0x5a6070); }
	klipp_av();
	box(wx + 2, dy, ww - 4, 6, 0x8a909a); R(wx + 3, dy + 1, ww - 6, 1, 0xc0c6cc);
	for (i = 0; i < 6; i++) if (power) R(wx + 40 + i * 4, dy + 3, 2, 1, (long)floor(anim * 2 + i * 1.7) % 3 ? LAMPOR[i % 3] : 0x3a3f48);
	tx = px + 13; ty = dy - 8;
	box(tx, ty, 14, 9, 0xd4d0c8); R(tx + 1, ty + 1, 12, 6, power ? 0x0b1a10 : 0x15171c);
	if (power)
	{
		if (!S.chiefOn) rtext(tx + 7, ty + 1, "RAST", 0xffd23f, MITTEN, -1);
		else if (!P && chefPaRast()) rtext(tx + 7, ty + 1, "FIKA", 0xffd23f, MITTEN, -1);
		else if (chef_say.until > S.t && blink) R(tx + 2, ty + 3, 10, 2, 0x7dff9a);   /* (chefens beslut blinkar) */
		else { R(tx + 2, ty + 2, 6, 1, 0x7dff9a); R(tx + 2, ty + 4, 8, 1, 0x2f6b47); }
	}
	R(tx + 6, ty + 9, 2, 1, INK);
	R(px + 30, dy - 3, 3, 3, 0xffffff); R(px + 31, dy - 2, 1, 1, 0x8a5a2b);
	lineA(wx + 3, wy + wh - 2, wx + 9, wy + 8, 0xffffff, 0.12);
}

long chefX = -1, chefY = -1;

/* ---------- personalrummet ---------- */
static void breakRoom(long top, long bot, double h)
{
	long wx = X(DOOR_X) + 58, ww, wy = top + 18, wh = bot - 3 - wy, fy, sa, sb, kx, ax, cx, cy, fx, ta, tb, x;
	const Plats *sofa[3], *c1 = 0, *c2 = 0, *fridge = 0;
	int lit = S.power, nsofa = 0, nchair = 0, i, k, open = 0, nwho;
	Person *who[16];
	double n = nightness(h), hh, a1, a2;
	static const unsigned long MUGGAR[3] = { 0xffffff, 0xffd23f, 0x3f7cff };
	ww = X(INNER_X1) - 14 - wx < 108 ? X(INNER_X1) - 14 - wx : 108;
	if (ww < 50) return;
	nwho = sitters(V_BREAK, SYNS_BREAK, who);
	for (i = 0; i < platser[V_BREAK].n; i++)
	{
		const Plats *s = &platser[V_BREAK].p[i];
		if (!s->brk) continue;
		if (s->k == PLATS_CHAIR) { if (nchair < 3) sofa[nsofa++] = s; else if (nchair == 3) c1 = s; else if (nchair == 4) c2 = s; nchair++; }
		else if (s->k == PLATS_STAND && !fridge) fridge = s;
	}
	if (!nsofa || !c1 || !c2) return;
	box(wx - 2, wy - 2, ww + 4, wh + 3, PAL_steel);
	R(wx, wy, ww, wh, lit ? (nwho || n < 0.5 ? 0xd9c9a0 : 0xa89a78) : 0x26221c);
	R(wx, wy, ww, 7, 0x000080);
	rtext(wx + 3, wy + 1, "PERSONALRUM", 0xffffff, VANSTER, -1);
	plats_boka(wx - 2, wy - 2, ww + 4, 9);
	fy = wy + wh - 1;
	klipp(wx, wy + 7, ww, wh - 7);
	if (lit) for (x = wx + 3; x < wx + ww; x += 6) R(x, wy + 7, 1, wh - 10, 0xcbb98c);
	R(wx, fy - 2, ww, 3, lit ? 0x8a6a46 : 0x3a2f24);
	sa = X(sofa[0]->x) - 9 > wx + 1 ? X(sofa[0]->x) - 9 : wx + 1; sb = X(sofa[nsofa - 1]->x) + 9;
	R(sa + 4, wy + 15, sb - sa - 8, 1, 0x6b4a2b);
	kx = sa + 6;
	box(kx, wy + 8, 6, 7, 0x2b2f36); R(kx + 1, wy + 11, 4, 3, lit ? 0x8a5a2b : 0x3a2a1a);
	R(kx + 4, wy + 9, 1, 1, lit && (long)floor(anim * 2) % 2 ? 0xff5d52 : 0x5a2a2a);
	for (k = 0; k < 3; k++) R(kx + 9 + k * 4, wy + 12, 2, 3, MUGGAR[k]);
	ax = X(c1->x) + 4; cx = X(c2->x) + 5; cy = wy + 12;
	box(ax, wy + 9, 11, 9, 0xfff8e0); R(ax + 2, wy + 11, 7, 2, 0xc81e3a); R(ax + 2, wy + 14, 5, 1, 0x3f7cff); R(ax + 2, wy + 16, 6, 1, 0x9aa3ad);
	R(cx - 2, cy - 3, 5, 7, INK); R(cx - 3, cy - 2, 7, 5, INK); R(cx - 2, cy - 2, 5, 5, 0xffffff);
	hh = fmod(h, 12); a1 = (hh / 12) * M_PI * 2; a2 = fmod(h, 1) * M_PI * 2;
	R(cx + jr(sin(a1) * 1.2), cy - jr(cos(a1) * 1.2), 1, 1, INK);
	R(cx + jr(sin(a2) * 2), cy - jr(cos(a2) * 2), 1, 1, 0xc81e3a); R(cx, cy, 1, 1, INK);
	R(sa, fy - 13, sb - sa, 8, INK); R(sa + 1, fy - 12, sb - sa - 2, 7, 0x7a3f5a); R(sa + 1, fy - 12, sb - sa - 2, 1, 0x9a5f7a);
	fx = wx + ww - 8;
	for (i = 0; i < nwho; i++) if (who[i]->spot == fridge) open = 1;
	box(fx, fy - 20, 8, 18, 0xe8e8e8); R(fx + 1, fy - 13, 6, 1, 0x9aa3ad);
	if (open) { R(fx + 1, fy - 19, 6, 5, lit ? 0xfff6c0 : 0x8a8a70); R(fx + 2, fy - 16, 2, 2, 0xff5d52); }
	else { R(fx + 6, fy - 18, 1, 3, 0x9aa3ad); R(fx + 6, fy - 10, 1, 4, 0x9aa3ad); }
	for (i = 0; i < nwho; i++)
	{
		Person *p = who[i];
		const Plats *sp = p->spot;
		int sit = sp->k != PLATS_STAND, dir = sp->face ? sp->face : 1;
		rita_person(p, X(sp->x) - PERSON_W / 2, Y(winY(p)) + (sit ? jr(sin(anim * 1.3 + p->id) * 0.4) : 0), 0, 0, dir, 0, sin(anim * 0.7 + p->id) > 0.97);
		if (sit && lit && sin(anim * 2 + p->id) > -0.3)
			RA(X(sp->x) + dir * 6, fy - 13 - ((long)floor(anim * 4 + p->id) % 3), 1, 1, 0xffffff, 0.7);
	}
	R(sa, fy - 6, sb - sa, 5, INK); R(sa + 1, fy - 5, sb - sa - 2, 3, 0x9a5f7a);
	R(sa, fy - 10, 3, 9, INK); R(sb - 3, fy - 10, 3, 9, INK);
	ta = X(c1->x) + 5; tb = X(c2->x) - 5;
	R(ta, fy - 8, tb - ta, 2, 0x6b4a2b); R(ta + 1, fy - 6, 1, 5, 0x6b4a2b); R(tb - 2, fy - 6, 1, 5, 0x6b4a2b);
	R(ta + 2, fy - 10, 5, 2, 0xf4f1e8); R(tb - 4, fy - 11, 2, 3, 0xffffff);
	R(X(c1->x) - 3, fy - 6, 1, 5, 0x3a3f48); R(X(c2->x) + 3, fy - 6, 1, 5, 0x3a3f48);
	if (!lit) RA(wx, wy + 7, ww, wh - 7, 0x000000, 0.35);
	klipp_av();
	lineA(wx + 3, wy + wh - 2, wx + 9, wy + 8, 0xffffff, 0.12);
}

/* ---------- perrongen ---------- */
static const double TRAIN_DOORS[3] = { 0.18, 0.5, 0.82 };
#define TRAIN_BODY 0xb8c0ccUL
#define TRAIN_STRIPE 0x2a5db0UL
#define TRAIN_GLASS 0x26324aUL

static void drawPlatformPx(long top, long bot, double h)
{
	long tx0 = X(K_TRAIN_X0), tx1 = X(K_TRAIN_X1), ty0 = bot - 26, ty1 = bot - 3, x, y, bw, bx, by;
	double tx, doors;
	int state, m, i;
	char msg[32];
	R(tx0 - 4, ty0 - 2, tx1 - tx0 + 6, ty1 - ty0 + 2, 0x1e2430);
	for (x = tx0 - 4; x < tx1 + 2; x += 6) R(x, ty0 - 2, 1, ty1 - ty0 + 2, 0x262d3b);
	for (x = tx0 - 4; x < tx1 + 2; x += 4) for (y = top + 28 - 9; y < ty0 - 2; y += 3) R(x, y, 3, 2, (x + y) % 7 ? 0xd9e2ec : 0xc3cfdc);
	if (tag_info(&tx, &state, &doors))
	{
		long x0 = X(tx - 160), x1 = X(tx + K_TRAIN_LEN + 160), y0 = ty0 + 1, y1 = ty1 - 1, wx;
		klipp(tx0, ty0 - 1, tx1 - tx0, ty1 - ty0 + 1);
		R(x0, y0, x1 - x0, y1 - y0, INK); R(x0, y0 + 1, x1 - x0, y1 - y0 - 2, TRAIN_BODY);
		R(x0, y0 + 1, x1 - x0, 1, light(TRAIN_BODY, 0.4));
		R(x0, y1 - 7, x1 - x0, 2, TRAIN_STRIPE);
		for (wx = X(tx - 140); wx < x1; wx += 35) R(wx, y0, 1, y1 - y0, dark(TRAIN_BODY, 0.45));
		for (wx = X(tx - 160) + 3; wx < x1 - 4; wx += 7)
		{
			R(wx, y0 + 4, 5, 6, TRAIN_GLASS);
			if (S.power || nightness(h) < 0.5) R(wx, y0 + 4, 5, 1, 0xffe9a8);
		}
		for (i = 0; i < 3; i++)
		{
			long cx = X(tx + TRAIN_DOORS[i] * K_TRAIN_LEN), gap = jr(doors * 3);
			R(cx - 4, y0 + 2, 8, y1 - y0 - 3, dark(TRAIN_BODY, 0.18));
			R(cx - 4, y0 + 3, 3, 7, TRAIN_GLASS); R(cx + 1, y0 + 3, 3, 7, TRAIN_GLASS);
			if (gap) R(cx - gap, y0 + 2, gap * 2, y1 - y0 - 3, 0xffe9a8);
			R(cx, y0 + 2, 1, y1 - y0 - 3, INK);
		}
		for (wx = X(tx - 150); wx < x1; wx += 35) { R(wx + 4, y1 - 1, 4, 2, INK); R(wx + 26, y1 - 1, 4, 2, INK); }
		klipp_av();
	}
	else state = -1;
	R(tx0 - 6, ty0 - 4, 6, ty1 - ty0 + 4, 0x0d1018); R(tx0 - 6, ty0 - 5, 6, 1, INK);
	R(tx1, ty0 - 4, 4, ty1 - ty0 + 4, 0x0d1018); R(tx1, ty0 - 5, 4, 1, INK);
	R(tx0 - 6, ty1, tx1 - tx0 + 10, 1, 0xffd23f); R(tx0 - 6, ty1 + 1, tx1 - tx0 + 10, 1, INK);
	m = nextTrainMin();
	if (m < 0) strcpy(msg, "INGA FLER T\201G");
	else if (state == 0) strcpy(msg, "T\201GET KOMMER");
	else if (state == 1) strcpy(msg, "STIG P\201!");
	else if (state == 2) strcpy(msg, "AVG\201R");
	else if (S.tunnel.finns && S.tunnel.ph == TU_STUCK) strcpy(msg, "SIGNALFEL \320 F\205RSENAT");
	else
	{
		Text t = Tx("T\201G OM {0} MIN", taltext(m));
		strncpy(msg, T_str(&t), sizeof(msg) - 1); msg[sizeof(msg) - 1] = 0;
	}
	bw = text_w(msg) + 6; bx = tx1 - bw; by = top + 16;
	box(bx, by, bw, 9, 0x101418); rtext(bx + 3, by + 2, msg, m < 0 ? 0xff5d52 : 0xffd23f, VANSTER, -1);
	plats_boka(bx, by, bw, 9);   /* (tankebubblorna vid perrongen lägger sig inte över avgångsskylten) */
}

/* ---------- skyltarna ---------- */
/* den gröna TRAPPA-skylten; glow = den lyser i strömavbrottet (ritas om ovanpå mörkret, rita_inc.c) */
void rita_trappskylt(int f, int glow)
{
	long x = X(DOOR_X) + 19, y = Y(FLOOR_Y(f + 1) + 4) + 24;
	plats_boka(x, y, 33, 9);
	if (glow) RA(x - 2, y - 2, 37, 13, 0x22c55e, 0.45);
	pill(x, y, 33, 9, PAL_green);
	trappikon(x + 2, y + 2);
	rtext(x + 9, y + 1, "TRAPPA", 0xffffff, VANSTER, -1);
}

static void deckSign(int f)
{
	const char *label;
	char namn[64];
	long w, x, y, nameEnd;
	if (V_MEZZ < 0 || (f != V_LOBBY && f != V_MEZZ)) return;
	label = f == V_LOBBY ? "\205VRE D\200CK: V\201N 1" : "EXPRESS \205VRE D\200CK";
	w = text_w(label) + 6;
	x = X(INNER_X1) - 4 - w;
	plain(vaningsdata[f].namn, namn, sizeof(namn));
	nameEnd = X(DOOR_X) + 13 + text_w(namn) + 7;
	y = Y(FLOOR_Y(f + 1) + 4) + (nameEnd + 3 > x ? 16 : 5);
	pill(x, y, w, 9, PAL_sign); plats_boka(x, y, w, 9);
	rtext(x + w / 2.0, y + 1, label, 0xffffff, MITTEN, -1);
}

/* destinationsterminalen vid korridoren: hissen man ska ta, i hissens färg */
static void terminal(int f)
{
	long bot = Y(FLOOR_Y(f) - 4), x = X(DOOR_X) + 30, y = bot - 18;
	int k, i, betjanas = 0, pa = S.power || (S.outage.finns && S.outage.gen);   /* reservkraften driver skärmen */
	Person *best = 0;
	for (k = 0; k < HISSAR; k++) if ((S.elevators[k].serves >> f) & 1) betjanas = 1;
	if (buttonsMode() || !betjanas || y > yta->h || bot < 0) return;   /* (KNAPPAR: inga destinationsterminaler) */
	plats_boka(x, y, 11, bot - y);
	R(x + 1, bot - 4, 9, 1, INK); R(x + 2, bot - 5, 7, 1, 0x6b7280);
	R(x + 4, y + 8, 3, bot - 5 - (y + 8), INK); R(x + 5, y + 8, 1, bot - 5 - (y + 8), 0x9aa3ad);
	box(x, y, 11, 9, PAL_panel); R(x + 1, y + 1, 9, 1, 0xffffff);
	R(x + 1, y + 2, 9, 6, pa ? 0x0b1a10 : 0x15171c);
	if (!pa) return;
	if (S.fire.finns && S.fire.mode != FM_NONE) { if (sin(anim * 8) > 0) rtext(x + 5, y + 2, "!", 0xff2d55, MITTEN, -1); return; }   /* brandläget: inga tilldelningar */
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->floor != f || p->assigned == SAKNAS || keyed(p) || (p->state != P_WAIT && p->state != P_BOARDING)) continue;
		if (S.t - p->waitStart < 2.5 && (!best || p->waitStart > best->waitStart)) best = p;
	}
	if (best) rtext(x + 5, y + 2, S.elevators[best->assigned].name, light(hissdata[best->assigned].farg, 0.25), MITTEN, -1);
	else if ((long)floor(anim * 2) % 2) R(x + 2, y + 6, 2, 1, 0x7dff9a);
}

/* ---------- hallen ---------- */
static void drawHall(int f, double h)
{
	long top = Y(FLOOR_Y(f + 1) + 4), bot = Y(FLOOR_Y(f) - 4), x0 = X(LAND_X0), x1 = X(INNER_X1), x;
	int th = tema(f), lit;
	unsigned long acc = vaningar[f].acc;
	const long cw = 28, ch = 31, cx = X(DOOR_X) - cw / 2, cy = bot - ch;
	double n = nightness(h);
	char namn[64];
	long nx, nw;
	if (th == TEMA_ROOF)
	{
		R(x0, bot - 17, x1 - x0, 1, INK);
		for (x = x0 + 2; x < x1; x += 12) R(x, bot - 17, 1, 15, INK);
		R(x0, bot - 4, x1 - x0, 4, 0x94a3b8);
		for (x = x0; x < x1; x += 6) R(x, bot - 4, 1, 4, 0x7a889e);
	}
	else
	{
		unsigned long wain = blanda(PAL_wain, acc, 0.28);
		R(x0, top, x1 - x0, bot - top, blanda(PAL_wall, acc, 0.16));
		for (x = x0 + 4; x < x1; x += 11) R(x, top, 1, bot - top - 15, blanda(PAL_wall, acc, 0.3));
		R(x0, bot - 15, x1 - x0, 15, wain);
		R(x0, bot - 15, x1 - x0, 1, blanda(PAL_wainLine, acc, 0.3));
		R(x0, bot - 14, x1 - x0, 1, light(wain, 0.3));
		for (x = x0 + 8; x < x1 - 2; x += 16) R(x, bot - 12, x1 - 2 - x < 10 ? x1 - 2 - x : 10, 8, blanda(PAL_panel, acc, 0.3));
	}
	if (th == TEMA_LOBBY) lobbyFloor(x0, x1, bot);
	else
	{
		unsigned long golv = blanda(PAL_floor, acc, 0.25);
		R(x0, bot - 3, x1 - x0, 3, golv);
		R(x0, bot - 3, x1 - x0, 1, light(golv, 0.25));
	}
	lit = S.power && (OCC[f] > 0 || n < 0.5);
	R(cx - 4, cy - 4, cw + 8, ch + 4, INK);
	R(cx - 3, cy - 3, cw + 6, ch + 3, acc);
	R(cx - 3, cy - 3, cw + 6, 1, light(acc, 0.35));
	R(cx - 1, cy - 1, cw + 2, ch + 1, INK);
	if (th == TEMA_LOBBY) revolvingDoor(cx, cy, cw, ch, h);
	else
	{
		const long ix = cx + 7, iy = cy + 7, iw = cw - 14, ih = ch - 13, nn = ch - (iy - cy) - ih;
		long r;
		R(cx, cy, cw, ch, PAL_corridor);
		R(ix, iy, iw, ih, lit ? blanda(acc, 0xfff8d0, 0.55) : PAL_dim);
		if (lit) glimpse(f, th, ix, iy, iw, ih, n);
		/* (någon har svimmat därinne: ett blinkande rött kors) */
		{
			int i;
			for (i = 0; i < S.npeople; i++)
			{
				Person *p = S.people[i];
				if (p->collapsed && !p->dead && p->floor == f && p->state == P_OFFICE && sin(anim * 5) > -0.3)
				{
					long kx = ix + jr(iw / 2.0);
					box(kx - 4, iy + 1, 9, 9, 0xffffff);
					R(kx - 1, iy + 2, 3, 7, 0xc81e3a); R(kx - 3, iy + 4, 7, 3, 0xc81e3a);
					break;
				}
			}
		}
		for (r = 0; r < nn; r++)
		{
			double k = (double)r / nn;
			long xa = jr(ix - k * 7), xb = jr(ix + iw + k * 7);
			R(xa, iy + ih + r, xb - xa, 1, r % 2 ? PAL_corrA : PAL_corrB);
		}
		line(cx, cy, ix, iy, PAL_corrEdge);
		line(cx + cw - 1, cy, ix + iw - 1, iy, PAL_corrEdge);
		if (harTider(f) && !floorOpen_(f, h) && f != unlockedFloor()) closedGate(f, cx, cy, cw, ch);   /* (upplåst åt rundvisningen: gallret är uppe) */
	}
	if (th == TEMA_LOBBY) lobbyProps(top, bot);
	else if (f == V_CONTROL) controlRoom(top, bot);
	else if (f == V_BREAK) breakRoom(top, bot, h);
	else hallProps(f, th, top, bot);
	if (f == V_DOCK) boilerDoor(top, bot);
	{
		/* spårad person därinne (gul) eller muspekaren över korridoren (vit) */
		Person *sp = rita_sparad >= 0 ? personById(rita_sparad) : 0;
		int sel = sp && !sp->dead && sp->floor == f && ((sp->state == P_OFFICE && !(sp->spot && sp->spot->win)) || sp->state == P_INSTAIRS);
		if (sel || rita_hover_dorr == f) ants(cx - 6, cy - 6, cw + 12, ch + 6, sel ? 0xffe14d : 0xffffff);
	}
	if (OCC_IN[f])
	{
		char s[8];
		long w, v = OCC_IN[f], k = 0, i2;
		char tmp[8];
		do { tmp[k++] = (char)('0' + v % 10); v /= 10; } while (v);
		for (i2 = 0; i2 < k; i2++) s[i2] = tmp[k - 1 - i2];
		s[k] = 0;
		w = text_w(s) + 5 > 9 ? text_w(s) + 5 : 9;
		pill(cx + cw + 4, bot - 13, w, 9, 0xffffff); rtext(cx + cw + 4 + w / 2.0, bot - 12, s, INK, MITTEN, -1);
		plats_boka(cx + cw + 4, bot - 13, w, 9);
	}
	stjarna(X(DOOR_X) - 10, top + 1, acc);
	rtext(X(DOOR_X) + 1, top + 7, vaningsdata[f].etikett, 0xffffff, MITTEN, INK);
	plain(vaningsdata[f].namn, namn, sizeof(namn));
	nx = X(DOOR_X) + 13;
	nw = text_w(namn) + 7;
	if (nw > x1 - nx - 2) nw = x1 - nx - 2;
	pill(nx, top + 6, nw, 10, acc);
	plats_boka(X(DOOR_X) - 10, top + 1, nw + 24, 16);   /* (våningsskylten: bubblorna lägger sig inte över den) */
	R(nx + 1, top + 7, nw - 2, 1, light(acc, 0.35));
	klipp(nx + 1, top + 6, nw - 2, 10);
	rtext(nx + 4, top + 7, namn, 0xffffff, VANSTER, dark(acc, 0.55));
	klipp_av();
	rita_trappskylt(f, 0);
	if (f == V_STATION) drawPlatformPx(top, bot, h);
}

/* nattens dimning och kvällsljuset (floorOverlays) */
static void floorOverlays(int f, double h)
{
	long top = Y(FLOOR_Y(f + 1) + 4), bot = Y(FLOOR_Y(f) - 4), x0 = X(LAND_X0), x1 = X(INNER_X1);
	int th = tema(f), noDim = th == TEMA_LOBBY || th == TEMA_APARTMENTS || th == TEMA_ROOF || th == TEMA_GARAGE || th == TEMA_DOCK || th == TEMA_STATION;
	double n = nightness(h);
	if (!noDim && floorOpen_(f, h) && n > 0.05 && !OCC[f]) RA(x0, top, x1 - x0, bot - top, 0x0a0622, 0.45 * n);
	if (f != V_LOBBY && !vaningsdata[f].open && !floorOpen_(f, h))
	{
		int i, someone = 0;
		for (i = 0; i < S.npeople; i++)
		{
			Person *p = S.people[i];
			if (p->floor == f && (p->state == P_OFFICE || p->state == P_EXITING)) { someone = 1; break; }
		}
		RA(x0, top, x1 - x0, bot - top, 0x0a0622, someone ? 0.38 : 0.62);
	}
	if (th != TEMA_ROOF) nightLight(f, th, x0, x1, top, bot, n);
	rita_inc_hall(f, x0, x1, top, bot);   /* vattenläckan och branden (rita_inc.c) */
}

void rita_hallar(double h, double a)
{
	int f;
	anim = a;
	chefX = -1; chefY = -1;
	countOcc();
	for (f = 0; f < V_FLOORS; f++)
	{
		long top = Y(FLOOR_Y(f + 1) + 4), bot = Y(FLOOR_Y(f) - 4);
		if (bot < -10 || top > yta->h + 10) continue;
		drawHall(f, h);
		terminal(f);
		floorOverlays(f, h);
	}
}
/* skyltarna om övre däcket, efter rulltrappan: de som går i den skymmer dem inte */
void rita_dackskyltar(void)
{
	int i;
	for (i = 0; i < 2; i++)
	{
		int f = i ? V_MEZZ : V_LOBBY;
		if (f >= 0 && FLOOR_Y(f) >= -10 && Y(FLOOR_Y(f + 1)) <= yta->h + 10 && Y(FLOOR_Y(f)) >= -10) deckSign(f);
	}
}

/* rulltrappan från entrén upp till mellanplanet, genom bjälklaget */
void rita_rulltrappa(double a)
{
	long xb, yb, xt, yt, L, i, ph;
	int k;
	anim = a;
	if (V_MEZZ < 0) return;
	xb = X(DOOR_X) + 84; yb = Y(FLOOR_Y(V_LOBBY) - 4) - 3; xt = xb + 70; yt = Y(FLOOR_Y(V_MEZZ) - 4) - 3;
	if (yb < -10 || yt > yta->h + 10) return;
	/* (står rulltrappan still rör sig inte stegen; är den avspärrad sitter band över båda ändarna) */
	L = xt - xb; ph = escalatorStopped() ? 0 : (long)floor(anim * 10) % 4;
	for (i = -8; i <= L + 8; i++)
	{
		double kk = klamp((double)i / L, 0, 1);
		long x = xb + i, y = jr(yb + (yt - yb) * kk);
		RA(x, y - 9, 1, 8, 0xbfeaff, 0.35);
		R(x, y - 10, 1, 1, INK);
		R(x, y, 1, 1, 0x8a909a);
		R(x, y + 1, 1, 3, 0x5b6b80); R(x, y + 4, 1, 1, INK);
		if (i >= 0 && i <= L && (i + ph) % 4 == 0) R(x, y - 1, 1, 1, 0xd4d0c8);
	}
	for (k = 0; k < S.npeople; k++)
	{
		Person *p = S.people[k];
		int up;
		double done, kk;
		if (p->dead || !p->escalator || p->state != P_INSTAIRS) continue;
		up = p->dest > p->floor;
		done = klamp(1 - p->timer / (DEF(p->escT) ? p->escT : 1.6), 0, 1);
		kk = up ? done : 1 - done;
		rita_person(p, jr(xb + L * kk) - PERSON_W / 2, jr(yb + (yt - yb) * kk) - PERSON_H, 0,
			escalatorStopped() ? (int)((long)floor(anim * 6 + p->id) % 4) : 0, up ? 1 : -1, p->mood, 0);
	}
	if (!escalatorClosed()) return;
	for (k = 0; k < 2; k++)
	{
		long x = k ? xt + 3 : xb - 10, y = k ? yt : yb, j;
		R(x, y - 8, 1, 8, INK); R(x + 7, y - 8, 1, 8, INK);
		for (j = 0; j < 6; j++) R(x + 1 + j, y - 6, 1, 2, j % 2 ? 0xffffff : 0xc81e3a);
	}
}

/* ---------- våningsdisplayerna vid schakten ---------- */
static int destsAt(Hiss *e, int f, int *ut)
{
	int i, n = 0, j, k;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->floor != f || p->assigned != e->id || (p->state != P_WAIT && p->state != P_BOARDING)) continue;
		for (k = 0; k < n && ut[k] != p->dest; k++) ;
		if (k == n) ut[n++] = p->dest;
	}
	for (i = 1; i < n; i++)   /* närmast först, sedan lägst */
	{
		int x = ut[i], dx = abs(x - f);
		for (j = i; j > 0 && (abs(ut[j - 1] - f) > dx || (abs(ut[j - 1] - f) == dx && ut[j - 1] > x)); j--) ut[j] = ut[j - 1];
		ut[j] = x;
	}
	return n;
}

static void lantern(Hiss *e, int f)
{
	const int buttons = buttonsMode();
	const long w = buttons ? 31 : 45;
	long x = X(hissdata[e->id].shaftX + 52) - w / 2, y = Y(FLOOR_Y(f) - 108);
	int cp = posOf(e, f), up = f - cp, here, nd, dests[V_FLOORS], i, ledf;
	unsigned long col;
	char s[64];
	if (y < -14 || y > yta->h) return;
	box(x, y, w, 11, PAL_lantern);
	if (!S.power) return;
	here = fabs(e->pos - cp) < 0.05 && e->state == H_DOORS;
	nd = buttons ? 0 : destsAt(e, f, dests);
	if (!here && !nd && !(buttons && (hallLit(e->group, f, 1) || hallLit(e->group, f, -1))) && fabs(e->pos - cp) > 1.5 && !carCallsHas(e, cp) && !assignedTo(e, cp, 1) && !assignedTo(e, cp, -1))
	{
		R(x + w / 2 - 1, y + 5, 3, 1, PAL_dim);
		return;
	}
	plats_boka(x, y, w, 11);   /* (en tänd display: repliker och tankebubblor lägger sig inte över siffrorna) */
	col = here ? 0x7dff9a : PAL_led;
	ledf = (int)jsround(e->pos) + up;
	if (ledf >= 0 && ledf < V_FLOORS)
	{
		const char *et = vaningsdata[ledf].etikett;
		led(x + 14 - (led_w(et) + 1) / 2, y + 2, et, col, 0xFFFFFFFFUL);
	}
	if (e->dir && (e->state == H_MOVING || here)) { char pil[2]; pil[0] = (char)(e->dir > 0 ? 1 : 2); pil[1] = 0; led(x + 2, y + 2, pil, col, 0xFFFFFFFFUL); }
	if (buttons)
	{
		/* hallknapparna: i KNAPPAR-läget lyser gruppens gemensamma knapp */
		int d;
		for (d = 1; d >= -1; d -= 2)
		{
			long lx = x + w - 6, ly = y + (d > 0 ? 2 : 6);
			unsigned long c;
			if ((d == 1 && cp >= e->maxF) || (d == -1 && cp <= e->minF)) continue;
			c = hallLit(e->group, f, d) ? 0xffe14d : PAL_dim;
			if (d > 0) { R(lx + 2, ly, 1, 1, c); R(lx + 1, ly + 1, 3, 1, c); R(lx, ly + 2, 5, 1, c); }
			else { R(lx, ly, 5, 1, c); R(lx + 1, ly + 1, 3, 1, c); R(lx + 2, ly + 2, 1, 1, c); }
		}
		return;
	}
	R(x + 24, y + 2, 1, 7, PAL_dim);
	if (!nd) { R(x + 27, y + 5, 2, 1, PAL_dim); return; }
	s[0] = 0;
	for (i = 0; i < nd; i++)
	{
		char t[64];
		strcpy(t, s);
		if (t[0]) strcat(t, " ");
		strcat(t, vaningsdata[dests[i]].etikett);
		if (text_w(t) > w - 29) { strcat(s, "+"); break; }
		strcpy(s, t);
	}
	rtext(x + 27, y + 3, s, here ? 0x7dff9a : 0xffffff, VANSTER, -1);
}

void rita_displayer(void)
{
	int k, f;
	for (k = 0; k < HISSAR; k++)
		for (f = 0; f < V_FLOORS; f++)
			if ((S.elevators[k].serves >> f) & 1) lantern(&S.elevators[k], f);
}
