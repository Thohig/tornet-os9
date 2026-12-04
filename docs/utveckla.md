# Prova under utvecklingen

Projektet är avslutat. Det här beskriver hur arbetet gick till, och testbänken det bygger på är inte publik.

Tornet provas med testbänken system9ssh, ett privat repo bredvid det här (`~/code/system9ssh`, se dess README): `mac9` bygger,
installerar och kör programmet på en Mac med Mac OS 9 som nås över ssh, tar en skärmbild och hämtar loggen.

```bash
mac9 utm                    # bygg, installera och kör i emulatorn, skärmbild och logg i out/
mac9 utm --seconds 20       # kör längre före skärmbilden
mac9 g4 --relay             # på en riktig Mac, via reläet
```

Macen anges med sitt namn i system9ssh:s `tools/macs.txt`, där det också står vems den är och hur den nås. Utan
namn kör `mac9` på den som är märkt `default` där. Loggen (`Tornet log` i Preferences) hamnar i `out/log.txt`.

Ett provbygge kan börja i ett bestämt dygn, framspolat till ett klockslag, till exempel för att se en incident:

```bash
cmake .. -DPROV_FRO=1 -DPROV_TIMME=15.5      # tillbaka: cmake .. -UPROV_FRO -UPROV_TIMME
```

En utgåva provas före släppet med `tools/slapp.sh --prova`: filerna i `dist/<version>/` är desamma som releasen
får, så `.hqx` kan föras över och packas upp på Macen som en spelare gör.

## Utvecklingsbyggen och utgåvor

Ett vanligt bygge (`cmake --build build`, `mac9`) är ett utvecklingsbygge och heter till exempel `0.9 utv 7a0fec0`
efter den commit det byggdes ur, med ett `+` när arbetskatalogen har ändringar som inte är committade. Namnet står
i Visa info, i loggens första rad och i fönstrets titel. `cmake/version.cmake` skriver versionen vid varje bygge.
Bara `tools/slapp.sh` bygger utgåvor (`-DTORNET_UTGAVA=ON`), och de heter som taggen: `0.9e`.

## Ordningen på Macarna

Alla Macar som Tornet provas på har samma ordning, så att det som provas i emulatorn installeras och körs på samma
sätt på en riktig Mac:

| Var | Vad |
|---|---|
| *Applications (Mac OS 9):Tornet* | Den senaste utgåvan, uppackad ur releasens `.hqx`. Byts ut när en ny utgåva släpps |
| Skrivbordet: *Tornet* | Ett alias till utgåvan ovan, det enda av Tornet på skrivbordet |
| *Applications (Mac OS 9):Test Apps* | Utvecklingsbyggen från `mac9` (och `Karnprov`), utan alias |
| *Installationer och skivavbilder* (på skrivbordet) | Gamla installationsfiler (`.hqx`, `.dsk`) |

Utgåvan och utvecklingsbyggena delar *Tornet inställningar* och *Tornet log* i Preferences, så loggen är från det
som kördes senast. Skärmsläckaren är inte installerad.

Gången är densamma på alla: utvecklingsbyggen provas med `mac9` i Test Apps, utgåvan med `tools/slapp.sh --prova`
och `.hqx` från `dist/<version>/`, och en publicerad utgåva installeras först i UTM och sedan på de andra Macarna
(på en lånad Mac bara med ägarens ok).

### Installera en utgåva över ssh

```bash
H=dist/0.9e/Tornet-0.9e.hqx
ssh -F ~/code/system9ssh/ssh_config utm 'rx -t TEXT -c BnHq "HD:Desktop Folder:Installationer och skivavbilder:Tornet-0.9e.hqx"' < $H
ssh -F ~/code/system9ssh/ssh_config utm 'trash "HD:Applications (Mac OS 9):Tornet:Tornet"'
ssh -F ~/code/system9ssh/ssh_config utm 'trash "HD:Desktop Folder:Tornet"'
ssh -F ~/code/system9ssh/ssh_config utm 'debinhex - "HD:Applications (Mac OS 9):Tornet:Tornet"' < $H
```

På en annan Mac: byt `utm` mot dess namn, och `HD` mot dess startskiva.

Aliaset måste göras om vid varje utgåva. Ett alias letar först efter filens ID och först sedan efter sökvägen, så
ett gammalt alias startar den förra utgåvan ur papperskorgen. Gör det nya i Findern: öppna mappen *Tornet*,
markera spelet, Kommando-M, dra aliaset till skrivbordet och döp om det till *Tornet* (Retur, skriv, Retur).
Över ssh går det med `click`, `key` och `drag`. Flytta inte aliaset med `mv`: Findern ser det först efter en
omstart, och då uppe till vänster under menyraden. Prova med `run -t 12 "HD:Desktop Folder:Tornet"`: loggens
rad `=== start Tornet <version>` visar vilken utgåva som startade.
