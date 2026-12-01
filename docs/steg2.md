# Steg 2: simuleringen i C, ett lugnt dygn

Målet är att C-versionen ger exakt samma lugna dygn som JS-versionen för samma frö, jämfört steg för steg.
Lugnt dygn = Smart, slumpen av, inga felknappar, ingen nattservice, långt dygn (`LUGN` i `tools/spar.mjs`).
Incidenterna kommer i steg 4, texterna och driftchefens skäl i steg 5.

## Arbetssättet

1. `node tools/spar.mjs 101 > build-host/spar-js.txt` skriver JS-versionens spår: en rad per simulerad sekund
   med klockan, varje hiss (läge, fart, tillstånd, dörr, passagerare) och varje person (läge, våning, delmål,
   tilldelad hiss).
2. C-versionen skriver samma format till `build-host/spar-c.txt` (verktyget kommer med kärnan).
3. `node tools/jamfor.mjs build-host/spar-js.txt build-host/spar-c.txt` visar första raden som skiljer sig och
   vad som skiljer. Det pekar ut nästa sak att porta eller rätta. Med `spar.mjs 101 1` blir det en rad per steg.
4. Klart när spåren är lika för flera frön (101, 7, 2026 …), och kärnan går lika fort som behövs på G4:an.

## Det som körs ett lugnt dygn

Mätt med V8:s täckning (frö 101): cirka 4 100 rader JS i körda funktioner. Störst först:

| Fil | Rader | Vad |
|---|---|---|
| people.js | 570 | personernas tillståndsmaskin, delresor, hissbyten, trappan |
| visits.js | 410 | flyttdagen (kommer även en lugn dag) |
| elevators.js | 350 | rörelse, dörrar, lastning |
| dispatch.js | 320 | Smart: kostnadsfunktionen, tilldelning, omfördelning, parkering |
| chief.js | 310 | driftchefen (mest bokföring en lugn dag) |
| life.js | 210 | bilar i garaget, leveransbilen, de boendes rutiner |
| sim.js | 205 | steget, ankomsterna, schemat, nattläget |
| service.js | 200 | slitage och energi (inga fel) |
| crew.js | 170 | husets personal: skift, poster, raster |
| hoist.js | 165 | fönsterputsarens gondol |
| systems.js | 160 | registret: i vilken ordning delsystemen tickar |
| visning.js, cast.js, train.js | 350 | rundvisningens nollställning, stamgästerna, tunnelbanan |
| resten | 700 | incidenternas tick som inte gör något en lugn dag, vädret, rng, config |

Personernas utseende (`makeLook`) dras ur slumpströmmarna och måste därför portas med exakt samma antal
slumptal, fast utseendet inte syns förrän i steg 3.

## Ordningen

| Del | Innehåll | Läge |
|---|---|---|
| a | Slumpströmmarna (`src/karna/slump.c`), spåret och jämförelsen | klar: samma tal som rng.js för flera frön |
| b | Data ur config.js genererad till C: våningar, hissar, platser (`SPOTS`), personalen (`CREW`), stamgästerna (`CAST`), tempot, namnlistor | |
| c | Tillståndet (`S`), klockan och tempot, hissarnas rörelse och dörrar (elevators.js) | |
| d | Smart-styrningen (dispatch.js) | |
| e | Personerna (people.js) och ankomsterna (sim.js): spåret ska stämma tills första tåget eller första personalen | |
| f | Tåget, personalen, stamgästerna, bilarna och de boende, gondolen, flyttdagen | |
| g | Driftchefen, slitaget och energin, nattläget: hela dygnet lika | |
| h | Fart: mät kärnan på macOS och i UTM | |

Flyttal: JS räknar med double, som C. `+ - * / sqrt` ger samma resultat; `Math.exp`, `Math.sin` och `Math.pow` kan
skilja i sista biten mellan V8 och C-biblioteket. Gör de det och spåren glider isär, får båda sidor samma egna
funktion i C (JS-versionen ändras aldrig, så då är det C som får härma V8).
