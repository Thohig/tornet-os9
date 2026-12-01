# Tornet för Mac OS 9

[Tornet](https://github.com/Thohig/tornet), skyskrapan med åtta hissar i 16-bitars pixelgrafik, som ett
eget program för Mac OS 9.2.1 och 9.2.2 på PowerPC. JS-versionen är facit: den ändras inte, och porten
ska bete sig som den.

**Läge:** steg 0. Programmet öppnar ett fönster som visar paletten Kontor 95 och de andra färgerna i JS-koden.

## Bygga och prova

Det behövs Retro68 för PPC i `~/git/Retro68-build` och testbänken i `~/code/system9ssh` (se dess README).

```bash
mac9 --utm                  # bygg, installera och kör i UTM (9.2.1), skärmbild och logg i out/
mac9 --utm --seconds 20     # kör längre före skärmbilden
```

`mac9` utan `--utm` kör på G4:an (9.2.2).

Programmet skriver sin logg till `Tornet log` i Preferences, och `mac9` hämtar den till `out/log.txt`.

## Generera ur JS-versionen

Data som finns i JS-versionen skrivs inte om för hand, utan genereras till headers i `src/` som checkas in.
Bygget behöver därför varken Node eller JS-repot.

```bash
gh repo clone Thohig/tornet ../tornet   # en gång
node tools/palett.mjs                   # src/palett.h: paletten och de andra färgerna
```

## Planen

| Steg | Mål |
|---|---|
| 0 | Repot, bygget och ett fönster med paletten ✓ |
| 1 | Huset står: stillbild av alla 19 våningar från `BUILDING`, scrollning |
| 2 | Kärnan: hissar, folk och styrlogiken Smart i C, med samma logg som JS för samma frö (provas på macOS) |
| 3 | Kärnan och skalet tillsammans: huset lever, följa, paus och hastighet |
| 4 | Incidenterna, en i taget |
| 5 | Driftchefen, regissören, HUD:en, svenska och engelska |
| 6 | Ljud, musik och tal |
| 7 | Prov på G4:an, fart, en färdig version |

Allt utom mobilläget ska med. Fönstret är byggt för 800×600 eller mer.
