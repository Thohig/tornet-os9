#!/bin/bash
# Jämför C-kärnan med JS-versionen steg för steg för en rad frön: ./tools/provfron.sh 1 100 [lugn|normal|kaos] [styrlogik]
# Skriver en rad per frö som skiljer sig, och hur många som var lika.
set -u
cd "$(dirname "$0")/.."
mkdir -p build-host
cc -std=gnu89 -Wall -ffp-contract=off -Isrc -Isrc/karna -o build-host/spar tools/spar.c src/karna/[a-z]*.c -lm || exit 1
lika=0; olika=0
for s in $(seq "${1:-1}" "${2:-20}"); do
	node tools/spar.mjs "$s" 1 "${3:-lugn}" "${4:-smart}" > build-host/prov-js.txt
	build-host/spar "$s" 1 "${3:-lugn}" "${4:-smart}" > build-host/prov-c.txt
	if r=$(node tools/jamfor.mjs build-host/prov-js.txt build-host/prov-c.txt); then lika=$((lika + 1))
	else olika=$((olika + 1)); echo "frö $s: $(echo "$r" | head -4 | tr '\n' ' ' | cut -c1-220)"; fi
done
echo "lika: $lika, olika: $olika"
