// Skriver src/palett.h ur JS-versionen av Tornet: paletten Kontor 95 (PAL i src/pixpal.js) med namn, och
// sedan de andra färgerna som står som '#rrggbb' eller '#rgb' i src/*.js, de vanligaste först.
// Färger med genomskinlighet (rgba) räknas bara: hur de ska ritas på OS 9 är inte bestämt än.
//
//   node tools/palett.mjs [sökväg till tornet]      (standard: tornet)
import { readFileSync, readdirSync, writeFileSync } from 'node:fs';
import { execFileSync } from 'node:child_process';
import { join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const tornet = resolve(process.argv[2] ?? fileURLToPath(new URL('../tornet', import.meta.url)));
const ut = new URL('../src/palett.h', import.meta.url);
const { PAL } = await import(pathToFileURL(join(tornet, 'src/pixpal.js')).href);

/** '#rgb', '#rrggbb' eller 'rgba(r,g,b,a)' → { rgb, alfa } */
function tolka(s) {
  let m = /^#([0-9a-f]{3})$/i.exec(s);
  if (m) return { rgb: parseInt(m[1].split('').map(c => c + c).join(''), 16), alfa: 1 };
  m = /^#([0-9a-f]{6})$/i.exec(s);
  if (m) return { rgb: parseInt(m[1], 16), alfa: 1 };
  m = /^rgba?\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*(?:,\s*([\d.]+)\s*)?\)$/.exec(s);
  if (m) return { rgb: (+m[1] << 16) | (+m[2] << 8) | +m[3], alfa: m[4] === undefined ? 1 : +m[4] };
  throw new Error('okänd färg: ' + s);
}

const namngivna = Object.entries(PAL).filter(([, v]) => typeof v === 'string').map(([namn, v]) => ({ namn, ...tolka(v) }));
const iPal = new Set(namngivna.map(f => f.rgb));

const antal = new Map();
let rgba = 0;
const src = join(tornet, 'src');
for (const fil of readdirSync(src).filter(f => f.endsWith('.js'))) {
  const text = readFileSync(join(src, fil), 'utf8');
  for (const [s] of text.matchAll(/'#(?:[0-9a-fA-F]{6}|[0-9a-fA-F]{3})'/g)) {
    const { rgb } = tolka(s.slice(1, -1));
    if (!iPal.has(rgb)) antal.set(rgb, (antal.get(rgb) ?? 0) + 1);
  }
  rgba += [...text.matchAll(/rgba\([^)]*\)/g)].length;
}
const ovriga = [...antal].sort((a, b) => b[1] - a[1] || a[0] - b[0]).map(([rgb]) => rgb);

let commit = 'okänd';
try { commit = execFileSync('git', ['-C', tornet, 'rev-parse', '--short', 'HEAD'], { encoding: 'utf8' }).trim(); } catch { /* inget git */ }

const hex = n => '0x' + n.toString(16).padStart(6, '0');
const rader = [
  '/* Genererad av tools/palett.mjs ur Thohig/tornet ' + commit + '. Ändra inte för hand. */',
  '#ifndef PALETT_H',
  '#define PALETT_H',
  '',
  '/* Kontor 95: PAL i src/pixpal.js. alfa i hundradelar (100 = täckande). */',
  'typedef struct { const char *namn; unsigned long rgb; short alfa; } NamnFarg;',
  '',
  '#define KONTOR95_ANTAL ' + namngivna.length,
  'static const NamnFarg kontor95[KONTOR95_ANTAL] = {',
  ...namngivna.map(f => `\t{ "${f.namn}", ${hex(f.rgb)}, ${Math.round(f.alfa * 100)} },`),
  '};',
  '',
  '/* samma färger som konstanter: PAL_ink = PAL.ink */',
  ...namngivna.filter(f => f.alfa === 1).map(f => `#define PAL_${f.namn} ${hex(f.rgb)}`),
  '',
  '/* De andra färgerna i src (alla .js-filer), de vanligaste först. */',
  '#define OVRIGA_ANTAL ' + ovriga.length,
  'static const unsigned long ovriga_farger[OVRIGA_ANTAL] = {',
  ...Array.from({ length: Math.ceil(ovriga.length / 8) }, (_, i) => '\t' + ovriga.slice(i * 8, i * 8 + 8).map(hex).join(', ') + ','),
  '};',
  '',
  '/* rgba(...) i src (alla .js-filer): ritas inte än */',
  '#define RGBA_ANTAL ' + rgba,
  '',
  '#endif',
  '',
];
writeFileSync(ut, rader.join('\n'));
console.log(`src/palett.h: ${namngivna.length} namngivna, ${ovriga.length} övriga, ${rgba} rgba (tornet ${commit})`);
