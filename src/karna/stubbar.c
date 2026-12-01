/*
 * Delsystem som inte är porterade än: arbetsledaren från hissjouren (service.js), som bara kommer vid
 * linbrott och hissfel (steg 4).
 */
#include "karna.h"

/* (arbetsledaren: åker hem direkt – STEG 4) */


void foremanNextPublic(Person *p, Nasta *n) { n->ok = 1; n->f = p->exitFloor; n->why = 0; n->leaving = -1; }
