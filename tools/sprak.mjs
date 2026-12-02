// Den engelska översättningstabellen (lang-en.js i JS-versionen) som C: src/sprak_en.h, svensk mall → engelsk mall
// ({0}, {1} … = värden), sorterad på de svenska mallarnas bytes så att txt() i src/text.c kan söka binärt.
// Texterna skrivs i Mac Roman: emoji och tecken som Mac OS 9:s typsnitt saknar tas bort eller ersätts (textMac).
//
//   node tools/sprak.mjs [sökväg till tornet]      (standard: tornet)
import { writeFileSync } from 'node:fs';
import { execFileSync } from 'node:child_process';
import { join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { macRoman } from './macroman.mjs';

const tornet = resolve(process.argv[2] ?? fileURLToPath(new URL('../tornet', import.meta.url)));
const EN = (await import(pathToFileURL(join(tornet, 'src/lang-en.js')).href)).default;
const commit = execFileSync('git', ['-C', tornet, 'rev-parse', '--short', 'HEAD']).toString().trim();

// tecken som Mac Roman har under en annan kod, eller som skrivs om
const BYT = { '°': '°', '“': '"', '”': '"', '−': '-', '×': 'x', '≈': '~', '★': '*', '¼': '1/4', '½': '1/2', 'â': 'a',
  '→': '->', '⇄': '<->', '↹': '<->', '↻': '', '▲': '^', '▼': 'v', '▶': '', '❚': '|', '✕': 'x', '♪': '', '▓': '', '▒': '', '░': '' };
const MAC_EXTRA = { '°': 0xA1 };

/** text som Mac Roman: emoji (och det som hör till dem) bort, några tecken ersätts; mellanslagen städas */
export function textMac(s) {
  let t = '';
  for (const ch of s) {
    if (BYT[ch] !== undefined) { t += BYT[ch]; continue; }
    const c = ch.codePointAt(0);
    if (c === 0x200D || c === 0xFE0F || c >= 0x1F000 || (c >= 0x2190 && c <= 0x2BFF) || (c >= 0x2600 && c <= 0x27BF)) continue;
    t += ch;
  }
  return t.replace(/^ +/, '').replace(/ {2,}/g, ' ');
}
const bytes = s => [...s].flatMap(ch => (MAC_EXTRA[ch] !== undefined ? [MAC_EXTRA[ch]] : macRoman(ch)));
const cstr = b => '"' + b.map(x => (x >= 0x80 || x === 0x22 || x === 0x5C || x < 0x20 ? '\\' + x.toString(8).padStart(3, '0') : String.fromCharCode(x))).join('') + '"';

const rader = [];
for (const [sv, en] of Object.entries(EN)) {
  const a = bytes(textMac(sv)), b = bytes(textMac(en));
  if (!a.length) continue;
  rader.push({ a, b });
}
// sorterat som strcmp med unsigned char; dubbletter (samma mall efter att emoji tagits bort) – den första gäller
const cmp = (x, y) => { for (let i = 0; i < Math.min(x.length, y.length); i++) if (x[i] !== y[i]) return x[i] - y[i]; return x.length - y.length; };
rader.sort((x, y) => cmp(x.a, y.a));
const unika = rader.filter((r, i) => i === 0 || cmp(r.a, rader[i - 1].a) !== 0);

// skyltarna i bilden står ofta i versaler (DRIFTCENTRAL, TRAPPA): korta mallar utan värden får en versal kopia
const nycklar = new Set(unika.map(r => r.a.join(',')));
const versal = [];
for (const [sv, en] of Object.entries(EN)) {
  const s = textMac(sv), e = textMac(en);
  if (!s || s.includes('{') || s.length > 28 || !/\p{L}{2}/u.test(s)) continue;
  const a = bytes(s.toUpperCase()), b = bytes(e.toUpperCase());
  if (nycklar.has(a.join(','))) continue;
  nycklar.add(a.join(','));
  versal.push({ a, b });
}
versal.sort((x, y) => cmp(x.a, y.a));

const h = [
  `/* Genererad av tools/sprak.mjs ur tornet/src/lang-en.js (tornet ${commit}) – ändra inte för hand. */`,
  '/* Svensk mall → engelsk mall i Mac Roman, sorterad för binärsökning (txt i text.c). */',
  `#define SPRAK_EN ${unika.length}`,
  'static const char *const sprak_tabell[SPRAK_EN][2] = {',
  ...unika.map(r => `\t{ ${cstr(r.a)}, ${cstr(r.b)} },`),
  '};', '',
  '/* Samma korta mallar i versaler (skyltarna i bilden). */',
  `#define SPRAK_VERSAL ${versal.length}`,
  'static const char *const sprak_versal[SPRAK_VERSAL][2] = {',
  ...versal.map(r => `\t{ ${cstr(r.a)}, ${cstr(r.b)} },`),
  '};', '',
];
writeFileSync(new URL('../src/sprak_en.h', import.meta.url), h.join('\n'));
console.log(`src/sprak_en.h: ${unika.length} mallar och ${versal.length} i versaler (tornet ${commit})`);
