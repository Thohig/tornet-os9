#!/bin/sh
# Släpper nästa utgåva av Tornet på GitHub: bygger, provar kärnan, paketerar, taggar och lägger upp releasen.
#
#   tools/slapp.sh            visar vad som ska släppas och frågar innan något pushas
#   tools/slapp.sh --prova    bygger och paketerar bara, utan tagg och release
#   tools/slapp.sh --utkast   lägger releasen som utkast, som publiceras för hand på GitHub
#
# Versionen: project() i CMakeLists.txt ger grunden (0.9). Finns ingen tagg v0.9 släpps 0.9, annars nästa bokstav
# efter den högsta taggen: 0.9a, 0.9b … När 1.0 är redo ändras bara project(), och nästa utgåva blir 1.0.
# Bygget görs i build-release/ med den lokala Retro68 (RETRO68, som i tools/paketera.sh), filerna hamnar i
# dist/<version>/.
set -eu

ROT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROT"
RETRO68=${RETRO68:-$HOME/git/Retro68-build/toolchain}
export RETRO68
BYGGE=$ROT/build-release
LAGE=publicera
case "${1:-}" in
    --prova) LAGE=prova ;;
    --utkast) LAGE=utkast ;;
    "") ;;
    *) echo "okänt val: $1 (--prova eller --utkast)" >&2; exit 2 ;;
esac

fel() { echo "slapp: $*" >&2; exit 1; }

# ---- läget i git: allt committat och pushat, på main ----
if [ "$LAGE" != prova ]; then
    [ "$(git rev-parse --abbrev-ref HEAD)" = main ] || fel "släpp bara från main"
    [ -z "$(git status --porcelain)" ] || fel "det finns ändringar som inte är committade"
    git fetch -q --tags origin
    [ "$(git rev-parse HEAD)" = "$(git rev-parse origin/main)" ] || fel "main är inte samma som origin/main: pusha (eller hämta) först"
    command -v gh >/dev/null || fel "saknar gh (GitHub CLI)"
    gh auth status >/dev/null 2>&1 || fel "gh är inte inloggad (gh auth login)"
fi

# ---- nästa version ----
GRUND=$(sed -n 's/^project(Tornet VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
[ -n "$GRUND" ] || fel "hittar ingen version i CMakeLists.txt"
if [ -z "$(git tag -l "v$GRUND")" ]; then
    BOKSTAV=
else
    SENASTE=$(git tag -l "v$GRUND[a-z]" | sed "s/^v$GRUND//" | sort | tail -1)
    case "$SENASTE" in
        "") BOKSTAV=a ;;
        z) fel "v${GRUND}z finns redan: höj versionen i project()" ;;
        *) BOKSTAV=$(echo "$SENASTE" | tr 'a-y' 'b-z') ;;
    esac
fi
VERSION=$GRUND$BOKSTAV
TAGG=v$VERSION
FORRA=$(git describe --tags --abbrev=0 2>/dev/null || true)
echo "== Tornet $VERSION (förra: ${FORRA:-ingen})"

# ---- kärnan: samma dygn som JS-versionen (kontrollsummorna i docs/steg4.md) ----
mkdir -p build-host
cc -std=gnu89 -ffp-contract=off -Isrc -Isrc/karna -o build-host/karnsumma tools/karnsumma.c src/karna/[a-z]*.c -lm
SUMMOR=$(build-host/karnsumma | sed -n 's/.*kontrollsumma: \([0-9a-f]*\).*/\1/p' | tr '\n' ' ')
[ "$SUMMOR" = "88ad16a3 da63d69a c1b13aa2 " ] || fel "kärnans kontrollsummor har ändrats: $SUMMOR(väntade 88ad16a3 da63d69a c1b13aa2)"
echo "== kärnan: kontrollsummorna stämmer"

# ---- bygge och paket ----
cmake -S . -B "$BYGGE" -DTORNET_BOKSTAV="$BOKSTAV" -DTORNET_UTGAVA=ON \
    -DCMAKE_TOOLCHAIN_FILE="$RETRO68/powerpc-apple-macos/cmake/retroppc.toolchain.cmake" >/dev/null
cmake --build "$BYGGE" -j4 >/dev/null
UT=$ROT/dist/$VERSION
rm -rf "$UT"
BYGGE=$BYGGE UT=$UT tools/paketera.sh "$VERSION" >/dev/null
echo "== paketet i dist/$VERSION:"
ls -l "$UT" | sed 1d

# ---- releasetexten ----
TEXT=$UT/release.md
{
    echo "Tornet, skyskrapan med åtta hissar i 16-bitars pixelgrafik, som ett eget program för Mac OS 9.2.2 på PowerPC."
    echo
    echo "**Krav:** Mac OS 9.2.2 på en PowerPC-Mac, 8 MB minne (minst 6 MB) och en skärm på 800×600 eller mer."
    echo
    echo "| Fil | Vad |"
    echo "|---|---|"
    echo "| \`Tornet-$VERSION.hqx\` | Spelet som BinHex: packa upp med StuffIt Expander på Macen |"
    echo "| \`Tornet-$VERSION.bin\` | Spelet som MacBinary, om filen förs över oförändrad |"
    if [ -f "$UT/Tornet-skarmslackare-$VERSION.dsk" ]; then
        echo "| \`Tornet-skarmslackare-$VERSION.dsk\` | Skärmsläckaren (valfri) på en diskett (behåll ändelsen \`.dsk\`) |"
        echo "| \`Tornet-vakt-\`, \`Tornet-skarmslackare-panel-\`, \`Tornet-vila-$VERSION.hqx\` | Skärmsläckarens tre program som BinHex (valfria) |"
    fi
    echo "| \`*.sha256\` | Kontrollsummor |"
    echo
    if [ -f "$UT/Tornet-skarmslackare-$VERSION.dsk" ]; then
        echo "För spelet behövs bara \`Tornet-$VERSION.hqx\` (eller \`.bin\`). Skärmsläckaren är ett tillval: spelet behöver den inte, och den behöver inte spelet. Se [Som skärmsläckare](https://github.com/Thohig/tornet-os9#som-skärmsläckare) i README."
        echo
    fi
    # (en rad per stycke: GitHub gör radbrytningar i releasetexten till <br>)
    echo "Hämta filen på en modern dator: webbläsarna i Mac OS 9 klarar inte GitHubs https. Packa inte upp \`.hqx\` eller \`.bin\` på den moderna datorn. Hela anvisningen står under [Installera](https://github.com/Thohig/tornet-os9#installera) i README."
    if [ -n "$FORRA" ]; then
        echo
        echo "## Ändringar sedan ${FORRA#v}"
        echo
        git log --reverse --no-merges --format='- %s' "$FORRA..HEAD"
    fi
} > "$TEXT"
echo "== releasetexten (dist/$VERSION/release.md):"
sed 's/^/   /' "$TEXT"

if [ "$LAGE" = prova ]; then
    echo "== provet klart: ingen tagg och ingen release"
    exit 0
fi

# ---- tagg och release ----
[ "$LAGE" = utkast ] && SOM="som utkast" || SOM="publikt"
echo "Redigera gärna dist/$VERSION/release.md först: texten läses när du svarar."
printf "Tagga %s, pusha taggen och lägg upp releasen %s? [j/N] " "$TAGG" "$SOM"
read svar
[ "$svar" = j ] || [ "$svar" = J ] || fel "avbrutet: ingenting är taggat eller pushat"

git tag -a "$TAGG" -m "Tornet $VERSION"
git push -q origin "$TAGG"
UTKAST=
[ "$LAGE" = utkast ] && UTKAST=--draft
set -- "$UT"/*.hqx "$UT"/*.bin "$UT"/*.sha256
[ -f "$UT/Tornet-skarmslackare-$VERSION.dsk" ] && set -- "$@" "$UT/Tornet-skarmslackare-$VERSION.dsk"
gh release create "$TAGG" $UTKAST --verify-tag --title "Tornet $VERSION" --notes-file "$TEXT" "$@"
echo "== Tornet $VERSION är släppt: https://github.com/Thohig/tornet-os9/releases/tag/$TAGG"
