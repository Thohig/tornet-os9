/*
 * Rulltrappan stannar (rulltrappa.js): nödstoppet löser ut och rulltrappan mellan entrén och mellanplanet
 * tvärstannar – den som står i den snubblar till. Vaktmästaren letar efter det som löste ut nödstoppet och startar
 * den igen. Under tiden får folk gå i den (walk) eller så spärras den av (close); folk.c läser läget.
 */
#include "karna.h"

static Strom *RT_;                        /* stream('rulltrappa') */
void rulltrappa_init(void) { if (!RT_) RT_ = strom("rulltrappa"); }

#define ESC_FOOT (K_DOOR_X + 162)

int escalatorStopped(void) { return S.rulltrappa.finns && S.rulltrappa.ph == RT_STOPP; }
int escalatorClosed(void) { return escalatorStopped() && S.rulltrappa.mode == RT_CLOSE; }
/* de som är i rulltrappan just nu (åker, eller går i den när den står still) */
int onEscalator(Person *utom)
{
	int i, n = 0;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p != utom && !p->dead && p->escalator && p->state == P_INSTAIRS) n++;
	}
	return n;
}
int rulltrappaPossible(void) { return V_MEZZ >= 0 && !S.rulltrappa.finns && !S.fire.finns && S.power; }

static Person *callEsc(void) { return callJanitor(DUTY_RULLTRAPPA, V_LOBBY, ESC_FOOT, 0); }

/* slumpen: nödstoppet löser ut (0 om det inte går nu) */
int startRulltrappa(void)
{
	int i;
	if (!rulltrappaPossible()) return 0;
	S.rulltrappa.finns = 1; S.rulltrappa.t0 = S.t; S.rulltrappa.ph = RT_STOPP; S.rulltrappa.mode = RT_INGEN;
	S.rulltrappa.fixT = 0; S.rulltrappa.fixLen = s_rand(RT_, 25, 45);
	S.rulltrappa.cause = (int)s_pick(RT_, 5);   /* (orsaken: CAUSES) */
	S.rulltrappa.walked = 0; S.rulltrappa.stumbled = 0; S.rulltrappa.peak = 0;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->dead || !p->escalator || p->state != P_INSTAIRS) continue;
		S.stats.stumbles++; S.rulltrappa.stumbled++;
		if (p->mood < 1) p->mood = 1;
		p->timer += 2; p->escT = (DEF(p->escT) && p->escT ? p->escT : 1.6) + 2;
		pev(p, "Rulltrappan tv\212rstannar \320 snubblar till och f\214r g\214 resten");
	}
	S.rulltrappa.jan = callEsc()->id;
	if (S.rulltrappa.stumbled) fx(ESC_FOOT + 70, K_FLOOR_Y(V_LOBBY) - 60, "OJ!", 0xffe14d, 1.2, 0);
	if (S.rulltrappa.stumbled) logg(LOGG_ALERT, -1, -1, "Rulltrappan tv\212rstannade \320 {0} snubblade till", taltext(S.rulltrappa.stumbled));
	else logg(LOGG_ALERT, -1, -1, "Rulltrappan tv\212rstannade \320 n\232dstoppet har l\232st ut");
	incidentStarted(V_LOBBY);
	return 1;
}
int setRulltrappaMode(int mode)
{
	if (!S.rulltrappa.finns || S.rulltrappa.ph != RT_STOPP) return 0;
	if (S.rulltrappa.mode == mode) return 1;
	S.rulltrappa.mode = mode;
	logg(LOGG_ALERT, -1, -1, mode == RT_CLOSE ? "Rulltrappan sp\212rras av \320 alla tar expressens nedre d\212ck fr\214n entr\216n" : "Folk f\214r g\214 i den stillast\214ende rulltrappan");
	return 1;
}
void walkedEscalator(void) { if (S.rulltrappa.finns) S.rulltrappa.walked++; }

static void restart(Person *jan)
{
	static const char *const CAUSES[5] = { "en paraplyspets som fastnat i kammen", "ett barn som tryckte p\214 den r\232da knappen", "en tappad mobil mellan stegen",
		"ett skosn\232re som drogs in i kammen", "en resv\212ska som v\212lte l\212ngst upp" };
	const char *c = CAUSES[S.rulltrappa.cause];
	S.rulltrappa.ph = RT_KLAR;
	dutyDone(jan);
	pev(jan, "Hittade felet: {0} \320 rulltrappan rullar igen", c);
	logg(LOGG_ALERT, -1, jan->id, "{0} hittade {1} \320 rulltrappan rullar igen", pnamn(jan), c);
	S.rulltrappa.finns = 0;
	incidentOverT(INC_RULLTRAPPA, Tx("Rulltrappan rullar igen"), Tx("Den stod still i {0} s. {1}", taltext(jsround(S.t - S.rulltrappa.t0)),
		S.rulltrappa.mode == RT_CLOSE ? "Den var avsp\212rrad \320 alla tog expressens nedre d\212ck."
		: T_in(Tx("{0} gick i den stillast\214ende rulltrappan, som mest {1} samtidigt.", taltext(S.rulltrappa.walked), taltext(S.rulltrappa.peak)))), V_LOBBY, -1);
}

void rulltrappaTick(double dt)
{
	Person *jan;
	if (!S.rulltrappa.finns || S.rulltrappa.ph != RT_STOPP) return;
	{ int n = onEscalator(0); if (n > S.rulltrappa.peak) S.rulltrappa.peak = n; }
	jan = personById(S.rulltrappa.jan);
	if (!jan || jan->dutyKind != DUTY_RULLTRAPPA) { jan = callEsc(); S.rulltrappa.jan = jan->id; }
	if (onDuty(jan, DUTY_RULLTRAPPA) && (S.rulltrappa.fixT += dt) >= S.rulltrappa.fixLen) restart(jan);
}
void rulltrappaReset(void) { S.rulltrappa.finns = 0; }

/* driftchefen: går det att gå i den, eller spärras den av när kön växer? */
#define ESC_CROWD 5
void rulltrappaChiefTick(int on)
{
	double h;
	int rush;
	if (!S.rulltrappa.finns) { beslut_slut("rulltrappa"); }
	if (!on || !chef_fri("rulltrappa") || !S.rulltrappa.finns || S.rulltrappa.ph != RT_STOPP || S.t - S.rulltrappa.t0 < 3) return;
	h = hour(); rush = (h >= 7 && h < 9.5) || (h >= 15.5 && h < 18);
	if (!har_beslut("rulltrappa"))
	{
		if (rush && setRulltrappaMode(RT_WALK))
		{
			beslut("rulltrappa", INC_RULLTRAPPA, -1, Tx("Folk f\214r g\214 i rulltrappan"), Tx("det \212r rusning \320 vi beh\232ver b\214da d\212cken p\214 expressen"), Tx("G\214 i den, det \212r bara trappsteg!"));
		}
		else if (setRulltrappaMode(RT_CLOSE))
		{
			beslut("rulltrappa", INC_RULLTRAPPA, -1, Tx("Rulltrappan sp\212rras av"), Tx("det \212r lugnt \320 nedre d\212cket r\212cker, och ingen ska snubbla i en stillast\214ende rulltrappa"), Tx("Sp\212rra av den."));
		}
		return;
	}
	if (S.rulltrappa.mode == RT_WALK && onEscalator(0) >= ESC_CROWD && setRulltrappaMode(RT_CLOSE))
		beslut("rulltrappa", INC_RULLTRAPPA, -1, Tx("Nu sp\212rras rulltrappan av"), Tx("{0} tr\212ngs i den stillast\214ende rulltrappan", taltext(onEscalator(0))), Tx("Det \212r f\232r tr\214ngt \320 sp\212rra av!"));
}
