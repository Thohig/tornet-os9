# Steg 7: prov på en riktig Mac

En PowerMac G4 med Mac OS 9.2.2, skärmen 1024×768 i 32 bitar, nådd över ssh via reläet (testbänken system9ssh).
Första provet gjordes 2026-12-02 med utgåva 0.9c. Rättelsen av farten nedan kom med 0.9d, och textskylten,
kontrollpanelens namn och Tornet vilas ikon med 0.9e. Farten efter rättelsen är mätt med
ett utvecklingsbygge; 0.9d och 0.9e är inte installerade på G4:an än.

## Resultat 2026-12-02

| Prov | Resultat |
|---|---|
| Kärnan (`test/karnprov`) | 7 600–8 700 steg/s (spelet behöver 30), ett dygn på 3–3,5 s, längsta steget 2,3 ms. Samma kontrollsummor som macOS: `88ad16a3`, `da63d69a`, `c1b13aa2` |
| Spelet i fönster, skala 1 | 2,3–2,4 bilder/s med ritningen 378 ms per bild (simuleringen 0,9–1,4 ms). Efter rättelsen nedan 14–15 bilder/s och 58–62 ms. I UTM: 30 bilder/s |
| Tornet vila i helskärm, skala 2 | 11,2 bilder/s, ritningen 83 ms per bild |
| Installationen | `Tornet-0.9c.hqx` packas upp av Findern (StuffIt Expander) till programmet Tornet med ikonen, identiskt med bygget (data, resurser, `hasBundle`, versionen 0.9c). Skärmsläckarens `.dsk` monteras av Disk Copy med Läs mig och de tre programmen |
| Skärmsläckaren | Kontrollpanelen öppnas. Vakten (som APPL, se nedan) hittar Power Manager och startar Tornet vila på *Prova*; en tangent avslutar vilan och vakten märker det |

## Det som behöver göras

- **Farten i spelets fönster: rättad.** Mätningen av `visa()` på G4:an gav `memcpy` 4,6 ms, `rita_liv` 18,5 ms,
  textskylten 0,5 ms och `CopyBits` till fönstret **361 ms** per bild. `CopyBits` direkt från bildens 16 bitar till
  skärmens 32 bitar är långsamt på G4:an (klippet spelade ingen roll), medan 16 till 32 bitar i minnet (8,3 ms) och
  sedan 32 till 32 bitar till fönstret (30,1 ms) går fort. `src/mac/kopiera.c` kopierar därför via en mellanbild i
  skärmens djup när det skiljer sig från bildens; spelet och Tornet vila använder den. Efter rättelsen: **14–15
  bilder/s** på G4:an (ritningen 58–62 ms per bild), och 29,9 bilder/s i UTM (4,2 ms). Nästa steg för farten är att
  rita och kopiera bara det som ändrats, och att mäta `rita_liv` och 32-bitarskopian närmare. Tornet vila är inte
  omprovad på G4:an efter rättelsen.
- **Textskylten** visade `√â` när regissören inte hade någon tagning (strängen `"É"` i `main.c` var UTF-8). Rättad
  till `\311` (…), som i JS. Samtidigt fick kontrollpanelen titeln *Tornet skärmsläckare* (förut *Tornet vakt*) och
  Tornet vila tornets ikon (BNDL för `TrnV` och `ikon.r`).
- **Musklick via reläet** når inte fram på G4:an: musen flyttar sig, men knappen trycks inte (`click` och `drag`).
  Tangenterna fungerar (`key return` startade spelet från välkomstrutan). Det gäller testbänken, inte Tornet.
- **Inte provat än:** spelet med tusentals färger, ljudet, musiken och talet, dimningen, vakten som tillägg efter
  en omstart, de heta hörnen och väntetiden med riktig mus.

## Avslutat

Projektet avslutades 2026-12-04 med utgåva 0.9g, utan någon 1.0. Det som står ovan som nästa steg eller
som inte provat än blev aldrig gjort.

## Hur provet gjordes

- `mac9 g4 --relay --seconds N` bygger, installerar och kör i *Test Apps*. Första starten på en ny Mac visar
  välkomstrutan, så spelet står stilla tills någon trycker KÖR! (Retur). G4:an är lånad: fråga ägaren först.
- Var utgåvan och utvecklingsbyggena ligger, och hur en utgåva installeras och aliaset görs om, står under
  *Ordningen på Macarna* i `docs/utveckla.md`.
- Filerna från releasen skickades med `rx` och `debinhex -` och öppnades med `open` (Findern väljer program).
  Kontrollpanelen öppnas via Findern med AppleScript (`osa`), eftersom SevenTTY:s `run` inte tar typen APPC.
- Vakten (`appe`) går inte att starta över ssh. En kopia med typen APPL startades med `run`, och *Prova* skickades
  som Apple-händelsen `TrnW`/`prov` med `osa` (tecknen « och » i Mac Roman, `\307` och `\310`).
- Volymen heter ` OS9` med ett mellanslag först (Finderns `name of startup disk`).
