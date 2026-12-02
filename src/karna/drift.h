/* Driften (service.js), vädret (weather.js) och stamgästerna (cast.js): det hissarna och folket frågar
 * om varje stopp och varje steg. */
#ifndef DRIFT_H
#define DRIFT_H

#include "karna.h"

/* drift.c (service.js, weather.js) */
void drift_init(void);
double windMul(Hiss *e);
double heatMul(Hiss *e);
void heatOnStop(Hiss *e);
void levelStart(Hiss *e);
int maybeBreak(Hiss *e);
void maybeStumble(Hiss *e, Person *p);
double cabinKg(Hiss *e);
void serviceTick(double dt);
void weatherReset(void);
void stormTick(double dt);

/* stamgaster.c (cast.js) */
void stamgaster_init(void);
double doorHold(Hiss *e, int f);
double politeHold(Hiss *e, int f);
void say(Person *p, int nyckel, int later);
void speak(Person *p, const char *text);
void speak_v(Person *p, const char *text, const char *v);
void speak_v2(Person *p, const char *text, const char *a, const char *b);
void flushSay(Person *p);
void castWaitTick(Person *p);
void castBoard(Person *p, Hiss *e);
int alwaysStairs(Person *p);
int castNext(Person *p, double h, int *mal);   /* 1 = nästa mål i *mal */
void castSchedule(void);                       /* lägger stamgästerna i S.sched */
void spawnCast(int i);                         /* en stamgäst kommer (schemat) */
void castResident(Person *p);
void castPizza(Person *p);
void incidentTalk(Person *p, Hiss *e);
int namnUpptaget(const char *namn);            /* ett stamgäst- eller personalord (CAST_WORDS) */

#endif
