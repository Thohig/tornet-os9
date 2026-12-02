#!/bin/sh
# Paketerar Retro68-bygget för nedladdning: tre filer med versionsnummer i namnet.
#
#   tools/paketera.sh [version]        (från repots rot, efter cmake --build build)
#
#   dist/Tornet-<version>.bin   MacBinary, som bygget gör den (med hasBundle)
#   dist/Tornet-<version>.hqx   BinHex 4.0, ren text som tål allt (tools/binhex.py)
#   dist/Tornet-<version>.dsk   HFS-skiva med programmet, för emulatorer och Disk Copy
#
# Utan argument tas versionen från project() i CMakeLists.txt, samma som i 'vers'-resursen.
# Retro68:s Tornet.dsk saknar hasBundle (flaggan sätts i Tornet.bin efter bygget),
# så skivan görs om här ur Tornet.bin med hfsutils från Retro68.
set -eu

ROT=$(cd "$(dirname "$0")/.." && pwd)
BYGGE=${BYGGE:-$ROT/build}
UT=${UT:-$ROT/dist}
RETRO68=${RETRO68:-$HOME/git/Retro68-build/toolchain}
PATH=$RETRO68/bin:$PATH

VERSION=${1:-$(sed -n 's/^project(Tornet VERSION \([0-9.]*\).*/\1/p' "$ROT/CMakeLists.txt")}
[ -n "$VERSION" ] || { echo "hittar ingen version i CMakeLists.txt" >&2; exit 1; }
NAMN=Tornet-$VERSION
BIN=$BYGGE/Tornet.bin

[ -f "$BIN" ] || { echo "saknar $BIN: bygg först" >&2; exit 1; }
for v in hformat hcopy humount; do
    command -v $v >/dev/null || { echo "saknar $v (hfsutils i Retro68, RETRO68=$RETRO68)" >&2; exit 1; }
done

mkdir -p "$UT"
python3 "$ROT/tools/bundleflagga.py" "$BIN"
cp "$BIN" "$UT/$NAMN.bin"
python3 "$ROT/tools/binhex.py" "$BIN" "$UT/$NAMN.hqx"

# Skivan: programmet plus 512 kB, i hela kB. hfsutils sparar aktuell volym i $HOME/.hcwd,
# så ge den en egen tillfällig mapp i stället för den riktiga hemkatalogen.
TMP=$(mktemp -d "${TMPDIR:-/tmp}/paketera.XXXXXX")
trap 'rm -f "$TMP/.hcwd" "$TMP/koll.bin"; rmdir "$TMP"' EXIT
STORLEK=$(( $(wc -c < "$BIN") / 1024 + 512 ))
DSK=$UT/$NAMN.dsk
dd if=/dev/zero of="$DSK" bs=1024 count=$STORLEK 2>/dev/null
HOME=$TMP hformat -l Tornet "$DSK" >/dev/null
HOME=$TMP hcopy -m "$BIN" :Tornet
HOME=$TMP hcopy -m :Tornet "$TMP/koll.bin"
HOME=$TMP humount >/dev/null

# Kontroll: programmet på skivan och i BinHex-filen är detsamma som i Tornet.bin
# (namn, typ, skapare, båda grenarna), och hasBundle är satt.
python3 - "$BIN" "$TMP/koll.bin" "$UT/$NAMN.hqx" "$ROT/tools" <<'EOF'
import sys
sys.path.insert(0, sys.argv[4])
from binhex import las_macbinary, las_binhex
facit = las_macbinary(sys.argv[1])
for namn, fil in (("skivan", las_macbinary(sys.argv[2])), ("BinHex", las_binhex(sys.argv[3]))):
    if fil[3] & 0x2000 == 0:
        sys.exit("%s: hasBundle saknas" % namn)
    if fil[:3] != facit[:3] or fil[4:] != facit[4:]:
        sys.exit("%s: skiljer sig från Tornet.bin" % namn)
    print("%s: %s %s/%s, flaggor %04X, data %d, resurser %d" % (namn, fil[0].decode('mac_roman'),
          fil[1].decode(), fil[2].decode(), fil[3], len(fil[4]), len(fil[5])))
EOF

cd "$UT"
ls -l "$NAMN.bin" "$NAMN.hqx" "$NAMN.dsk"
shasum -a 256 "$NAMN.bin" "$NAMN.hqx" "$NAMN.dsk" > "$NAMN.sha256"
