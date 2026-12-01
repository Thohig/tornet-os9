/* Klockan och dygnets tempo (config.js och state.js): S.t är simuleringens sekunder, S.clock spelsekunder
 * sedan 06:00, och tempot säger hur fort klockan går under olika delar av dygnet. */
#ifndef TID_H
#define TID_H

#define DT (1.0 / 30)

/* välj tempo (setTempo); 0 = långt dygn (spelets), 1 = kort */
void satt_tempo(int tempo);
int tempo_nu(void);
double tempo_slitage(void);     /* tempoWear() */

double time_scale(double h);    /* spelsekunder per simuleringssekund */
double pace(double h);          /* timeScale(h) / REF_SCALE */
double room_scale(double h);    /* ROOM_SCALE */
double activity_rate(double h); /* timeScale(h) / ROOM_SCALE(h) */
double room_units(double h0, double h1);

double timme(double clock);     /* hour(): START_H + clock / 3600 */
void klockstrang(double h, char ut[6]); /* clockStr: "HH:MM" */

#endif
