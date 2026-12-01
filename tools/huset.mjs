// Skriver src/huset.h ur JS-versionen av Tornet: husets mått och våningar (src/config.js), hissarna,
// himlens färger över dygnet (SKY i src/view.js) och bitmappstypsnittet 3x5 (src/pixart.js).
// Text skrivs som Mac Roman, så att å, ä och ö visas rätt på Macen.
//
//   node tools/huset.mjs [sökväg till tornet]      (standard: tornet)
import { readFileSync, writeFileSync } from 'node:fs';
import { execFileSync } from 'node:child_process';
import { join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const tornet = resolve(process.argv[2] ?? fileURLToPath(new URL('../tornet', import.meta.url)));
const ut = new URL('../src/huset.h', import.meta.url);
const C = await import(pathToFileURL(join(tornet, 'src/config.js')).href);

// ---------- Mac Roman ----------
const MAC = { 'Ä': 0x80, 'Å': 0x81, 'É': 0x83, 'Ö': 0x85, 'Ü': 0x86, 'é': 0x8E, 'ä': 0x8A, 'å': 0x8C, 'ö': 0x9A, 'ü': 0x9F,
  '–': 0xD0, '·': 0xE1, '•': 0xA5 };
/** text → bytes i Mac Roman (kastar för tecken som saknas) */
function macRoman(s) {
  return [...s].map(ch => {
    const c = ch.codePointAt(0);
    if (c < 0x80) return c;
    if (MAC[ch] !== undefined) return MAC[ch];
    throw new Error(`tecknet ${ch} finns inte i Mac Roman-tabellen (${s})`);
  });
}
/** C-sträng: Mac Roman med \ooo för allt utanför ASCII (oktalt, så att nästa tecken aldrig blir en del av koden) */
const cstr = s => '"' + macRoman(s).map(b => (b >= 0x80 || b === 0x22 || b === 0x5C ? '\\' + b.toString(8).padStart(3, '0') : String.fromCharCode(b))).join('') + '"';

// ---------- Typsnittet ----------
// G i pixart.js är bara strängar: plocka ut objektet och läs det som ett uttryck
const pixart = readFileSync(join(tornet, 'src/pixart.js'), 'utf8');
const gText = /const G = (\{[\s\S]*?\n\});/.exec(pixart)[1];
const G = Function('"use strict"; return (' + gText + ');')();
const accText = /const ACCENT = (\{[^\n]*\});/.exec(pixart)[1];
const ACCENT = Function('"use strict"; return (' + accText + ');')();

/** glyf per Mac Roman-kod: bredd, fem rader och accentraden som bitar (vänstra pixeln = högsta biten) */
const glyfer = new Array(256).fill(null);
const bitar = r => [...r].reduce((v, b) => (v << 1) | (b === '#' ? 1 : 0), 0);
const satt = (kod, rows, acc) => { glyfer[kod] = { w: rows[0].length, rows: rows.map(bitar), acc: acc ? bitar(acc) : 0 }; };
for (const [ch, rows] of Object.entries(G)) {
  let kod;
  try { kod = macRoman(ch); } catch { continue; } // (pilar och emoji finns inte i Mac Roman)
  if (kod.length !== 1) continue;
  satt(kod[0], rows, null);
  // gemener ritas som versaler (glyph() i pixart.js gör toUpperCase)
  if (/[A-Z]/.test(ch)) satt(ch.toLowerCase().charCodeAt(0), rows, null);
}
// pilarna, som saknas i Mac Roman, får kontrolltecknen 1–3 (\001 = ▲, \002 = ▼, \003 = →)
for (const [ch, kod] of [['▲', 1], ['▼', 2], ['→', 3]]) if (G[ch]) satt(kod, G[ch], null);
for (const [ch, [bas, acc]] of Object.entries(ACCENT)) {
  satt(macRoman(ch)[0], G[bas], acc);
  satt(macRoman(ch.toLowerCase())[0], G[bas], acc);
}

// ---------- Himlen ----------
const view = readFileSync(join(tornet, 'src/view.js'), 'utf8');
const SKY = Function('"use strict"; return (' + /export const SKY = (\[[\s\S]*?\n\]);/.exec(view)[1] + ');')();

// ---------- Hissarna ----------
const mask = fs => fs.reduce((m, f) => m | (1 << f), 0) >>> 0;
const hex = n => '0x' + n.toString(16).padStart(6, '0');
const rgb = s => hex(parseInt(s.slice(1), 16));

let commit = 'okänd';
try { commit = execFileSync('git', ['-C', tornet, 'rev-parse', '--short', 'HEAD'], { encoding: 'utf8' }).trim(); } catch { /* inget git */ }

const r = [];
r.push(`/* Genererad av tools/huset.mjs ur Thohig/tornet ${commit}. Ändra inte för hand. */`);
r.push('#ifndef HUSET_H', '#define HUSET_H', '');
r.push('/* världens mått (världsenheter; en pixel i bilden är PX enheter) */');
const def = (n, v) => r.push(`#define ${n} ${v}`);
def('PX', 2);
for (const n of ['FLOOR_H', 'ROOF_Y', 'GROUND_Y', 'W', 'H', 'LAND_X0', 'DOOR_X', 'INNER_X1', 'SHAFT_X0', 'SHAFT_W', 'BX0', 'BX1',
  'CAR_H', 'FLOORS', 'TOP', 'LOBBY', 'STATION', 'SKY', 'SEAM_F', 'DOCK', 'CONTROL', 'BREAK', 'ROOF', 'MEZZ', 'TERRACE_F']) {
  if (typeof C[n] !== 'number') throw new Error(`${n} saknas i config.js`);
  def(n === 'SKY' ? 'SKY_F' : n === 'BREAK' ? 'BREAK_F' : n === 'ROOF' ? 'ROOF_F' : n, C[n]);
}
r.push('#define FLOOR_Y(f) (GROUND_Y - ((f) - LOBBY) * FLOOR_H)', '#define SURF(f) (FLOOR_Y(f) - 4)', '');

r.push('/* tornets högerkant på varje våning (indrag ovanför sky lobbyn) */');
r.push(`static const short tower_x1[FLOORS] = { ${C.TOWER_X1.join(', ')} };`, '');

r.push('/* våningarna nerifrån och upp: etikett, namn, tema och temats färg */');
r.push('typedef struct { const char *etikett; const char *namn; const char *tema; unsigned long acc; } Vaning;');
r.push('static const Vaning vaningar[FLOORS] = {');
for (const f of C.FL) r.push(`\t{ ${cstr(f.label)}, ${cstr(f.name)}, "${f.theme}", ${rgb(f.acc)} },`);
r.push('};', '');

r.push('/* hissarna: våningarna som bitmasker (bit f = våning f) */');
r.push('typedef struct {');
r.push('\tconst char *namn; unsigned long farg;');
r.push('\tshort x;              /* schaktets vänsterkant (shaftX) */');
r.push('\tshort minF, maxF, topF;');
r.push('\tunsigned long stops;  /* där nedre däcket stannar */');
r.push('\tunsigned long serves; /* där folk kliver på och av (båda däcken) */');
r.push('\tchar express, facade;');
r.push('} HissGeom;');
r.push(`#define HISSAR ${C.EL.length}`);
r.push('static const HissGeom hissar[HISSAR] = {');
for (const e of C.EL) {
  r.push(`\t{ ${cstr(e.name)}, ${rgb(e.color)}, ${C.shaftX(e.id)}, ${e.minF}, ${e.maxF}, ${e.topF}, ${hex(mask(e.stops))}, ${hex(mask(e.serves))}, ${e.express ? 1 : 0}, ${e.facade ? 1 : 0} },`);
}
r.push('};', '');

r.push('/* himlen över dygnet (SKY i view.js): timme, färgen högst upp och längst ner */');
r.push('typedef struct { float h; unsigned long a, b; } HimmelPunkt;');
r.push(`#define HIMMEL_PUNKTER ${SKY.length}`);
r.push('static const HimmelPunkt himmel_punkter[HIMMEL_PUNKTER] = {');
for (const [h, a, b] of SKY) r.push(`\t{ ${Number.isInteger(h) ? h + ".0" : h}f, ${rgb(a)}, ${rgb(b)} },`);
r.push('};', '');

r.push('/* typsnittet 3x5 per Mac Roman-kod: bredd (0 = saknas), raderna och accentraden (vänstra pixeln = högsta biten) */');
r.push('typedef struct { unsigned char w; unsigned char rad[5]; unsigned char acc; } Glyf;');
r.push('static const Glyf glyfer[256] = {');
for (let k = 0; k < 256; k++) {
  const gl = glyfer[k];
  r.push(gl ? `\t{ ${gl.w}, { ${gl.rows.join(', ')} }, ${gl.acc} }, /* ${k} */` : `\t{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* ${k} */`);
}
r.push('};', '');

// ---------- LED-siffrorna (4×7) på korgarnas överkant ----------
const LED = Function('"use strict"; return (' + /const LED = (\{[\s\S]*?\n\});/.exec(pixart)[1] + ');')();
const ledKod = ch => (ch === '▲' ? 1 : ch === '▼' ? 2 : macRoman(ch)[0]);
r.push('/* LED-tecknen (pixart.js): kod (1 = ▲, 2 = ▼, annars Mac Roman), bredd och sju rader (vänstra pixeln = högsta biten) */');
r.push('typedef struct { unsigned char kod, w, rad[7]; } Ledtecken;');
r.push(`#define LEDTECKEN ${Object.keys(LED).length}`, 'static const Ledtecken ledtecken[LEDTECKEN] = {');
for (const [ch, rows] of Object.entries(LED)) r.push(`\t{ ${ledKod(ch)}, ${rows[0].length}, { ${rows.map(bitar).join(', ')} } },`);
r.push('};', '');

// ---------- Lastfigurerna (CARGO_ROWS i pixpeople.js) ----------
const pp = readFileSync(join(tornet, 'src/pixpeople.js'), 'utf8');
const INK = '#1a1a1a';
const POODLE = { W: '#fff4fb', w: '#e3c9dc', K: INK, N: '#2a1d3a', P: '#ff4fa3' };
const SHAGGY = { W: '#b9a27e', w: '#8f7a58', K: INK, N: '#2a1d3a', P: '#3f7cff' };
const CARGO = Function('INK', 'POODLE', 'SHAGGY', '"use strict"; return (' + /const CARGO_ROWS = (\{[\s\S]*?\n\});/.exec(pp)[1] + ');')(INK, POODLE, SHAGGY);
const liftOf = kind => (kind === 'guld' ? 7 : kind === 'ryggsäck' ? 11 : kind === 'portfölj' ? 6 : kind === 'ballonger' ? 9 : kind === 'tårta' ? 9 : kind === 'pizza' ? 14
  : kind === 'verktygslåda' ? 6 : kind === 'flyttlåda' ? 9 : kind === 'filtar' ? 18 : kind === 'bår' || kind === 'bårP' ? 4 : 0);
r.push('/* lastfigurerna: namn, bredd, höjd, förskjutning (dx åt höger) och höjd över fötterna; varje pixel är en färg eller -1 */');
r.push('typedef struct { const char *namn; int w, h, dx, lift; const long *pix; } Lastfigur;');
const kinds = Object.entries(CARGO);
kinds.forEach(([kind, d], i) => {
  const w = Math.max(...d.rows.map(x => x.length)), h = d.rows.length;
  const px = [];
  for (const row of d.rows) for (let x = 0; x < w; x++) { const ch = row[x] ?? '.'; const c = ch === '.' || ch === ' ' ? null : d.pal[ch]; px.push(c ? '0x' + c.slice(1) + 'L' : '-1L'); }
  r.push(`static const long lastpix_${i}[${w * h}] = { ${px.join(', ')} };`);
});
r.push(`#define LASTFIGURER ${kinds.length}`, 'static const Lastfigur lastfigurer[LASTFIGURER] = {');
kinds.forEach(([kind, d], i) => r.push(`\t{ ${cstr(kind)}, ${Math.max(...d.rows.map(x => x.length))}, ${d.rows.length}, ${d.dx}, ${liftOf(kind)}, lastpix_${i} },`));
r.push('};', '');

// ---------- Glimtarna av rummen längst in i korridoren (GLIMPSE i pixhall.js) ----------
const ph = readFileSync(join(tornet, 'src/pixhall.js'), 'utf8');
const GL = Function('INK', '"use strict"; return (' + /const GLIMPSE = (\{[\s\S]*?\n\});/.exec(ph)[1] + ');')(INK);
r.push('/* glimtarna per tema: samma format som lastfigurerna, utan kontur */');
const gl = Object.entries(GL);
gl.forEach(([th, [rows, pal]], i) => {
  const w = Math.max(...rows.map(x => x.length)), h = rows.length, px = [];
  for (const row of rows) for (let x = 0; x < w; x++) { const ch = row[x] ?? '.'; const c = ch === '.' || ch === ' ' ? null : pal[ch]; px.push(c ? '0x' + c.slice(1) + 'L' : '-1L'); }
  r.push(`static const long glimtpix_${i}[${w * h}] = { ${px.join(', ')} };`);
});
r.push(`#define GLIMTAR ${gl.length}`, 'static const Lastfigur glimtar[GLIMTAR] = {');
gl.forEach(([th, [rows]], i) => r.push(`\t{ "${th}", ${Math.max(...rows.map(x => x.length))}, ${rows.length}, 0, 0, glimtpix_${i} },`));
r.push('};', '', '#endif', '');

writeFileSync(ut, r.join('\n'));
console.log(`src/huset.h: ${C.FLOORS} våningar, ${C.EL.length} hissar, bild ${(C.W - C.LAND_X0) / 2}x${C.H / 2} pixlar, ` +
  `${glyfer.filter(Boolean).length} glyfer (tornet ${commit})`);
