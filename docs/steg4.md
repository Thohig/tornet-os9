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
| f | Registrets incidenter: vattenläckan, rulltrappan, krasch, tunnel, panik, firmafest, hunden, gondolen, kuppen, Murphys lag | |
| g | Grafiken: rök och lågor, brandbilen, blåljus, mörker och reservljus, regn och blixtar, skyltar på korgarna, polisen | |

Delarna a–e ligger i `src/karna/incidenter.c` (tidtabellen, branden, strömavbrottet), `fasad.c` (panoramahissen),
`drift.c` (hissfel, tekniker, linbrott, nedvevning, stormen) och `chef.c` (driftchefens beslut och Rusning).
Av registrets incidenter i del f är rulltrappan porterad (`rulltrappa.c`, med vaktmästarens uppdrag i `personal.c`);
de andra finns än så länge bara som vikter i tidtabellen, så att den väljer rätt.

Läget: 20 lugna dygn lika; av normala dygn är alla lika där bara porterade incidenter har hänt (prövat på frö 1–40).

Varje del är klar när `./tools/provfron.sh` är lika för de dygn där bara de porterade incidenterna har hänt,
och sedan för 100 normala dygn och 30 kaosdygn.
