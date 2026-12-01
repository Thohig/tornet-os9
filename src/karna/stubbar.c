/*
 * Delsystem som inte är porterade än: flyttdagen och ambulansen (visits.js), gondolen och
 * hissbalken (hoist.js) och driftchefen (chief.js). De gör ingenting här; spåret mot JS visar var de behövs
 * (docs/steg2.md, del f och g). Strömmarna skapas ändå, så att de finns när de porteras.
 */
#include "karna.h"

void besok_init(void) { (void)strom("h\344ndelser"); }

double moverTimer(Person *p) { (void)p; return 10; }
int moveBoard(Hiss *e, Person *p) { (void)e; (void)p; return 0; }
int movingResNext(Person *p, Nasta *n) { (void)p; (void)n; return 0; }
int sysRole(Person *p, double h, Nasta *n) { (void)p; (void)h; (void)n; return 0; }
void visitsReset(void) { }
void visitsTick(double dt) { (void)dt; }
int moveOn(void) { return 0; }
int moveHoistDone(void) { return 1; }
int visningDone(void) { return 1; }
void medicClear(Hiss *e) { (void)e; }

int moveNeedsRail(void) { return 0; }
void balkTick(double dt, int work, int parked) { (void)dt; (void)work; (void)parked; }
void liftTick(void) { }

void chiefReset(void) { }
void chiefTick(double dt) { (void)dt; }
