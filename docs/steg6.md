# Steg 6: ljud, musik och tal

JS-versionen syntetiserar allt med Web Audio: ljudeffekterna (sound.js), husmusiken (score.js, noterna i
scoreData.js) och kassetten i hissen man följer (music.js). Mac-versionen gör samma sak med en egen synt.

## Hur det hänger ihop

| Fil | Vad |
|---|---|
| `src/ljud.c` | synten och mixern (ren C, provbar på macOS): röster med fyrkant, triangel, sågtand, puls, sinus och brus genom bi-quad-filter, och enveloppen som Web Audio räknar dem (linearRamp, exponentialRamp, setTargetAtTime); motorbrummet per hiss, husmusikens stycken med eko, inslagen och kassetten med bandsvaj; ljudlogiken ur sound.js (pling, dörrar, duns, summer, förvarningarnas och incidenternas ljud) och rytmen i huset (`onGrid`) |
| `src/musikdata.h` | genererad av `tools/musik.mjs` ur scoreData.js och music.js: styckena utlagda per sextondel med `layout()`, inslagen och kassetten |
| `src/mac/ljud_mac.c` | Sound Manager: en kanal (`sampledSynth`, stereo), 16 bitar 22 050 Hz, fyra buffertar om 2 048 ramar. Huvudslingan fyller på så att tre ligger i kö (`bufferCmd` + `callBackCmd`); återanropet räknar bara upp en räknare – inget räknas på avbrottsnivå |
| `tools/ljudprov.c` | kör ett dygn en stund och skriver ljudet som WAV på macOS (`BRAND=1` startar en brand) |

Ljudet och musiken är av från början, som i JS. Knapparna Ljud och Musik i panelen (och tangenten M) slår på.
Kassetten hörs när man följer en hiss (eller en person som åker i en); annars spelar husmusiken dygnets stycke.

## Läget

- UTM: ljudkanalen öppnas, 28–29 bilder/s med ljud och musik på; mixern tar 75–120 ms per sekund i den emulerade
  Macen (mest exp/pow i enveloppen per block om 32 ramar). Om det blir för mycket på en riktig Mac: färre röster eller
  enveloppen som tabeller.
- Hört har ingen det än: UTM:s ljud går inte att lyssna på härifrån. `build-host/ljudprov` ger WAV-filer att lyssna på.
- Talet (`src/mac/tal_mac.c`): guidens repliker på rundvisningen läses upp med Speech Manager på spelarens språk,
  helst med en kvinnlig röst. UTM har bara engelska röster (Agnes, Victoria …), så på svenska blir det text i panelen,
  som i JS när ingen svensk röst finns. Musiken sänks medan hon pratar. Rösten har ingen hört än.
