# Steg 4: incidenterna

Målet är detsamma som i steg 2: C-kärnan ska ge exakt samma dygn som JS-versionen för samma frö, nu med
spelets vanliga inställningar. Sedan ritas incidenterna.

**Spelets vanliga dygn** (`NORMAL` i `tools/spar.mjs`): Smart, slumpen normal, felknappar lite, nattservice,
driftchefen på och får byta till Rusning. **Kaosdygnet** (`KAOS`) har slumpen kaos och provar sällsynta incidenter.

## Vad som tillkommer

Mätt med V8:s täckning över 30 kaosdygn: cirka 5 700 rader JS i körda funktioner, cirka 1 600 fler än en lugn dag.

| Fil | Rader | Vad |
|---|---|---|
| service.js | +320 | hissfel av slitage, teknikerna, instängda, linbrott, nattservice, arbetsledaren |
| incidents.js | 315 | slumpens tidtabell och förvarningar, brand med brandkår, strömavbrott |
| heist.js | 270 | Kuppen på 5:an |
| systems.js | +55 | registrets incidenter: on, trigger, weight, roles, spot, blocks, out |
| dog.js, gondola.js, leak.js | 390 | hunden, gondolen som fastnar, vattenläckan |
| party.js, panic.js, crash.js, tunnel.js, rulltrappa.js | 380 | firmafesten, panik i hissen, Hiss-O-Matic kraschar, tåget i tunneln, rulltrappan |
| weather.js, pano.js, chaos.js | 150 | stormen, panoramahissen på fasaden, Murphys lag |
| elevators.js, people.js, chief.js | +110 | återkallning, nödsänkning, utrymning, driftchefens beslut |
| buttons.js, dispatch.js | – | felknappar (lite) och Rusning (driftchefen byter i rusningen) |

Över 30 normala dygn: 11 bränder, 13 strömavbrott, 81 hissfel, 13 motorer som gått varma, 5 stormar,
5 vattenläckor, 4 rulltrappor, 3 krascher, 2 linbrott, en panik och en panoramahiss som fastnat.

## Ordningen

| Del | Innehåll | Läge |
|---|---|---|
| a | Inställningarna i C (`newSim` med slumpen, felknappar, nattservice, chefens Rusning) och spåren för normala dygn | klar |
| b | Felknapparna, Rusning, nattservicen | klar |
| c | Slumpens tidtabell och förvarningar; hissfel, instängda och linbrott; motorvärme | klar |
| d | Brand och strömavbrott | klar |
| e | Stormen och panoramahissen | klar |
| f | Registrets incidenter: vattenläckan, rulltrappan, krasch, tunnel, panik, firmafest, hunden, gondolen, kuppen, Murphys lag | klar utom Murphys lag |
| g | Grafiken: rök och lågor, brandbilen, blåljus, mörker och reservljus, regn och blixtar, skyltar på korgarna, polisen | |

Delarna a–e ligger i `src/karna/incidenter.c` (tidtabellen, branden, strömavbrottet), `fasad.c` (panoramahissen),
`drift.c` (hissfel, tekniker, linbrott, nedvevning, stormen) och `chef.c` (driftchefens beslut och Rusning).
Registrets incidenter har var sin fil: `lacka.c`, `rulltrappa.c`, `krasch.c`, `panik.c`, `fest.c`, `hund.c`,
`gondol.c` och `kupp.c`; tunneln ligger i `tag.c` och vaktmästarens uppdrag i `personal.c`. Varje modul har en egen
slumpström med samma namn som i JS, och driftchefens beslut ligger i modulen (`…ChiefTick`).

Murphys lag (kaosknappen), rundvisningen och Stadsturen startas bara av spelaren och kommer med kontrollpanelen.

Varje del är klar när `./tools/provfron.sh` är lika för de dygn där bara de porterade incidenterna har hänt,
och sedan för 100 normala dygn och 30 kaosdygn.

## Läget

Del a–f är klara (utom Murphys lag, som bara spelaren startar): **100 normala dygn och 30 kaosdygn är lika** med
JS-versionen steg för steg (`./tools/provfron.sh 1 100 normal`, `./tools/provfron.sh 1 30 kaos`), och de lugna dygnen
är oförändrade.

`test/karnprov` kör ett lugnt, ett normalt och ett kaosdygn på Mac OS 9 med samma kontrollsummor som
`build-host/karnsumma` på macOS:

| Dygn | Incidenter | Kontrollsumma | UTM 9.2.1 |
|---|---|---|---|
| lugnt, frö 101 | 0 | 88ad16a3 | 29 300 steg/s, längsta steget 2,0 ms |
| normalt, frö 1 | brand, strömavbrott | da63d69a | 26 800 steg/s, längsta steget 4,2 ms |
| kaos, frö 15 | rulltrappan, linbrott, kuppen, två strömavbrott | c1b13aa2 | 27 600 steg/s, längsta steget 4,3 ms |

Kvar: del g, grafiken. Programmet kör fortfarande ett lugnt dygn tills incidenterna syns i bilden.

