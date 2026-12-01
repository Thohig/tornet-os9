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
| e | Regissören: den automatiska kameran, och att följa det som händer | |
| f | Engelska: språkknappen; dygnets sammanfattning | |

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
