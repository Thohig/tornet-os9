/* Incidenterna (incidents.js, systems.js) och det de behöver från resten av kärnan. */
#ifndef INCIDENTER_H
#define INCIDENTER_H

#include "karna.h"

/* incidenter.c */
void incidenter_init(void);
Strom *incStrom(void);
void planIncidents(double from);
void incidentTick(double dt);
void incidentStarted(int floor);   /* floor -1 = ingen våning */
extern void (*sim_incident)(int floor);
void incidentOver(int type);
int panoCandidate(Hiss *e);
void startFire(int f);
void setFireMode(int m);
void fireTick(void);
void brigadeTick(void);
void ffNext(Person *p, Nasta *n);
void startOutage(void);
void outageTick(double dt);
void startGenerator(void);
void toggleAutoRescue(int on);

/* drift.c (service.js, weather.js) */
int triggerFault(Hiss *target);
int triggerHeat(Hiss *target);
int triggerCable(Hiss *target);
int cableCandidate(Hiss *e);
int snapDue(Hiss *e);
void snapCable(Hiss *e);
void snapStep(Hiss *e, double dt);
int crankDown(Person *t, int fire);
int fireCrank(Person *t);
int startStorm(void);
void setStormMode(int m);
double windAt(void);
double windMs(void);

/* fasad.c (pano.js) */
void fasad_init(void);
int panoDue(Hiss *e);
void panoStick(Hiss *e);
int setPanoHow(int how, int by);
void rescueNext(Person *p, Nasta *n);
void panoTick(void);
void panoChiefTick(void);
void panoChiefDone(void);
int ladderReach(Hiss *e);
int ropeWindy(void);

/* rulltrappa.c */
void rulltrappa_init(void);
int escalatorStopped(void);
int escalatorClosed(void);
int onEscalator(Person *utom);
int rulltrappaPossible(void);
int startRulltrappa(void);
void walkedEscalator(void);
void rulltrappaTick(double dt);
void rulltrappaReset(void);
void rulltrappaChiefTick(int on);

/* lacka.c (leak.js) */
void lacka_init(void);
int leakPossible(void);
int wetFloor(int f);
int wetIn(Hiss *e);
int startLeak(void);
int startLeakAt(int f);            /* -1 = slumpad */
int leak_kalla(int f);
int chaosOn(void);
double chaos_t0(void);
int orderHeist(void);
int heist_vantar(void);
const char *heistBlock(void);
void leakTick(double dt);
void leakReset(void);
void leakChiefTick(int on);

/* krasch.c (crash.js) */
void krasch_init(void);
int crashPossible(void);
int crashed(void);
int crashRun(Hiss *e);
int sweepDir(Hiss *e, int f);
int sweepStop(Hiss *e, int g);
void crashStop(void);
int startCrash(void);
void crashTick(double dt);
void crashReset(void);
void crashChiefTick(int on);
int legsCoverPublic(Hiss *e, int a, int b);   /* styrning.c */

/* panik.c (panic.js) */
void panik_init(void);
int panicPossible(void);
int startPanic(void);
void panicTick(double dt);
void panicReset(void);
void panicChiefTick(int on);

/* fest.c (party.js) */
void fest_init(void);
int balloons(Person *p);
int balloonFreight(Person *p);
int partyPossible(void);
int startParty(void);
int partyNext(Person *p, Nasta *n);
int partyArrive(Person *p);
void partyTick(double dt);
void partyReset(void);
void partyChiefTick(int on);

/* tag.c (tunnel.js) */
int tunnelPossible(void);
int startTunnel(void);
void tunnelTick(double dt);
void tunnelReset(void);
void tunnelChiefTick(int on);
void toStreet(Person *p, const char *why);

/* hund.c (dog.js) */
void hund_init(void);
const char *dogName(void);
int dogPossible(void);
int startDog(void);
void dogNext(Person *p, Nasta *n);
void chaseNext(Person *p, Nasta *n);
void groomerNext(Person *p, Nasta *n);
const Plats *dogSpot(Person *p);
const Plats *chaseSpot(Person *p);
int dogArrive(Person *p);
int dogBlocks(Person *p);
void dogTick(double dt);
void dogReset(void);
void dogChiefTick(int on);
const Plats *folk_egen(Person *p, double x, int k, int face, int win);   /* folk.c */

/* gondol.c (gondola.js) */
void gondol_init(void);
int gondolaStuck(void);
int gondolaCandidate(void);
int triggerGondola(void);
void gondolaCrewNext(Person *p, Nasta *n);
void gondolaTick(double dt);
void gondolaReset(void);
void gondolaChiefTick(int on);

/* kupp.c (heist.js) */
void kupp_init(void);
int heistOn(void);
int heistTied(void);
int heistVanAtDock(void);
int heistPossible(void);
int startHeist(int warned);
void robberNext(Person *p, Nasta *n);
const Plats *heistSpot(Person *p, int f);
int hostageNext(Person *p, Nasta *n);
void heistTick(double dt);
void heistReset(void);
int trainsRunningNow(void);               /* tag.c */

/* handling.c (actions.js): spelarens åtgärder */
void act_brandlage(int m);
void act_reservkraft(void);
void act_autoraddning(void);
void act_nodsank(int id);
void act_ur_drift(int id);
void act_styrlogik(int k);
void act_slumpen(int v);
void act_chef(int on);
void act_tillbaka(const char *nyckel);
void act_storm(int m);
void act_flakt(int id);
void act_service(int id);
void act_kupp(int vad);
void act_gondol(int how);
void act_hund(int lock);
void act_lacka(int m);
void act_krasch(int m);
void act_rulltrappa(int m);
void act_tunnel(int m);
void act_panik(int m);
void act_fest(int m);
void act_pano(int how);
void act_flyttvag(int r);
void act_filtar(int on);
void act_installning(int nyckel, int v);
int act_framkalla_hiss(int typ, int id);
int act_framkalla_vaning(int typ, int f);   /* brand eller vattenläcka just där */
long act_besokare(int f);
int act_buss(void);                    /* en besökare kommer till våningen f; personens id eller -1 */
int trig_av(int typ);                        /* knappen i Framkalla är grå: det går inte just nu */   /* trigger med mål: hissfel, het motor, linbrott, fasaden i hissen id */   /* setting: 0 = felknappar (0-2), 1 = underhåll (1 = natt, 0 = vid fel) */
void act_blast(int c);
int act_framkalla(int typ);
int triggerPano(void);                    /* fasad.c */
int delayTrainPublic(void);               /* tag.c */
int incCanRescue(Hiss *e);                /* incidenter.c */
int setDogLock(int lock);
int setLeakMode(int mode);
int setCrashMode(int mode);
int setRulltrappaMode(int mode);
int setTunnelMode(int mode);
int setPanicMode(int mode);
int setPartyMode(int mode);
int setGondolaHow(int how);

/* personal.c (crew.js): vaktmästarens uppdrag; desc = vad hen gör på platsen (DESC_*, 0 = uppdragets vanliga) */
enum { DESC_HATCH = 1, DESC_CRANK = 2 };   /* (gondolen: lastluckan eller veven, dutyDesc i gondola.js) */
int onDuty(Person *p, int kind);
Person *callJanitor(int kind, int f, double x, int desc);
void moveDuty(Person *p, int f, int desc);
void dutyDone(Person *p);
Person *personById(long id);              /* levande person med id, eller 0 */
Person *spawnJour(int kind, int f, double x, int desc);   /* folk.c */

/* det incidenterna frågar resten av kärnan */
int evacFloor(Person *p);                  /* folk.c */
void folk_add(Person *p);
int ffCarRunning(void);                    /* styrning.c */
int allowedFor(Person *p, int f);
int ffAllowed(int f);
int safeFloor(Hiss *e);
void recallCar(Hiss *e);                   /* hissar.c */
void trappedTalk(Hiss *e);                 /* stamgaster.c */
int trainTunnelOk(void);                   /* tag.c: tåget kan bli stående i tunneln */
int liv_truck(double *x, int *state);      /* liv.c */
void gondol_info(double *y, int *crew, int *scrub);   /* takskena.c */
double *cleanerYp(void);
void cleanerNoScrub(void);
int cleanerParked(void);
int crewAlarm(void);                       /* personal.c */

#endif
