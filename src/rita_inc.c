/*
 * Incidenterna i bilden (de delar av pixbuilding.js, pixhall.js, pixcars.js och pixroof.js som visar dem):
 * brandbilen med stegen, lågor och rök, larmlampor och brandzon, återsamlingsplatsen, mörkret vid strömavbrott
 * med nödljus och reservkraft, stormens regn och blixtar, korgarnas skyltar och hissfelen, linbrottet,
 * panoramahissen på fasaden, vattnet, ambulansens, polisens och brandkårens blåljus och banderollerna överst.
 * Allt läser bara simuleringen; slumpen här är grafikens egen (vrand).
 */
#include <math.h>
#include <string.h>

#include "ritintern.h"
#include "palett.h"
#include "karna/karna.h"

#define INK PAL_ink
#define PERSON_W 12
#define PERSON_H 24
#define CAR_W_ (SHAFT_W - 8)
#define CW (CAR_W_ / PX)
#define CHH (CAR_H / PX)
#define UX1 (tower_x1[TOP])
#define SEAM_Y (FLOOR_Y(SEAM_F))
#define BASE_Y (FLOOR_Y(0) + 6)
#define LYFT_FASAD 9

static double anim;   /* grafikens klocka (rita_inc_tid) */
void rita_inc_tid(double a) { anim = a; }
static double klamp(double x, double a, double b) { return x < a ? a : x > b ? b : x; }
static unsigned long vs;
static double vrand(double a, double b) { vs = vs * 1103515245UL + 12345UL; return a + ((vs >> 8) & 0xFFFF) / 65536.0 * (b - a); }

/* liten etikett med kontur: text i ruta (label i pixcore.js) */
int etikett(const char *s, double cx, long y, unsigned long fill, unsigned long color, int just)
{
	long w = text_w(s) + 5, x = just == MITTEN ? jr(cx - w / 2.0) : just == HOGER ? (long)cx - w : (long)cx;
	pill(x, y, w, 9, fill);
	rtext(x + 3, y + 1, s, color, VANSTER, -1);
	plats_boka(x, y, w, 9);
	return (int)w;
}

/* ---------- lågorna (FLAMES i pixcore.js) ---------- */
static const char *const LAGOR[3][12] = {
	{ "....R.....", "...RR.....", "...RRR..R.", "..RROR.RR.", "..ROORRRR.", ".RROYORRR.", ".ROOYYOOR.", "RROYYYYORR", "ROOYYYYOOR", "ROOYYYYOOR", ".ROOYYOOR.", "..RROORR.." },
	{ ".....R....", "....RR..R.", "..R.RRR.R.", "..RRROR.RR", ".RRORRORR.", ".ROOYOORR.", "RROOYYOORR", "ROOYYYYOOR", "ROOYYYYOOR", "ROOYYYYOOR", ".ROOYYOOR.", "..RROORR.." },
	{ "...R......", "...RR.R...", ".R.RRRRR..", ".RRRORRR..", ".RROORORR.", "RROOYYORR.", "ROOYYYOORR", "ROOYYYYOOR", "ROOYYYYOOR", "ROOYYYYOOR", ".ROOYYOOR.", "..RROORR.." } };
static int lagaCell(int f, int x, int y) { return x >= 0 && x < 10 && y >= 0 && y < 12 && LAGOR[f][y][x] != '.'; }
/* en låga med kontur; (px, py) = övre vänstra hörnet inklusive konturen */
void rita_lagor(long px, long py, int frame)
{
	int x, y;
	for (y = -1; y <= 12; y++) for (x = -1; x <= 10; x++)
	{
		if (lagaCell(frame, x, y)) continue;
		if (lagaCell(frame, x - 1, y) || lagaCell(frame, x + 1, y) || lagaCell(frame, x, y - 1) || lagaCell(frame, x, y + 1)) R(px + 1 + x, py + 1 + y, 1, 1, INK);
	}
	for (y = 0; y < 12; y++) for (x = 0; x < 10; x++)
	{
		char c = LAGOR[frame][y][x];
		if (c != '.') R(px + 1 + x, py + 1 + y, 1, 1, c == 'R' ? 0xff4b1f : c == 'O' ? 0xff9f1c : 0xffe14d);
	}
}

/* hur långt släckningen har kommit (0–1) */
static double fireProg(void) { return DEF(S.fire.outAt) ? klamp(1 - (S.fire.outAt - S.t) / 28, 0, 1) : 0; }
static int ffAtFire(void)
{
	int i;
	for (i = 0; i < S.npeople; i++) { Person *p = S.people[i]; if (p->ff && !p->dead && p->state == P_OFFICE && p->floor == S.fire.floor) return 1; }
	return 0;
}

/* ---------- brandbilen på gatan (bara grafik: kör in strax innan kåren är framme) ---------- */
#define TRUCK_LEN 112
#define TRUCK_PARK (BX1 + 12)
static double truckX;
static int harTruck;
static int ladderUp(void) { return S.fire.finns && DEF(S.fire.outAt) && !ffAtFire(); }
static void brandbil(long x, long gy)
{
	long w = TRUCK_LEN / PX, h = 20, y = gy + 6 - h, lx, jx;
	int on = sin(anim * 11) > 0, parked = harTruck && truckX == TRUCK_PARK, k;
	box(x + 13, y + 2, w - 13, h - 5, 0xc81e3a);
	R(x + 14, y + 11, w - 15, 2, 0xffffff);
	for (jx = x + 16; jx + 2 < x + w - 2; jx += 3) R(jx, y + 13, 1, 2, 0xa3172e);
	box(x, y + 5, 15, h - 8, 0xc81e3a);
	R(x + 2, y + 7, 6, 5, 0x9fd3ff); R(x + 2, y + 7, 1, 5, 0xffffff); R(x + 9, y + 7, 4, 5, 0x9fd3ff);
	R(x + 1, y + h - 6, 2, 2, 0xfff6a8);
	if (!(parked && ladderUp())) { R(x + 16, y, w - 18, 1, 0xcfd4da); R(x + 16, y + 2, w - 18, 1, 0xcfd4da); for (lx = x + 17; lx < x + w - 3; lx += 4) R(lx, y, 1, 3, 0x9aa3ad); }
	R(x + 3, y + 3, 4, 2, on ? 0x3f7cff : 0x1b2a6e); R(x + 9, y + 3, 4, 2, on ? 0x1b2a6e : 0x3f7cff);
	R(x + w - 4, y + 1, 3, 2, on ? 0x1b2a6e : 0x3f7cff);
	if (on && parked) RA(x + 1, y + 1, 8, 6, 0x3f7cff, 0.25);
	rtext(x + 13 + (w - 13) / 2.0, y + 4, "BRANDK\201REN", 0xffffff, MITTEN, -1);
	plats_boka(x + 13, y + 3, w - 13, 7);   /* (repliker och bubblor som ritas efter gatan lägger sig inte över skylten) */
	for (k = 0; k < 3; k++) { long hx = k == 0 ? x + 4 : k == 1 ? x + 22 : x + w - 12; R(hx, y + h - 6, 7, 5, INK); R(hx + 2, y + h - 4, 3, 1, 0x7d786d); }
}
/* stegbilen: stegen rest mot brandvåningen och en vattenstråle in genom fasaden */
static void stegen(long x, long gy)
{
	long x0 = x + 30, y0 = gy - 14, x1, y1;
	int i;
	if (!ladderUp()) return;
	x1 = X(FLOOR_Y(S.fire.floor) < SEAM_Y ? UX1 : BX1) + 2; y1 = Y(SURF(S.fire.floor)) - 14;
	if ((y0 > y1 ? y0 : y1) < 0 || (y0 < y1 ? y0 : y1) > yta->h) return;
	line(x0, y0, x1 + 2, y1, 0xcfd4da); line(x0 + 2, y0, x1 + 4, y1 + 1, 0x9aa3ad);
	R(x1 + 1, y1 - 3, 4, 4, 0xc81e3a);
	for (i = 0; i < 8; i++)
	{
		double k = fmod(anim * 1.8 + i / 8.0, 1);
		R(x1 - jr(k * 14), y1 - 2 + jr(k * k * 6), 2, 1, k < 0.8 ? 0x9fd3ff : 0xffffff);
	}
}
/* anropas från gatan (rita_tak.c): flyttar bilen och ritar den (och stegen, även när gatan är utanför bilden) */
void rita_brandbil(long gy, double dt)
{
	int want = S.brigade.finns || (S.fire.finns && (S.fire.brigade || S.fire.brigadeAt - S.t < 3.5));
	double step = 130 * dt;
	if (want) truckX = !harTruck ? BX1 + 440 : truckX < TRUCK_PARK ? TRUCK_PARK : (truckX - step > TRUCK_PARK ? truckX - step : TRUCK_PARK), harTruck = 1;
	else if (harTruck) { truckX -= step; if (truckX < BX1 - TRUCK_LEN - 20) harTruck = 0; }
	if (!harTruck) return;
	if (truckX == TRUCK_PARK) stegen(X(truckX), gy);
	if (gy < -40 || gy - 60 > yta->h) return;
	klipp(X(BX1 + 7), gy - 40, BILD_B - X(BX1 + 7), 48);
	brandbil(X(truckX), gy);
	klipp_av();
}

/* ---------- i hallarna: larmlampan, brandzonen, branden och vattnet ---------- */
static void wetHall(int f, long x0, long x1, long top, long bot)
{
	int src = S.leak.src == f, shut = S.leak.shut, i;
	long sx;
	RA(x0, bot - 3, x1 - x0, 2, 0x3f7cff, 0.35);
	for (i = 0; i < 6; i++)
	{
		long px = x0 + 8 + ((i * 53 + f * 17) % (x1 - x0 - 30 > 1 ? x1 - x0 - 30 : 1));
		RA(px, bot - 4, 14 + (i % 3) * 6, 2, 0x3f7cff, 0.5);
		if (sin(anim * 2 + i + f) > 0.7) R(px + 3, bot - 4, 2, 1, 0xffffff);
	}
	if (!shut) for (i = 0; i < (src ? 7 : 4); i++)
	{
		long dx = x0 + 20 + ((i * 41 + f * 29) % (x1 - x0 - 40 > 1 ? x1 - x0 - 40 : 1));
		double k = fmod(anim * (src ? 1.6 : 0.9) + i * 0.37, 1);
		if (src && i < 2) RA(dx, top + 2, 2, bot - top - 5, 0x3f7cff, 0.55);
		else RA(dx, top + 2 + jr(k * (bot - top - 8)), 1, 2, 0x3f7cff, 0.8);
	}
	sx = X(DOOR_X) + 44;
	R(sx, bot - 13, 1, 10, INK); R(sx + 9, bot - 13, 1, 10, INK);
	box(sx - 1, bot - 15, 12, 8, 0xffd23f); rtext(sx + 5, bot - 14, "!", INK, MITTEN, -1);
}
void rita_inc_hall(int f, long x0, long x1, long top, long bot)
{
	if (wetFloor(f)) wetHall(f, x0, x1, top, bot);
	if (S.fire.finns)
	{
		int on = sin(anim * 10) > 0, i;
		box(x1 - 10, top + 3, 5, 5, on ? 0xff2d55 : 0x7a2033);
		if (on) RA(x1 - 12, top + 1, 9, 9, 0xff2d55, 0.3);
		if (S.fire.mode == FM_ZONE && !allowed(f)) RA(x0, top, x1 - x0, bot - top, 0xff2d55, 0.08);
		if (f == S.fire.floor)
		{
			double prog = fireProg();
			RA(x0, top, x1 - x0, bot - top, 0xff6414, (0.2 + 0.08 * sin(anim * 7)) * (1 - prog * 0.85));
			for (i = 0; i < 3; i++)
			{
				long wx = X(i == 0 ? DOOR_X - 10 : i == 1 ? DOOR_X + 10 : DOOR_X + 46);
				if (prog < 0.9 - (2 - i) * 0.15) rita_lagor(wx - 6, bot - 13 - (i == 1 ? 4 : 0), (int)(((long)floor(anim * 9) + i) % 3));
				else if (prog < 1)
				{
					int j;
					for (j = 0; j < 3; j++)
					{
						double k = fmod(anim * 0.8 + j / 3.0 + i * 0.29, 1);
						RA(wx - 2 + jr(sin(k * 6 + j) * 2), bot - 6 - jr(k * 16), 3, 2, 0xebf0f5, 0.7 * (1 - k));
					}
				}
			}
		}
	}
}

/* ---------- linorna: avslitna vid linbrott, svänger i stormen, knarrar före ---------- */
static Person *techOf(Hiss *e)
{
	int i;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->role == ROLL_HISSTEKNIKER && !p->dead && !p->offDuty && p->job == e->id) return p;
	}
	return 0;
}
static double ropesCut(Hiss *e)
{
	Person *t;
	if (e->mode == M_SNAPPED) return 0.22;
	if (e->mode != M_BROKEN || !e->hasFault || !e->fault.cable) return -1;
	t = techOf(e);
	return 0.22 + 0.78 * (t && t->state == P_OFFICE && t->floor == e->fault.exitF ? klamp(t->workT / e->fault.need, 0, 1) : 0);
}
static void frayed(long x, long y, int dir) { R(x - 1, y + dir, 1, 1, INK); R(x + 1, y + dir, 1, 1, INK); R(x, y + 2 * dir, 1, 1, 0x7a6f9a); }
static double exposure(Hiss *e) { return e->facade ? 1 : e->maxF >= SKY_F ? 0.65 : 0; }

/* 1 = linorna är ritade här (linbrott eller storm), 0 = rita som vanligt; motvikten och fästet ritas här också */
int rita_inc_linor_alla(Hiss *e, long x, long cw, long st, long sb, long cwX, long cwY0, long yt)
{
	static const int dxs[4] = { -6, -2, 2, 6 };
	double cut = ropesCut(e), w = windAt(), amp;
	int k;
	long y, cwY = cwY0;
	(void)sb;
	if (cut >= 0)
	{
		long end = jr(st + (yt - 4 - st) * cut);
		cwY = sb - 23 - 4;
		R(cwX + 2, st, 1, jr((cwY - st) * 0.2), INK); frayed(cwX + 2, st + jr((cwY - st) * 0.2), 1);
		for (k = 0; k < 4; k++) { R(x + cw / 2 + dxs[k], st, 1, end - st, INK); if (end < yt - 6) frayed(x + cw / 2 + dxs[k], end, 1); }
		box(cwX, cwY, 5, 23, PAL_basement); for (k = 1; k < 5; k++) R(cwX + 1, cwY + k * 4, 3, 1, 0x4a4170);
		R(x + cw / 2 - 9, yt - 4, 19, 1, INK); R(x + cw / 2 - 9, yt - 4, 1, 4, INK); R(x + cw / 2 + 9, yt - 4, 1, 4, INK);
		if (cut < 0.99) for (k = 0; k < 2; k++) { long dx = k ? 6 : -6; R(x + cw / 2 + dx, yt - 7, 1, 3, INK); frayed(x + cw / 2 + dx, yt - 8, -1); }
		return 1;
	}
	amp = exposure(e) * (w - 0.3 > 0 ? w - 0.3 : 0) * 7 + (e->mode == M_BROKEN && e->hasFault && e->fault.kind == 5 ? 1.5 : 0);
	if (amp == 0) return 0;
	for (y = st; y < cwY; y++) R(cwX + 2 + jr(sin((y + yta->cy) / 23.0 + anim * 2.3) * amp * sin(3.14159265 * (y - st) / (yt - st > 1 ? yt - st : 1))), y, 1, 1, INK);
	box(cwX, cwY, 5, 23, PAL_basement); for (k = 1; k < 5; k++) R(cwX + 1, cwY + k * 4, 3, 1, 0x4a4170);
	for (k = 0; k < 4; k++)
		for (y = st; y < yt - 4; y++) R(x + cw / 2 + dxs[k] + jr(sin((y + yta->cy) / 23.0 + anim * 2.3) * amp * sin(3.14159265 * (y - st) / (yt - st > 1 ? yt - st : 1))), y, 1, 1, INK);
	R(x + cw / 2 - 9, yt - 4, 19, 1, INK); R(x + cw / 2 - 9, yt - 4, 1, 4, INK); R(x + cw / 2 + 9, yt - 4, 1, 4, INK);
	if (amp > 3.5 && sin(anim * 3.1 + e->id * 1.3) > 0.85)
	{
		long sy = jr(st + (yt - st) * 0.45);
		for (k = 0; k < 4; k++) R(x - 2 + jr(vrand(0, 3)), sy + jr(vrand(-4, 4)), 1, 1, vrand(0, 1) < 0.5 ? 0xffffff : 0xffd23f);
		etikett("SMACK!", x - 4, sy - 4, 0xffffff, INK, MITTEN);
	}
	return 1;
}
/* förvarningen: slitna linor fransar sig och knarrar (efter linorna) */
void rita_inc_linor(Hiss *e, long x, long cw, long st, long yt)
{
	static const int dxs[4] = { -6, -2, 2, 6 };
	long fy;
	int k;
	if (!e->creak) return;
	fy = jr(st + (yt - st) * 0.5);
	for (k = 0; k < 4; k++) { R(x + cw / 2 + dxs[k] - 1, fy, 3, 1, 0xc9a26b); if (sin(anim * 5 + dxs[k]) > 0.5) R(x + cw / 2 + dxs[k] + 1, fy + 1, 1, 1, 0xc9a26b); }
	if (sin(anim * 2.7) > 0.3) etikett("KNARR\311", x + cw / 2, fy - 10, 0xffe9a8, INK, MITTEN);
}

/* ---------- korgarna: hissfelen, linbrottet och skyltarna ---------- */
/* korgens två skyltplatser (slot i pixcars.js); bok = platsen bokas i stället för att skylten ritas */
static struct { long cx, yt, chh; char top, mid, bok; } slot;
static void sPut(const char *s, long y, unsigned long fill, unsigned long color, int show)
{
	if (slot.bok) { long w = text_w(s) + 5; plats_boka(jr(slot.cx - w / 2.0), y, w, 9); }
	else if (show) etikett(s, slot.cx, y, fill, color, MITTEN);
}
static void sTop(const char *s, unsigned long fill, unsigned long color, int show)
{
	if (slot.top) return;
	slot.top = 1;
	sPut(s, slot.yt - 11, fill, color, show);
}
static void sMid(const char *s, unsigned long fill, unsigned long color, int show, int dy)
{
	if (slot.mid) return;
	slot.mid = 1;
	sPut(s, slot.yt + slot.chh / 2 - 4 + dy, fill, color, show);
}
static int trappedInOutage(Hiss *e) { return !S.power && e->mode == M_NORMAL && e->npass > 0; }

static void faultPx(Hiss *e, long x, long cw, long chh, long yt, long yb)
{
	int i;
	if (e->fault.trapped) { RA(x + 2, yt + 2, cw - 4, chh - 4, 0xffd678, 0.14); R(x + cw / 2 - 2, yt + 1, 5, 1, 0xffe9a8); }
	if (e->fault.kind == 1)   /* motorn */
		for (i = 0; i < 3; i++)
		{
			double k = fmod(anim * 0.7 + i / 3.0, 1);
			rokpuff(x + cw / 2 - 4 + i * 3, yt - 8 - jr(k * 14), 2 + (int)jr(k * 3), (1 - k) * 0.6);
		}
	if (e->fault.kind == 4 && sin(anim * 9) > 0.2)   /* bromsen: gnistor */
		for (i = 0; i < 6; i++) R((i < 3 ? x - 2 : x + cw + 1) + jr(vrand(-1, 1)), yb - jr(vrand(2, chh - 2)), 1, 1, i % 3 == 0 ? 0xffd23f : i % 3 == 1 ? 0xffffff : 0xff9f1c);
	if (e->fault.kind == 3) rtext(x + cw + 3, yt + chh / 2.0 - 3, sin(anim * 3) > 0 ? "\001" : "\002", 0xffe14d, VANSTER, INK);
}

static Person *climber(Hiss *e)
{
	Person *b = 0;
	int i;
	if (!e->snap.finns || e->snap.ph != SN_EVAC || !(S.t > e->snap.nextOut - e->snap.climb * 0.7)) return 0;
	for (i = 0; i < e->npass; i++)
	{
		Person *p = e->passengers[i];
		double tp = DEF(p->trapT) ? p->trapT : 0, tb = b && DEF(b->trapT) ? b->trapT : 0;
		if (!b || prio(p) > prio(b) || (prio(p) == prio(b) && (tp > tb || (tp == tb && p->id < b->id)))) b = p;
	}
	return b;
}
static void cableRescue(Hiss *e, long x, long cw, long yt, long yb)
{
	int fixing = e->mode == M_BROKEN && e->hasFault && e->fault.cable, evac, i;
	long top, hx, lx;
	Person *t, *here, *c;
	if (!(e->mode == M_SNAPPED && e->snap.finns) && !fixing) return;
	if (e->mode == M_SNAPPED && (e->snap.ph == SN_FALL || S.t - e->snap.caughtT < 1.2))
		for (i = 0; i < 10; i++)
			R((i < 5 ? x - 2 : x + cw + 1) + jr(vrand(-2, 2)), yb - jr(vrand(0, 10)) - (e->snap.ph == SN_FALL ? jr(vrand(0, 14)) : 0), 1, 1,
				i % 4 == 0 ? 0xffd23f : i % 4 == 1 ? 0xffffff : i % 4 == 2 ? 0xff9f1c : 0xff5d52);
	top = Y(FLOOR_Y(e->mode == M_SNAPPED ? e->snap.exitF : e->fault.exitF) - 4);
	t = techOf(e);
	here = t && t->state == P_OFFICE && t->floor == (e->mode == M_SNAPPED ? e->snap.exitF : e->fault.exitF) ? t : 0;
	if (here || fixing) for (i = 0; i < cw; i += 4) R(x + i, top - 18, 2, 2, (i / 4) % 2 ? INK : 0xffd23f);
	evac = e->mode == M_SNAPPED && e->snap.ph == SN_EVAC;
	if (!evac && !here) return;
	hx = x + cw / 2 - 14;
	R(hx, yt - 1, 8, 2, INK); R(hx + 1, yt - 4, 1, 3, 0x8a8f99);
	lx = x + cw - 10;
	if (top < yt - 2)
	{
		long y;
		for (i = 0; i < 2; i++) { long sx = i ? lx + 4 : lx - 1; R(sx - 1, top, 4, yt - top, INK); R(sx, top, 2, yt - top, 0xe0b83a); }
		for (y = top + 2; y < yt - 1; y += 4) { R(lx + 1, y - 1, 3, 3, INK); R(lx + 1, y, 3, 1, 0xe0b83a); }
	}
	if (here)
	{
		long px = x + cw / 2 - PERSON_W / 2 + (evac ? 2 : (sin(anim * 2) > 0 ? 1 : 0)), py = yt - 1 - PERSON_H;
		rita_person(here, px, py, 1, 0, 1, here->mood, 0);
		R(px + PERSON_W / 2, py + 2, 1, 1, 0xfff6a8);
	}
	c = evac ? climber(e) : 0;
	if (c && top < yt)
	{
		double k = klamp(1 - (e->snap.nextOut - S.t) / e->snap.climb, 0, 1);
		rita_person(c, lx - 2, jr(yt - PERSON_H - (yt - top) * k), 1, 0, 1, c->mood, 0);
	}
}

static void korgskyltar(Hiss *e, long x, long cw, long chh, long yt, int bok);
/* efter korgen (drawCarPx): hissfelet, linbrottet, förvarningen och skyltarna */
void rita_inc_korg(Hiss *e, long x, long cw, long chh, long yt, long yb)
{
	int n;
	cableRescue(e, x, cw, yt, yb);
	if (e->mode == M_BROKEN && e->hasFault && !e->fault.cable) faultPx(e, x, cw, chh, yt, yb);
	if (S.warn.finns && S.warn.type == INC_FAULT && S.warn.car == e->id && e->mode == M_NORMAL && sin(anim * 13) > 0.6)
		for (n = 0; n < 2; n++) R(x - 1 + (n ? cw + 1 : 0), yt + jr(vrand(4, chh - 4)), 1, 1, 0xffd23f);
	korgskyltar(e, x, cw, chh, yt, 0);
}
/* korgens skyltar (carSigns): samma val när de bokar sin plats (bok = 1, före korgarna och folket) som när de ritas */
static void korgskyltar(Hiss *e, long x, long cw, long chh, long yt, int bok)
{
	slot.cx = x + cw / 2; slot.yt = yt; slot.chh = chh; slot.top = slot.mid = 0; slot.bok = (char)bok;
	if (trappedInOutage(e)) { sTop("HJ\200LP!", 0xffffff, 0xff2d55, 0); sMid("KNACK KNACK", 0xffffff, INK, 0, 0); }
	if (e->overloadFlash > 0) sTop("\205VERLAST!", 0xff2d55, 0xffffff, sin(anim * 18) > -0.2);
	else if (e->fullFlash > 0) sTop("FULLT!", 0xffffff, 0xff2d55, 1);
	if (e->mode == M_SNAPPED) sMid("LINBROTT!", 0xff2d55, 0xffffff, sin(anim * 7) > -0.3, 0);
	if (e->mode == M_BROKEN && e->hasFault && e->fault.cable) sMid("LINBYTE", 0xffd23f, INK, 1, 0);
	else if (e->mode == M_BROKEN)
	{
		if (e->hasFault && e->fault.trapped)
		{
			int knock = sin(anim * 4 + e->id) <= 0 && sin(anim * 2.3 + e->id) > 0.4;
			if (sin(anim * 4 + e->id) > 0) sTop("INST\200NGDA!", 0xffffff, 0xff2d55, 1);
			else sTop("FEL!", 0xff2d55, 0xffffff, !knock);
			if (knock) sMid("KNACK KNACK", 0xffffff, INK, 1, 4);
		}
		else sTop("FEL!", 0xff2d55, 0xffffff, sin(anim * 6) > -0.4);
		if (e->hasFault && e->fault.kind == 2) sMid("ERR 0x1F", 0x7cf06b, INK, sin(anim * 8) > 0, 0);
	}
	if (e->off) sMid("UR DRIFT", 0xffe14d, INK, 1, 0);
	if (e->zoneLock) sTop("SP\200RRAD", 0xff2d55, 0xffffff, 1);
	if (e->mode == M_LOCKED) sTop("AVST\200NGD", 0xff2d55, 0xffffff, 1);
	if (e->mode == M_RECALL) { char t[24]; strcpy(t, sprak_en ? "\003 TO " : "\003 TILL "); strcat(t, vaningsdata[e->home].etikett); sTop(t, 0xff8c42, INK, 1); }
	if (e->mode == M_RESCUE) sTop("N\205DS\200NK", 0x7dff9a, INK, 1);
	if (e->mode == M_LIFT || e->liftWant) sTop(e->mode == M_LIFT ? "FLYTTLASS" : "\003 FLYTTLASS", 0xff8c42, INK, 1);
	if (e->mode == M_SERVICE) sTop(e->serviceAsap ? "NIV\201JUSTERING" : "SERVICE", 0xffd23f, INK, 1);
	if (e->hold && e->mode == M_NORMAL) sTop("\003 SERVICE", 0xffd23f, INK, 1);
	if (e->mode == M_NORMAL && !e->hold)
	{
		if (e->hot) sTop("\205VERHETTAD!", 0xff5d52, 0xffffff, sin(anim * 5) > -0.3);
		else if (e->windLock) sTop("ST\200NGD \320 STORM", 0x5b8fb9, 0xffffff, 1);
		else if (e->ffCar) sTop("BRANDHISS", 0xffffff, 0xc81e3a, 1);
		else if (e->indep) sTop("FLYTT \341 NYCKEL", 0xd4a017, INK, 1);
		else if (e->medicHold) sTop("AMBULANS \341 V\200NTAR", 0x2ec4b6, INK, 1);
		else if (e->hijack) sTop("KAPAD", 0xff2d55, 0xffffff, 1);
		else if (e->vipLock) sTop("RESERVERAD", 0xd4a017, INK, 1);
	}
	if (S.warn.finns && S.warn.type == INC_FAULT && S.warn.car == e->id && e->mode == M_NORMAL) sTop("GNISSEL\311", 0xffe9a8, INK, sin(anim * 6) > 0);
	if (e->mode == M_NORMAL && S.power && e->restartAt && S.t < e->restartAt) sTop("OMSTART", 0x7dff9a, INK, 1);
	if (e->mode == M_NORMAL && !e->hold && e->heat >= 0.8 && e->state == H_MOVING) sTop("VARM", 0xff8c42, INK, 1);
	if (crashRun(e)) sTop("N\205DL\200GE", 0x3f7cff, 0xffffff, 1);
	slot.bok = 0;
}
void rita_inc_boka_korg(Hiss *e, long x, long cw, long chh, long yt) { korgskyltar(e, x, cw, chh, yt, 1); }

/* ---------- panoramahissen på fasaden: repet från taket eller stegbilen ---------- */
static int riderPos(Person *p, double *rx, double *ry)
{
	double k, cx, y, toTerr, swing;
	if (!S.pano.finns || !S.pano.rider.finns || S.pano.rider.id != p->id) return 0;
	k = klamp((S.t - S.pano.rider.t0) / S.pano.rider.dur, 0, 1); cx = shaftCX(S.pano.car);
	y = S.pano.rider.y0 + (S.pano.rider.y1 - S.pano.rider.y0) * k - 50;
	if (S.pano.rider.how == PH_LADDER) { *rx = cx - 30 * k; *ry = y; return 1; }
	toTerr = S.pano.rider.y1 != GROUND_Y; swing = toTerr ? (k - 0.6) / 0.4 : 0;
	if (swing < 0) swing = 0;
	*rx = cx - (CAR_W_ / 2.0 + 10) - swing * 30; *ry = y;
	return 1;
}
static void pano(void)
{
	Hiss *e;
	long cx, gy, carBot;
	int way, i;
	Person *rider = 0;
	double rpx = 0, rpy = 0;
	int rp = 0;
	if (!S.pano.finns || !S.pano.crew) return;
	e = &S.elevators[S.pano.car]; cx = X(shaftCX(e->id)); gy = Y(GROUND_Y); carBot = Y(FLOOR_Y(e->pos));
	way = S.pano.setup ? S.pano.setup : S.pano.how;
	if (S.pano.rider.finns) for (i = 0; i < S.npeople; i++) if (S.people[i]->id == S.pano.rider.id) { rider = S.people[i]; break; }
	if (rider) rp = riderPos(rider, &rpx, &rpy);
	if (way == PH_LADDER)
	{
		long tx = cx - 44, x0, y0, x1, y1;
		int on = sin(anim * 11) > 0;
		double k = S.pano.ph == PA_STUCK ? 0 : S.pano.ph == PA_RIG ? klamp(1 - (S.pano.t - S.t) / 8, 0, 1) : 1;
		box(tx, gy - 12, 34, 10, 0xc81e3a); box(tx + 33, gy - 16, 11, 14, 0xc81e3a); R(tx + 35, gy - 15, 7, 5, 0xbfeaff);
		R(tx + 2, gy - 9, 30, 1, 0xffd23f); rtext(tx + 17, gy - 10, "112", 0xffffff, MITTEN, -1);
		box(tx + 36, gy - 19, 5, 3, on ? 0x3f7cff : 0x1b2a6e);
		for (i = 0; i < 3; i++) { long wx = i == 0 ? tx + 4 : i == 1 ? tx + 26 : tx + 36; R(wx, gy - 3, 5, 3, INK); R(wx + 1, gy - 2, 3, 1, 0x5a5a5a); }
		x0 = tx + 8; y0 = gy - 13; x1 = jr(x0 + (cx - 6 - x0) * k); y1 = jr(y0 + (carBot - y0) * k);
		if (k > 0)
		{
			long n = (long)floor(sqrt((double)(x1 - x0) * (x1 - x0) + (double)(y1 - y0) * (y1 - y0)) / 4);
			line(x0, y0, x1, y1, INK); line(x0 + 3, y0, x1 + 3, y1, INK);
			if (n < 1) n = 1;
			for (i = 1; i < n; i++) { double t = (double)i / n; R(jr(x0 + (x1 - x0) * t), jr(y0 + (y1 - y0) * t), 4, 1, 0xd4d0c8); }
		}
	}
	else if (way == PH_ROPE && S.pano.ph != PA_STUCK)
	{
		long rx = X(shaftCX(e->id) - (CAR_W_ / 2.0 + 10)), ay = Y(FLOOR_Y(hissdata[e->id].topF) - CAR_H - 30), endX, endY;
		double k = S.pano.ph == PA_RIG ? klamp(1 - (S.pano.t - S.t) / 6, 0, 1) : 1;
		box(rx - 3, ay - 3, 7, 5, 0xffd23f); R(rx - 6, ay - 6, 13, 2, INK);
		endY = rp ? Y(rpy) + 2 : jr(ay + (carBot - ay) * k); endX = rp ? X(rpx) : rx;
		line(rx, ay + 2, endX, endY, 0xff8c42);
		if (!rp && k >= 1) R(rx - 1, carBot - 2, 3, 2, 0xff8c42);
	}
	if (rider && rp)
	{
		long sx = X(rpx) - PERSON_W / 2, sy = Y(rpy) + jr(sin(anim * 3 + rider->id) * (way == PH_ROPE ? 1 : 0));
		rita_person(rider, sx, sy, 1, 0, 1, rider->mood, 0);
		if (way == PH_ROPE) { R(sx + 2, sy + 11, PERSON_W - 4, 1, 0xff8c42); R(sx + PERSON_W / 2, sy + 9, 1, 4, 0xff8c42); }
	}
}

/* ---------- vattnet längs schaktväggarna ---------- */
static void lackan(void)
{
	int k, i;
	if (!S.leak.finns || S.leak.ph == LK_DONE || S.leak.shut) return;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		long sx;
		if (!wetIn(e)) continue;
		sx = X(hissdata[k].shaftX);
		for (i = 0; i < S.leak.nwet; i++)
		{
			int f = S.leak.wet[i], o;
			long ya, yb, y;
			if (f < e->minF || f > e->maxF) continue;
			ya = Y(FLOOR_Y(f + 1)); yb = Y(FLOOR_Y(f));
			if (yb < 0 || ya > yta->h) continue;
			for (o = 0; o < 2; o++)
			{
				long ox = o ? SHAFT_W / PX - 4 : 2;
				for (y = ya; y < yb; y += 4) { double kk = fmod(anim * 3 + y * 0.07 + ox, 1); RA(sx + ox, y + jr(kk * 4), 2, 3, 0x3f7cff, 0.75); }
			}
		}
	}
}

/* ---------- blåljusen i entrén och återsamlingsplatsen ---------- */
static int skyltar(const char **s, long *cx, unsigned long *col)
{
	int n = 0;
	long x1 = X(INNER_X1);
	if (S.brigade.finns || (S.fire.finns && S.fire.brigade)) { s[n] = "BRANDK\201REN"; cx[n] = x1 - 58; col[n] = 0xc81e3a; n++; }
	if (ambulans_syns()) { s[n] = "AMBULANS"; cx[n] = x1 - 50; col[n] = 0x2ec4b6; n++; }
	if (S.heist.finns && S.heist.police && !(S.heist.ph == KU_DONE && !S.heist.caught)) { s[n] = "POLISEN"; cx[n] = x1 - 50; col[n] = 0x2a5db0; n++; }
	return n;
}
static void lobbySign(const char *vem)
{
	const char *s[3];
	long cx[3], top = Y(FLOOR_Y(LOBBY + 1) + 4);
	unsigned long col[3];
	int n = skyltar(s, cx, col), i;
	for (i = 0; i < n; i++) if (strcmp(s[i], vem) == 0) etikett(s[i], cx[i], top + 12 + i * 11, 0xffffff, col[i], MITTEN);
}
/* skyltarna bokar sin plats innan folket i hallen ritas (reserveLobbySigns): namnbrickor och bubblor flyttar sig */
void rita_inc_boka_skyltar(void)
{
	const char *s[3];
	long cx[3], top = Y(FLOOR_Y(LOBBY + 1) + 4);
	unsigned long col[3];
	int n = skyltar(s, cx, col), i;
	for (i = 0; i < n; i++) { long w = text_w(s[i]) + 5; plats_boka(jr(cx[i] - w / 2.0), top + 12 + i * 11, w, 9); }
}
/* ambulansen: blått blinkljus i entrén medan personalen är i huset (drawMedicPx) */
static void ambulansen(void)
{
	long top = Y(FLOOR_Y(LOBBY + 1) + 4), bot = Y(FLOOR_Y(LOBBY) - 4), x0 = X(LAND_X0), x1 = X(INNER_X1);
	int on = sin(anim * 12) > 0;
	if (!ambulans_syns() || bot < 0 || top > yta->h) return;
	if (on) RA(x0, top, x1 - x0, bot - top, 0x3c78ff, 0.12);
	box(x1 - 22, top + 3, 7, 5, on ? 0x3f7cff : 0x1b2a6e);
	lobbySign("AMBULANS");
}
static void polisen(void)
{
	int on = sin(anim * 10) > 0, i;
	if (!S.heist.finns || !S.heist.police || (S.heist.ph == KU_DONE && !S.heist.caught)) return;
	for (i = 0; i < (S.heist.plan == KP_GARAGE && DOCK >= 0 ? 2 : 1); i++)
	{
		int f = i ? DOCK : LOBBY;
		long top = Y(FLOOR_Y(f + 1) + 4), bot = Y(FLOOR_Y(f) - 4), x0 = X(LAND_X0), x1 = X(INNER_X1);
		if (bot < 0 || top > yta->h) continue;
		RA(x0, top, x1 - x0, bot - top, 0x3c78ff, on ? 0.12 : 0.04);
		box(x1 - 32, top + 3, 7, 5, on ? 0x3f7cff : 0x1b2a6e); box(x1 - 22, top + 3, 7, 5, on ? 0x1b2a6e : 0x3f7cff);
		if (f == LOBBY) lobbySign("POLISEN");
		else etikett("INSATSSTYRKAN", x1 - 66, top + 12, 0xffffff, 0x2a5db0, MITTEN);
	}
}
static void brandkaren(void)
{
	long top = Y(FLOOR_Y(LOBBY + 1) + 4), bot = Y(FLOOR_Y(LOBBY) - 4), x0 = X(LAND_X0), x1 = X(INNER_X1), fy;
	int i, n = 0;
	char t[24];
	if (bot < 0 || top > yta->h) return;
	if (S.brigade.finns || (S.fire.finns && S.fire.brigade))
	{
		int on = sin(anim * 11) > 0;
		if (on) RA(x0, top, x1 - x0, bot - top, 0xff2d55, 0.10); else RA(x0, top, x1 - x0, bot - top, 0x3c78ff, 0.10);
		box(x1 - 32, top + 3, 7, 5, on ? 0xff2d55 : 0x7a2033); box(x1 - 22, top + 3, 7, 5, on ? 0x1b2a6e : 0x3f7cff);
		lobbySign("BRANDK\201REN");
	}
	fy = Y(SURF(LOBBY)) + 1;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->state != P_ASSEMBLY) continue;
		if (n < 7) rita_person(p, x0 + 1 + n * 5 - (n % 2), fy - PERSON_H - (n % 2) * 2, 0, 0, 1, p->mood, 0);
		n++;
	}
	if (!n) return;
	{
		long v = n, m = 0;
		char tal[8];
		strcpy(t, "\201TERSAMLING ");
		do { tal[m++] = (char)('0' + v % 10); v /= 10; } while (v);
		while (m) { long l = (long)strlen(t); t[l] = tal[--m]; t[l + 1] = 0; }
	}
	etikett(t, x0 + 2, fy - PERSON_H - 12, 0xffffff, 0xc81e3a, VANSTER);
}

/* ---------- röken: förvarningen och branden ---------- */
static void roken(void)
{
	int i;
	long top;
	if (!S.fire.finns)
	{
		double k0;
		if (!S.warn.finns || S.warn.type != INC_FIRE) return;
		k0 = klamp((S.t - S.warn.t0) / (S.warn.until - S.warn.t0), 0, 1); top = (long)(FLOOR_Y(S.warn.floor + 1) + 4);
		for (i = 0; i < 4; i++)
		{
			double k = fmod(anim * 0.3 + i / 4.0, 1), x = DOOR_X + 6 + i * 9 + sin(anim * 1.5 + i) * 4;
			int r = 2 + (int)jr(k * 2);
			rokpuff(X(x) - 2, Y(top + 40 - k * 40) - 2, r, (1 - k) * 0.25 * (0.4 + k0));
		}
		return;
	}
	top = (long)(FLOOR_Y(S.fire.floor + 1) + 4);
	{
		double prog = fireProg();
		for (i = 0; i < 14; i++)
		{
			double k = fmod(anim * 0.35 + i / 14.0, 1), x = 120 + (i * 37) % 820 + sin(anim + i) * 10, y;
			int r;
			if (x < LAND_X0 - 20) continue;
			y = top + 30 - k * FLOOR_H * 1.8; r = (int)jr((10 + k * 22) / PX);
			rokpuff(X(x) - r, Y(y) - r, r, (1 - k) * 0.55 * (1 - prog));
		}
	}
}

/* ---------- strömavbrottet: mörker, nödljus, reservkraft och de instängda ---------- */
static void trappedPx(void)
{
	int k, i;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		long x, yt, sx, sy;
		int help, knock;
		if (!trappedInOutage(e)) continue;
		x = X(hissdata[k].shaftX + 4); yt = Y(FLOOR_Y(e->pos + (e->deck2 ? 1 : 0)) - 4) - CHH;
		if (yt > yta->h + 40 || yt < -60) continue;
		RA(x + 2, yt + 2, CW - 4, CHH - 4, 0xffd678, 0.16);
		R(x + CW / 2 - 2, yt + 1, 5, 1, 0xffe9a8);
		sx = x + 6 + jr((sin(anim * 1.3 + e->id) + 1) / 2 * (CW - 14)); sy = yt + 9;
		for (i = 0; i < 9; i++) RA(sx - i / 3, sy + i, 1 + (long)floor(i / 1.5), 1, 0xfff6a8, 0.35);
		help = sin(anim * 4 + e->id) > 0; knock = sin(anim * 2.3 + e->id * 1.7) > 0.6;
		if (help) etikett("HJ\200LP!", x + CW / 2, yt - 11, 0xffffff, 0xff2d55, MITTEN);
		else if (knock) etikett("KNACK KNACK", x + CW / 2, yt + CHH / 2 - 4, 0xffffff, INK, MITTEN);
	}
}
static void morkret(void)
{
	long x0 = X(LAND_X0 - 20), yr = Y(ROOF_Y - 4), yb = Y(BASE_Y);
	int f;
	if (S.power)
	{
		double k;
		if (S.warn.finns && S.warn.type == INC_POWER && vrand(0, 1) < 0.3) RA(x0, yr, BILD_B, yb - yr, 0x08041c, vrand(0.15, 0.45));
		k = !DEF(S.powerBack) ? 1 : (S.t - S.powerBack) / 3.0;
		if (k >= 1) return;
		for (f = (int)floor(k * FLOORS); f < FLOORS; f++)
		{
			long top = Y(FLOOR_Y(f + 1) + 4), bot = Y(FLOOR_Y(f) + 4);
			if (bot < 0 || top > yta->h) continue;
			RA(x0, top, BILD_B, bot - top, 0x08041c, 0.55);
		}
		return;
	}
	RA(x0, yr, BILD_B, yb - yr, 0x08041c, S.outage.finns && S.outage.gen ? 0.48 : 0.62);
	{
		int on = sin(anim * 5) > 0;
		for (f = 0; f < FLOORS; f++)
		{
			long top = Y(FLOOR_Y(f + 1) + 4);
			if (top < -60 || top > yta->h) continue;
			if (on) RA(X(INNER_X1) - 15, top + 2, 7, 7, 0xff5d52, 0.35);
			R(X(INNER_X1) - 13, top + 4, 3, 3, on ? 0xff5d52 : 0x5a1e2a);
		}
	}
	trappedPx();
	if (S.outage.finns && S.outage.gen)
	{
		long gx = X(UX1 - 40), gy = Y(ROOF_Y - 70);
		int i;
		box(gx - 15, gy, 30, 11, PAL_green); rtext(gx, gy + 2, "RESERV", 0xffffff, MITTEN, -1);
		for (i = 0; i < 2; i++) { double k = fmod(anim * 0.9 + i * 0.5, 1); rokpuff(gx + 9, gy - 4 - jr(k * 10), 2 + (int)jr(k * 2), 1 - k); }
	}
}

/* ---------- stormen: mörkare himmel, regn och blixtar ---------- */
static void vadret(void)
{
	double w = windAt(), dim;
	int warn = S.warn.finns && S.warn.type == INC_STORM, i, n, slant;
	dim = S.storm.finns ? 0.18 * klamp(w / 0.8, 0.3, 1) : warn ? 0.18 * klamp((S.t - S.warn.t0) / (S.warn.until - S.warn.t0), 0, 1) : 0;
	if (dim > 0) RA(0, 0, BILD_B, yta->h, 0x141830, dim);
	if (!S.storm.finns) return;
	n = (int)jr(40 + w * 80); slant = (int)jr(1 + w * 3);
	for (i = 0; i < n; i++)
	{
		long rx = jr(fmod(i * 97 + anim * (60 + w * 90), BILD_B + 40)) - 20, ry = jr(fmod(i * 53 + anim * 260, yta->h + 20)) - 10;
		RA(rx, ry, 1, 3, 0xb4c8ff, 0.35); RA(rx + slant, ry + 3, 1, 2, 0xb4c8ff, 0.25);
	}
}
static void blixten(void)
{
	double since;
	if (!S.storm.finns) return;
	since = DEF(S.storm.struck) ? S.t - S.storm.struck : 1e9;
	if (since < 0.6)
	{
		long bx = X(SHAFT_X0 + 60), by = Y(ROOF_Y - 400), ty = Y(ROOF_Y - 40);
		RA(0, 0, BILD_B, yta->h, 0xffffff, 0.55 * (1 - since / 0.6));
		while (by < ty) { long nx = bx + jr(vrand(-5, 5)), ny = by + jr(vrand(4, 9)); if (ny > ty) ny = ty; line(bx, by, nx, ny, 0xffffff); bx = nx; by = ny; }
	}
	else if (vrand(0, 1) < 0.006) RA(0, 0, BILD_B, yta->h, 0xffffff, 0.25);
}

/* ---------- banderollerna överst ---------- */
static void banderoller(void)
{
	char t[3][64];
	unsigned long col[3];
	int n = 0, i;
	if (S.fire.finns)
	{
		Text b = Tx("BRAND P\201 V\201NING {0}{1}", vaningsdata[S.fire.floor].etikett, !S.fire.brigade ? "" : DEF(S.fire.outAt) ? " \320 BRANDK\201REN SL\200CKER" : " \320 BRANDK\201REN G\201R IN");
		strncpy(t[n], T_str(&b), sizeof(t[n]) - 1); t[n][sizeof(t[n]) - 1] = 0;
		col[n++] = 0xff2d55;
	}
	if (!S.power) { strcpy(t[n], S.outage.finns && S.outage.gen ? "STR\205MAVBROTT \320 RESERVKRAFT" : "STR\205MAVBROTT"); col[n++] = 0x6366f1; }
	if (S.storm.finns) { strcpy(t[n], S.storm.mode == SM_SWAY ? "STORM \320 SVAJL\200GE" : "STORM"); col[n++] = 0x2a5db0; }
	for (i = 0; i < n; i++)
	{
		int on = sin(anim * 6) > -0.3, sc = text_w(t[i]) * 2 + 16 <= BILD_B - 4 ? 2 : 1;
		long w = text_w(t[i]) * sc + 16, h = sc == 2 ? 16 : 11, y = 6 + i * 18, x = BILD_B / 2 - w / 2;
		pill(x, y, w, h, on ? col[i] : INK);
		rtext_skala(BILD_B / 2.0, y + 2, t[i], on ? 0xffffff : col[i], MITTEN, -1, sc);
	}
}

/* sist av allt (efter taket) */
void rita_inc_banderoller(void) { banderoller(); }

/* efter folket i hallarna, i samma ordning som renderPixel i pixel.js */
void rita_inc_sent(double timme, double dt)
{
	(void)timme; (void)dt;
	vs = (unsigned long)(anim * 1000);
	maskkrav = 0;
	lackan();
	pano();
	vadret();
	ambulansen();
	brandkaren();
	polisen();
	roken();
	morkret();
	blixten();
}
