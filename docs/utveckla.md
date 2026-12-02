# Prova under utvecklingen

Tornet provas med testbänken i [system9ssh](https://github.com/Thohig/system9ssh) (se dess README): `mac9` bygger,
installerar och kör programmet på en Mac med Mac OS 9 som nås över ssh, tar en skärmbild och hämtar loggen.

```bash
mac9 --utm                  # bygg, installera och kör i emulatorn, skärmbild och logg i out/
mac9 --utm --seconds 20     # kör längre före skärmbilden
```

`mac9` utan `--utm` kör på en riktig Mac. Loggen (`Tornet log` i Preferences) hamnar i `out/log.txt`.

Ett provbygge kan börja i ett bestämt dygn, framspolat till ett klockslag, till exempel för att se en incident:

```bash
cmake .. -DPROV_FRO=1 -DPROV_TIMME=15.5      # tillbaka: cmake .. -UPROV_FRO -UPROV_TIMME
```

En utgåva provas före släppet med `tools/slapp.sh --prova`: filerna i `dist/<version>/` är desamma som releasen
får, så `.hqx` kan föras över och packas upp på Macen som en spelare gör.
