# Steg 2: simuleringen i C, ett lugnt dygn

Målet är att C-versionen ger exakt samma lugna dygn som JS-versionen för samma frö, jämfört steg för steg.
Lugnt dygn = Smart, slumpen av, inga felknappar, ingen nattservice, långt dygn (`LUGN` i `tools/spar.mjs`).
Incidenterna kommer i steg 4, texterna och driftchefens skäl i steg 5.

## Arbetssättet

1. `node tools/spar.mjs 101 > build-host/spar-js.txt` skriver JS-versionens spår: en rad per simulerad sekund
   med klockan, varje hiss (läge, fart, tillstånd, dörr, passagerare) och varje person (läge, våning, delmål,
   tilldelad hiss).
2. C-versionen (`tools/spar.c`) skriver samma format till `build-host/spar-c.txt`. Än så länge går bara
   klockan; `jamfor.mjs --klocka` jämför den. Decimaltal skrivs som JS `toFixed(6)` (`fix6`): `printf`
   avrundar lika avstånd till jämn siffra, `toFixed` uppåt.
3. `node tools/jamfor.mjs build-host/spar-js.txt build-host/spar-c.txt` visar första raden som skiljer sig och
   vad som skiljer. Det pekar ut nästa sak att porta eller rätta. Med `spar.mjs 101 1` blir det en rad per steg.
4. Klart när spåren är lika för flera frön (101, 7, 2026 …), och kärnan går lika fort som behövs på en riktig Mac.

Bygga och köra C-spåret:

```bash
cc -std=gnu89 -Wall -ffp-contract=off -Isrc -Isrc/karna -o build-host/spar tools/spar.c src/karna/*.c -lm
build-host/spar 101 30 > build-host/spar-c.txt
```

## Läget

Spåren är exakt lika steg för steg (`spar.mjs <frö> 1`) så här långt in i dygnet:

| Frö | Lika till | Där det skiljer |
|---|---|---|
| 1–100 | **hela dygnet**, alla 26 403 steg | – |
| 2026 | **hela dygnet** | – |

`./tools/provfron.sh 1 100` jämför en rad frön och skriver de som skiljer sig (tar ett par minuter).

Ett helt dygn tar 0,4 s i C på macOS (JS: 1,4 s i Node).

**På Mac OS 9:** `test/karnprov` kör ett lugnt dygn (frö 101) och skriver farten och en kontrollsumma till
`Karnprov log`. `build-host/karnsumma` (`tools/karnsumma.c`) ger samma kontrollsumma på macOS. Sedan steg 4 kör
båda också ett normalt dygn (frö 1) och ett kaosdygn (frö 15), se `docs/steg4.md`.

| Dator | Steg/s | Dygnet | Längsta steget | Kontrollsumma |
|---|---|---|---|---|
| macOS (Apple Silicon) | 66 000 | 0,4 s | – | `88ad16a3` |
| UTM, Mac OS 9.2.1 | 32 190 | 0,82 s | 1,5 ms | `88ad16a3` |
| En riktig Mac (G4), Mac OS 9.2.2 | 8 748 | 3,02 s | 2,2 ms | `88ad16a3` |

Spelet behöver 30 steg/s i 1× och 60 i 2×. Personerna ligger i en pool med 600 platser som återanvänds
(med en statisk pool för hela dygnet blev programmet 6 MB och Mac OS vägrade starta det).

**Flyttal och FMA:** kompilatorerna slår som standard ihop `a -= b * c` till en FMA-instruktion som avrundar en
gång, där JS avrundar två. Det gav en skillnad på 2⁻⁶⁰ i en timer och ett annat beslut. Allt byggs därför med
`-ffp-contract=off` (CMakeLists.txt och kommandot ovan); utan den glider spåren isär.

## Fälten

Simuleringen använder cirka 140 fält på personerna, 90 på hissarna och 85 i tillståndet `S` (många bara
av incidenterna). Fält som kan saknas i JS (`undefined`, `p.retypeAt > S.t` blir falskt) behöver ett eget
värde för "saknas" i C; varje sådant fält får en kommentar om hur det läses.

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
| b | Data ur config.js genererad till C (`tools/data.mjs` → `src/karna/data.[ch]`): konstanter, tempot, våningar, hissar, platser, namn, personalen, stamgästerna, bohaget | klar |
| c | Klockan och tempot (`src/karna/tid.c`) | klar: samma klocka som JS i alla 26 403 steg |
| c2 | Tillståndet, personerna och hissarna (`karna.h`), hissarna (`hissar.c`) | klar |
| d | Smart-styrningen (`styrning.c`) | klar |
| e | Personerna (`folk.c`) och steget (`sim.c`) | klar |
| f1 | Tåget (`tag.c`), personalen (`personal.c`), stamgästerna (`stamgaster.c`), bilarna, de boende och VIP-besöken (`liv.c`), gondolen (`takskena.c`), driften och vädret (`drift.c`) | klar |
| f2 | Flyttdagen och ambulansen (`besok.c`), hissbalken och panoramahissens lastläge (`takskena.c`) | klar |
| g | Driftchefen (`chef.c`), teknikern och den beställda servicen, slitaget och energin, nattläget | klar: 100 frön lika hela dygnet |
| h | Fart: kärnan i C på Mac OS 9 (`test/karnprov`) | UTM 9.2.1: 32 000 steg/s, samma kontrollsumma som macOS; en riktig Mac inte provad |

Flyttal: JS räknar med double, som C. `+ - * / sqrt` ger samma resultat; `Math.exp`, `Math.sin` och `Math.pow` kan
skilja i sista biten mellan V8 och C-biblioteket. Gör de det och spåren glider isär, får båda sidor samma egna
funktion i C (JS-versionen ändras aldrig, så då är det C som får härma V8).
