/*
 * Spelarens åtgärder (ACTIONS och act() i actions.js): allt spelaren gör som påverkar simuleringen går hit. Ett val
 * på ett incidentkort gäller tills incidenten är över (spelaren_valde), och driftchefen bestämmer inte under tiden.
 */
#include <string.h>

#include "karna.h"
#include "drift.h"

void startFan(Hiss *e);
void orderService(Hiss *e);
void incStartRescue(Hiss *e);
int incCanRescue(Hiss *e);
int heistChoice(int vad);
static Hiss *bil(int id) { return id >= 0 && id < HISSAR ? &S.elevators[id] : 0; }

void act_brandlage(int m)
{
	static const char *const TEXT[3] = { "Normal drift i branden", "Brand\214terkallning", "Brandzon" };
	if (!S.fire.finns) return;
	setFireMode(m);
	spelaren_valde("fire", INC_FIRE, -1, Tx(TEXT[m]));
}
void act_reservkraft(void)
{
	if (!S.outage.finns) return;
	startGenerator();
	spelaren_valde("power", INC_POWER, -1, Tx("Reservkraften startad"));
}
void act_autoraddning(void)
{
	if (!S.outage.finns) return;
	toggleAutoRescue(!S.outage.autoR);
	spelaren_valde("power", INC_POWER, -1, Tx("Auto-r\212ddning {0}", oversatt(S.outage.autoR ? "p\214" : "av")));
}
void act_nodsank(int id)
{
	Hiss *e = bil(id);
	if (!S.outage.finns || !e) return;
	incStartRescue(e);
	spelaren_valde("power", INC_POWER, id, Tx("N\232ds\212nk {0}", e->name));
}
void act_ur_drift(int id)
{
	Hiss *e = bil(id);
	if (!e) return;
	e->off = !e->off;
	logg(LOGG_ALERT, e->id, -1, "{0} {1}", e->name, T_in(Tx(e->off ? "tas ur drift \320 k\232r klart sina passagerare men tar inga nya" : "\212r i drift igen")));
}
void act_styrlogik(int k)
{
	static const char *const STRAT[6] = { "SMART", "RUSNING", "ENERGISN\201L", "N\200RMAST", "KAOS", "KNAPPAR" };
	if (k < 0 || k > 5) return;
	changeStrategy(k);
	spelaren_valde("strategy", -1, -1, Tx("{0}", STRAT[k]));
}
void act_slumpen(int v)
{
	int harW = S.warn.finns, wc = S.warn.car;
	if (S.incLevel == v || v < 0 || v > 3) return;
	S.incLevel = v;
	{
		/* (en förvarning som pågår får fortsätta) */
		struct { char finns; int type, floor, car; double t0, until; } W;
		memcpy(&W, &S.warn, sizeof(W));
		planIncidents(hour());
		if (v) memcpy(&S.warn, &W, sizeof(W));
		else if (harW && wc != SAKNAS) S.elevators[wc].creak = 0;
	}
	{
		static const char *const NAMN[4] = { "Av", "Lugnt", "Normalt", "Kaos" };
		if (!v) logg(LOGG_SYS, -1, -1, "Slumpen: {0}{1}", NAMN[v], " \320 inga fler incidenter av sig sj\212lva i dag");
		else if (S.nincPlan == 1) logg(LOGG_SYS, -1, -1, "Slumpen: {0}{1}", NAMN[v], " \320 en incident kvar i dagens tidtabell");
		else logg(LOGG_SYS, -1, -1, "Slumpen: {0}{1}", NAMN[v], T_in(Tx(" \320 {0} incidenter kvar i dagens tidtabell", taltext(S.nincPlan))));
	}
}
void act_chef(int on)
{
	int i;
	if (S.chiefOn == !!on) return;
	S.chiefOn = (char)!!on;
	logg(LOGG_CHIEF, -1, -1, on ? "{0} g\214r tillbaka till kontrollbordet \320 huset sk\232ter sig sj\212lvt" : "{0} g\214r p\214 rast \320 alla beslut v\212ntar p\214 dig", chef_namn(hour()));
	for (i = 0; i < S.npeople; i++) { Person *p = S.people[i]; if (p->crewId >= 0 && p->state == P_OFFICE && p->role == ROLL_DRIFTCHEF) p->timer = 0; }
}
void act_tillbaka(const char *nyckel) { chef_tillbaka(nyckel); }
void act_storm(int m)
{
	if (!S.storm.finns) return;
	setStormMode(m);
	spelaren_valde("storm", INC_STORM, -1, m == SM_SWAY ? Tx("Svajl\212ge") : Tx("K\232r som vanligt"));
}
void act_flakt(int id)
{
	Hiss *e = bil(id);
	char nyckel[12];
	if (!e) return;
	startFan(e);
	strcpy(nyckel, "heat"); nyckel[4] = (char)('0' + id); nyckel[5] = 0;
	if (e->hot) spelaren_valde(nyckel, INC_HEAT, id, Tx("Extrafl\212kten i {0}", e->name));
}
void act_service(int id) { Hiss *e = bil(id); if (e) orderService(e); }
void act_kupp(int vad)
{
	static const char *const TEXT[7] = { "Klipp str\232mmen", "V\212nta ut dem", "Storma via garaget", "Storma via taket", "Stoppa tunnelbanan", "L\214t t\214get g\214", "G\214 in nu!" };
	if (!heistChoice(vad)) return;
	if (vad == KH_STOP) delayTrainPublic();
	spelaren_valde("heist", INC_HEIST, -1, Tx(TEXT[vad]));
}
void act_gondol(int how)
{
	static const char *const TEXT[4] = { "", "In genom lastluckan", "Vaktm\212staren vevar upp gondolen", "R\212ddningstj\212nsten firar ner honom" };
	if (!setGondolaHow(how)) return;
	spelaren_valde("gondola", INC_GONDOLA, -1, Tx(TEXT[how]));
}
void act_hund(int lock)
{
	if (!setDogLock(lock)) return;
	spelaren_valde("dog", INC_DOG, -1, lock ? Tx("Sp\212rra hissarna d\212r hunden \212r") : Tx("L\214t hunden \214ka"));
}
void act_lacka(int m)
{
	if (!setLeakMode(m)) return;
	spelaren_valde("leak", INC_LEAK, -1, m == LK_STOP ? Tx("Hissarna i de bl\232ta schakten st\214r still") : Tx("Hissarna i de bl\232ta schakten k\232r vidare"));
}
void act_krasch(int m)
{
	if (!setCrashMode(m)) return;
	spelaren_valde("crash", INC_CRASH, -1, m == KR_BOOTMODE ? Tx("Hiss-O-Matic startas om") : Tx("Hissarna g\214r i n\232dl\212ge"));
}
void act_rulltrappa(int m)
{
	if (!setRulltrappaMode(m)) return;
	spelaren_valde("rulltrappa", INC_RULLTRAPPA, -1, m == RT_CLOSE ? Tx("Rulltrappan sp\212rras av") : Tx("Folk f\214r g\214 i rulltrappan"));
}
void act_tunnel(int m)
{
	if (!setTunnelMode(m)) return;
	spelaren_valde("tunnel", INC_TUNNEL, -1, m == TU_BUS ? Tx("Ers\212ttningsbussar p\214 gatan") : Tx("Vi v\212ntar p\214 t\214get"));
}
void act_panik(int m)
{
	if (!setPanicMode(m)) return;
	spelaren_valde("panic", INC_PANIC, -1, m == PN_CRANK ? Tx("Teknikern vevar ner korgen") : Tx("Vi pratar med dem i n\232dtelefonen"));
}
void act_fest(int m)
{
	if (!setPartyMode(m)) return;
	spelaren_valde("party", INC_PARTY, -1, m == PF_VARU ? Tx("Ballongerna tar varuhissen") : Tx("G\212sterna \214ker vilken hiss som helst"));
}
void act_pano(int how)
{
	if (!S.pano.finns || !setPanoHow(how, 3)) return;
	spelaren_valde("pano", INC_PANO, S.pano.car, how == PH_ROPE ? Tx("Firas ner med rep fr\214n taket") : Tx("Stegbilen fr\214n gatan"));
}
/* flyttkortet (moveRoute, moveBlankets och moveWind i actions.js) */
void act_flyttvag(int r)
{
	static const char *const TEXT[3] = { "l\214t styrningen planera", "allt i varuhissen", "tungt med hissbalken" };
	if (!moveExists() || r < MR_AUTO || r > MR_BALK) return;
	setMoveRoute(r);
	spelaren_valde("move", -1, -1, Tx("Flytten: {0}", oversatt(TEXT[r])));
}
void act_filtar(int on) { setMoveBlankets(on); }
void act_installning(int nyckel, int v)
{
	if (nyckel == 0 && v >= 0 && v <= 2) S.mistakes = v;
	else if (nyckel == 1 && (v == 0 || v == 1)) S.maint = v;
}
void act_blast(int c)
{
	if (!moveExists()) return;
	setMoveWind(c);
	spelaren_valde("move", -1, -1, c == WIND_VARU ? Tx("Lasset vid luckan i varuhissen") : Tx("Lasset vid luckan v\212ntar"));
}

/* Framkalla i en viss hiss (carActs i hud.js: act('trigger', typ, hiss)) */
int act_framkalla_hiss(int typ, int id)
{
	Hiss *e = bil(id);
	if (!e) return 0;
	switch (typ)
	{
	case INC_FAULT: return triggerFault(e);
	case INC_HEAT: return triggerHeat(e);
	case INC_CABLE: return triggerCable(e);
	case INC_PANO: return triggerPano();
	}
	return 0;
}
/* turistbussen (bus i input.js): kommer den inte säger skylten varför, och loggen berättar */
int act_buss(void)
{
	double x = 250 + 200, y = K_FLOOR_Y(V_LOBBY) - 4 - 90;   /* (i hallen: VIEW.x0 + 200, surf(LOBBY) - 90) */
	int n;
	if (S.fire.finns) return 0;
	n = spawnBus();
	if (n < 0) return 0;
	if (!n)
	{
		double h = busFrom(hour());
		if (h < 0) fx(x, y, "ST\200NGT \320 KOM IMORGON!", 0xff5d52, 2.5, 24);
		else fx_text(x, y, Tx("F\205RST KL {0}!", klocka(h)), 0xff5d52, 2.5, 24);
		if (h < 0) logg(LOGG_SYS, -1, -1, "Bussen v\212nde \320 takterrassen och Sky Caf\216 hinner inte ta emot en tur till i dag");
		else logg(LOGG_SYS, -1, -1, "Bussen v\212nde \320 takterrassen och Sky Caf\216 \212r st\212ngda, Stadsturen kan komma fr\214n {0}", klocka(h));
		return 0;
	}
	fx(x, y, "TURISTBUSS!", 0xff8c42, 2, 30);
	return 1;
}
/* Framkalla på en viss våning (trig:fire:f och trig:leak:f i JS) */
int act_framkalla_vaning(int typ, int f)
{
	if (typ == INC_FIRE) { if (S.fire.finns) return 0; startFire(f); return 1; }
	if (typ == INC_LEAK) return startLeakAt(f);
	return 0;
}
/* en besökare kommer till våningen (visitor i input.js; act('visitor', f, x)) */
long act_besokare(int f)
{
	Person *p;
	if (S.fire.finns || f < 0 || f >= V_FLOORS) return -1;
	p = spawnVisitor(f, 60 + 60 > K_WAIT_X1 - 20 ? K_WAIT_X1 - 20 : 60 + 60, SAKNAS, 0);   /* (BX0 + 60, inom BX0 + 40 … WAIT_X1 - 20) */
	if (!p) { fx(120, K_FLOOR_Y(f) - 4 - 70, "ST\200NGT!", 0xff5d52, 1.2, 0); return -1; }
	fx(120, K_FLOOR_Y(f) - 4 - 70, "+1!", 0x7cf06b, 1.2, 0);
	return p->id;
}
/* knappen i Framkalla är grå (trig.off i incui.js) */
int trig_av(int typ)
{
	Hiss *P = 0;
	int k;
	switch (typ)
	{
	case INC_FIRE: return S.fire.finns;
	case INC_PANO:
		for (k = 0; k < HISSAR; k++) if (S.elevators[k].facade) P = &S.elevators[k];
		return !P || S.pano.finns || P->panoNext || !panoCandidate(P);
	case INC_HEIST: return S.heist.finns || heist_vantar();
	case INC_GONDOLA: return S.gondola.finns || !gondolaCandidate();
	case INC_DOG: return S.dog.finns || !dogPossible();
	case INC_LEAK: return S.leak.finns || !leakPossible();
	case INC_CRASH: return !crashPossible();
	case INC_TUNNEL: return !tunnelPossible();
	case INC_PANIC: return !panicPossible();
	case INC_PARTY: return !partyPossible();
	case INC_RULLTRAPPA: return !rulltrappaPossible();
	case TRIG_BUSS: return S.fire.finns || S.tour.finns;
	case TRIG_VISNING: return visning_fas() >= 0;
	}
	return 0;
}
/* Framkalla: incidenten bryter ut direkt (som act('trigger', typ) utan mål) – 0 om den inte går nu */
int act_framkalla(int typ)
{
	switch (typ)
	{
	case INC_FIRE: if (S.fire.finns) return 0; startFire(-1); return 1;
	case INC_POWER: if (!S.power) return 0; startOutage(); return 1;
	case INC_FAULT: return triggerFault(0);
	case INC_STORM: if (!startStorm()) return 0; incidentStarted(-1); return 1;
	case INC_HEAT: return triggerHeat(0);
	case INC_CABLE: return triggerCable(0);
	case INC_PANO: return triggerPano();
	case INC_HEIST: return orderHeist();
	case INC_GONDOLA: return triggerGondola();
	case INC_DOG: return startDog();
	case INC_LEAK: return startLeak();
	case INC_CRASH: return startCrash();
	case INC_TUNNEL: return startTunnel();
	case INC_PANIC: return startPanic();
	case INC_PARTY: return startParty();
	case INC_RULLTRAPPA: return startRulltrappa();
	case TRIG_BLIXT: return strikeNow();
	case TRIG_AMBULANS: return medicalNow();
	case TRIG_FLYTT: return moveNow();
	case TRIG_VIP: return vipNow();
	case TRIG_TAG: return delayTrainPublic();
	case TRIG_KYLA: return setWeather(1);
	case TRIG_VARME: return setWeather(0);
	case TRIG_KAOS: return startChaos();
	case TRIG_BUSS: return act_buss();
	case TRIG_VISNING: return orderVisning(0);
	}
	return 0;
}
