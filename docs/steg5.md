# Steg 5: driftchefen, regissören, HUD:en, svenska och engelska

Målet: det som JS-versionen visar utanför själva bilden och som text i bilden – kontrollpanelen, driftchefens beslut
med skäl, incidentkorten med spelarens val, det man följer, repliker och tankebubblor, regissörens kamera och dygnets
sammanfattning – på svenska, och på engelska ett klick bort. Simuleringen ändras inte: samma frö ger fortfarande samma
dygn som JS (spelarens åtgärder går via `act()`, som i JS).

## Fönstret

800×600: bilden tar 552 punkter (skala 1) plus rullningslisten. Till vänster om bilden får panelen ungefär
230 punkter, som `#side` i JS (blocken i `ORDER` i panels.js). På en större skärm (skala 2) står panelen kvar till
vänster. Panelen ritas med QuickDraw-text (Geneva 9) i Kontor 95-färger: grå block med upphöjda kanter och
marinblå titelrader, knappar som vi själva träffar med musen.

## Texterna

Simuleringens texter skrivs på svenska i C, som mallar med `{0}`, `{1}` … (`sv` i JS). `tools/sprak.mjs` gör om
`lang-en.js` till en tabell i C (`src/sprak_en.h`, Mac Roman, emoji borttagna), och `txt()` slår upp mallen när
engelskan är vald och sätter in värdena. Det som visas ur kärnan:

| Var | Vad |
|---|---|
| `S.log` | husets logg och driftradion (chefens beslut och larmen) |
| `S.chief` | beslutsloggen: beslutet, skälet, repliken i kontrollrummet |
| incidenterna | korttexterna: läget i klartext (cableStatus, pano, brand …) |
| personer | `why`, `task`, dagboken (bara den man följer behöver en lång) |

## Ordningen

| Del | Innehåll | Läge |
|---|---|---|
| a | Texterna: `txt()`, `tools/sprak.mjs`, loggen, chefens beslut med skäl och repliker | klar |
| b | Panelen: tid och fart, driftradion, incidentkorten med chefens rad, följa hiss och person | första version |
| c | Spelarens åtgärder: incidentkortens val, Framkalla, styrlogik, slumpen och inställningarna | klar |
| d | I bilden: repliker, tankebubblor, chefens pratbubbla, skall, platsbokningen så att text inte krockar | klar |
| e | Regissören: den automatiska kameran, och att följa det som händer | klar |
| f | Engelska: språkknappen; dygnets sammanfattning | klar |
| g | Husets larm, informationsrutorna, dagböckerna | klar |
| h | Alla styrlogiker, fler händelser att framkalla, Murphys lag | klar |
| i | Rundvisningen (visning.js, intro.js) och Stadsturen (tour.js) | klar |

Varje del provas i UTM. Spåren mot JS (`./tools/provfron.sh`) ska fortsätta vara lika.

## Läget

- **a:** `src/karna/text.c` (mallar, `oversatt`, loggen, `beslut`), `tools/sprak.mjs` → `src/sprak_en.h` (3 186 mallar),
  `tools/textprov.mjs` kollar att mallarna i C finns i tabellen. Alla driftchefens beslut har text, skäl och replik.
  Husets larm (`log(…, 'alert')`) och personernas dagböcker är inte skrivna än.
- **b:** panelen i UTM: 29,8 bilder/s med panelen (den tar 12 ms per sekund). Korten har rubrik, läget och chefens
  rad; knapparna för spelarens val kommer i del c. Språkknappen (EN/SV) växlar redan texterna.
- **c:** `src/karna/handling.c` är `act()` (spelarens åtgärder), och ett val gäller tills incidenten är över
  (`spelaren_valde`, `chef_fri`, `chef_tillbaka` i text.c – modulernas egna beslutsflaggor är ersatta av registret).
  Korten har JS-versionens knappar och "Låt driftchefen bestämma"; Framkalla, styrlogik (Smart och Rusning – de andra
  är inte porterade), slumpen och driftchefen på/av visas när det är lugnt. `tools/kortprov.c` provar korten och
  valen på macOS (branden: spelaren väljer normal drift, lämnar tillbaka, chefen väljer brandzon igen; engelska).
  I UTM (`click x y` över ssh): Normal drift i branden, Låt driftchefen bestämma, 2x, EN och Framkalla Storm
  fungerar.
- **d:** replikerna har text i kärnan (stamgästerna, de instängda, efter incidenter, paniken, kuppen – `speak` i
  stamgaster.c). `src/rita_text.c` har platsbokningen (`reserve`/`place`) och bubblorna; i hallarna ritas
  tankebubblorna grupperade ("→E H1 x4"), pratbubblorna (flyttas uppåt eller bryts på två rader), korgarnas
  repliker, stamgästernas namnbrickor och chefens pratbubbla vid kontrollbordet. Skyltarna på korgarna och
  våningsskyltarna bokar sin plats först. UTM: 29,9 bilder/s, ritningen 4,5 ms.
- **e:** `src/regi.c` är regissören (director.js): tagningarna poängsätts som i JS (förvarningarna, driftchefens beslut,
  incidenterna, hissarna, folket), straffas om de nyss visats och klipps efter `HOLD`/`MIN_HOLD`/`CUT_OVER`. Kameran i
  main.c följer tagningen; klick, rullning och tangenter pausar regissören, och den tar tillbaka kameran efter 25 s
  eller när något nytt brådskande bryter ut (`regi_tillbaka`). Bildproducenten (Ludde eller Siv) och vad hen tänker
  står i panelen; knappen Regissören och tangenten A slår av och på. Slowmotion (`regi_slowmo`): fritt fall,
  fångapparaten, blixten och branden som bryter ut spelas upp långsammare en kort stund – bara uppspelningen.
- **f:** All text i bilden går genom `oversatt_bild` (som `tr` i pixart.js): hela mallar, och skyltar i versaler ur
  en egen tabell (`sprak_versal` i `src/sprak_en.h`, 1 175 mallar). Skyltar med siffror (TÅG OM 9 MIN, banderollen vid
  brand) byggs med mallar. Gårdagens sammanfattning (summary.js) visas i panelen när dygnet är slut: betyget,
  resorna, väntan, energin, felen, säkerheten och dygnets händelser. Dygnsskiftet är mjukt som i spelet (`rollDay`
  i sim.c, `sim_mjuk`): kl 06 görs dygnets planer om med dygnets frö men huset fortsätter – folket, hissarna, felen
  och pågående incidenter; nattskiftet går hem när dagskiftet kommit, de boende får en ny dag och tomma lägenheter nya
  hyresgäster. Tre dygn i rad är lika JS (`DAGAR=3 ./tools/provfron.sh …` – spåren tar `DAGAR=n`).
- **g:** Larmraderna (`log(…, 'alert')`) i alla porterade moduler, informationsrutorna (`notice`, `incidentOver` med
  sammanfattning, stängs med knappen) och dygnets händelser (`dayEvent`). Texter i texter (`sv` i `sv`) är inbäddade
  (`T_in` i text.c) så att varje del översätts för sig. Dagböckerna (`pev`) sparas kompakt i en ring om 1 600 rader;
  panelen visar de senaste för den man följer. `tools/textprov.mjs` kollar nu också `pev` och `T_in` (853 mallar).
- **h:** Energisnål (`ecoCost`, parkeringen uppåt) och Knappar (knappar.c: hallknapparna, felknappar, barn,
  antinuisance, anropens fördelning) är porterade; alla sex styrlogikerna är lika JS (`./tools/provfron.sh 1 4 kaos
  buttons`). Framkalla har också blixt, ambulans, flytt, VIP, tågstörning, kyla, värmebölja och Murphys lag (kaos.c).
- **i:** `src/karna/stadstur.c` (tour.js) och `src/karna/visning.c` (visning.js) går exakt som JS: spåren tar
  `BUSS=klockslag` och `VISNING=klockslag` (`VISNU=1` = direkt) och är lika för buss och rundvisning dag, kväll och
  natt, även kaosdygn med omvägar. Rundvisningen har guiden (Berit eller Yvonne, annars väktaren eller driftchefen),
  gästen, Kicki i receptionen, nyckelbäraren som låser upp stängda stopp (`keyNext` i roleNext, jourvaktmästaren) och
  omvägarna till brand, storm, strömavbrott, hissfel, fasaden och flytten. I gränssnittet: Berits erbjudande när
  spelet startar, blocket i panelen (replik, Följ, Säg det igen, Gå vidare, Avsluta), kameran som följer guiden,
  bussen på gatan, guidens flagga, grinden som är uppe vid ett upplåst stopp, visslingen och Berits nynnande i
  husmusiken. Rundvisning och Turistbuss finns också under Framkalla. Repliker kan nu ha två värden (`speak_v2`), och
  en Text har plats för sju värden om 128 tecken (bussens avgång har sju).
