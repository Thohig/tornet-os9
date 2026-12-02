/* Sound Manager-kanalen som spelar ljud.c:s mix (ljud_mac.c). */
#ifndef LJUD_MAC_H
#define LJUD_MAC_H

int ljud_mac_start(void);     /* öppnar kanalen (0 = gick inte) */
void ljud_mac_stopp(void);
void ljud_pumpa(void);        /* varje varv i huvudslingan: fyll på kön */

#endif
