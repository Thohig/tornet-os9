/*
 * Delsystem som inte är porterade än: driftchefen (chief.js) och hisstekniker och arbetsledare (service.js).
 * De gör ingenting här; spåret mot JS visar var de behövs (docs/steg2.md, del g).
 */
#include "karna.h"

void chiefReset(void) { }
void chiefTick(double dt) { (void)dt; }

/* (hisstekniker och arbetsledare – service.js; kommer när driftchefen beställer service) */
void techNextPublic(Person *p, Nasta *n) { n->ok = 1; n->f = p->exitFloor; n->why = 0; n->leaving = -1; }
void foremanNextPublic(Person *p, Nasta *n) { n->ok = 1; n->f = p->exitFloor; n->why = 0; n->leaving = -1; }
