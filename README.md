# Tornet för Mac OS 9

[Tornet](https://github.com/Thohig/tornet), skyskrapan med åtta hissar i 16-bitars pixelgrafik, som ett
eget program för Mac OS 9.2.1 och 9.2.2 på PowerPC. JS-versionen är facit: den ändras inte, och porten
ska bete sig som den.

**Läge:** steg 3. Huset lever: simuleringen (`src/karna`, exakt samma lugna dygn som JS-versionen) går i realtid,
och hisskorgarna med passagerarna, linorna och folket i hallarna ritas ovanpå stillbilden. Mellanslag = paus,
1 / - och 2 / + = fart (1/4x till 2x), ett klick följer en hiss, en person eller en våning, Esc slutar följa. Klockan
och farten står i fönstrets titel. Hallarna ritas varje bildruta som i JS: inredningen, entrén med karuselldörr och
reception, rulltrappan, driftcentralen, personalrummet, perrongen med tåget, gallren när det har stängt,
kvällsljuset och våningsdisplayerna. Himlen (sol, måne, stjärnor och moln bakom huset), taket med skylten,
maskinrummet och masten, terrassen, gondolen, hissbalken, VIP-helikoptern, snön en kall dag, gatan med
fotgängare, bilarna på rampen och bilarna vid lastkajen finns också. Incidenterna, bubblorna, ljud och panelen
saknas än.

## Bygga och prova

Det behövs Retro68 för PPC i `~/git/Retro68-build` och testbänken i `~/code/system9ssh` (se dess README).

```bash
mac9 --utm                  # bygg, installera och kör i UTM (9.2.1), skärmbild och logg i out/
mac9 --utm --seconds 20     # kör längre före skärmbilden
```

`mac9` utan `--utm` kör på G4:an (9.2.2).

Programmet skriver sin logg till `Tornet log` i Preferences, och `mac9` hämtar den till `out/log.txt`.

Ritkoden (`src/rita.c`, `src/rita_liv.c`) och kärnan (`src/karna`) är ren C utan Toolbox och går att prova på
macOS. `tools/stillbild.c` skriver huset till en bild och `tools/ogonblick.c` ett ögonblick ur dygnet med korgar och
folk (`build-host/ogonblick 101 8.5 > build-host/ogonblick.ppm`, frö och klockslag):

```bash
mkdir -p build-host
cc -std=gnu89 -Wall -Isrc -o build-host/stillbild tools/stillbild.c src/rita.c -lm
build-host/stillbild 12 > build-host/huset.ppm && sips -s format png build-host/huset.ppm --out build-host/huset.png
```

## Generera ur JS-versionen

Data som finns i JS-versionen skrivs inte om för hand, utan genereras till headers i `src/` som checkas in.
Bygget behöver därför varken Node eller JS-versionen.

JS-versionen ligger i `tornet/`, som git ignorerar. Repot är arkiverat, så `main` ändras inte; vilken commit
headers genererades ur står överst i dem.

```bash
gh repo clone Thohig/tornet tornet      # en gång
node tools/palett.mjs                   # src/palett.h: paletten och de andra färgerna
node tools/huset.mjs                    # src/huset.h: mått, våningar, hissar, himlen och typsnittet
```

JS-versionen körs i webbläsaren med `python3 serve.py` i `tornet/` (<http://localhost:8123>), till exempel
`?seed=1&h=12&follow=E` för att jämföra med samma klockslag.

## Planen

| Steg | Mål |
|---|---|
| 0 | Repot, bygget och ett fönster med paletten ✓ |
| 1 | Huset står: stillbild av alla 19 våningar från `BUILDING`, rullning ✓ |
| 2 | Kärnan: ett lugnt dygn i C, exakt som JS för samma frö (plan och läge i `docs/steg2.md`) ✓ |
| 3 | Kärnan och skalet tillsammans: huset lever, följa, paus och hastighet ✓ |
| 4 | Incidenterna: 100 normala och 30 kaosdygn exakt som JS, och i bilden (plan och läge i `docs/steg4.md`) ✓ |
| 5 | Driftchefen, regissören, HUD:en, svenska och engelska (plan och läge i `docs/steg5.md`) – kvar: rundvisningen och Stadsturen |
| 6 | Ljud, musik och tal (läge i `docs/steg6.md`) – ljudet och musiken ✓, talet kommer med rundvisningen |
| 7 | Prov på G4:an, fart, en färdig version |

Allt utom mobilläget ska med. Fönstret är byggt för 800×600 eller mer.
