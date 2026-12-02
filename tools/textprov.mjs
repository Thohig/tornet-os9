// Kollar att varje svensk mall i C-koden finns i den engelska tabellen (src/sprak_en.h): strängarna som skickas till
// Tx(), T_satt(), logg() och etikett() m.fl. Skriver de som saknas, med den närmaste mallen i tabellen som ledtråd.
//
//   node tools/textprov.mjs
import { readFileSync, readdirSync } from 'node:fs';

const src = new URL('../src/', import.meta.url);
const filer = [...readdirSync(src).filter(f => f.endsWith('.c')).map(f => new URL(f, src)),
  ...readdirSync(new URL('karna/', src)).filter(f => f.endsWith('.c')).map(f => new URL('karna/' + f, src)),
  ...readdirSync(new URL('mac/', src)).filter(f => f.endsWith('.c')).map(f => new URL('mac/' + f, src))];

/** C-strängens innehåll som bytes (\ooo oktalt, \" \\ \n) */
function avkoda(s) {
  const b = [];
  for (let i = 0; i < s.length; i++) {
    if (s[i] !== '\\') { b.push(s.charCodeAt(i)); continue; }
    const m = /^[0-7]{1,3}/.exec(s.slice(i + 1));
    if (m) { b.push(parseInt(m[0], 8)); i += m[0].length; continue; }
    const c = s[++i];
    b.push(c === 'n' ? 10 : c === 't' ? 9 : c.charCodeAt(0));
  }
  return Buffer.from(b).toString('latin1');
}
const tabell = new Set();
for (const m of readFileSync(new URL('sprak_en.h', src), 'latin1').matchAll(/^\t\{ "((?:[^"\\]|\\.)*)", /gm)) tabell.add(avkoda(m[1]));

const KALLA = /\b(Tx|T_satt|logg|etikett|oversatt|sTop|sMid|panel_text|knapp|pev|T_in)\s*\(/g;
let saknas = 0, sedda = 0;
for (const fil of filer) {
  const kod = readFileSync(fil, 'latin1');
  for (const m of kod.matchAll(KALLA)) {
    // första strängen bland argumenten (fram till slutparentesen på samma rad)
    const rest = kod.slice(m.index + m[0].length, kod.indexOf('\n', m.index));
    const s = /"((?:[^"\\]|\\.)*)"/.exec(rest);
    if (!s) continue;
    const t = avkoda(s[1]).replace(/^ +/, '');
    if (!/[A-Za-z\x80-\xff]{2}/.test(t) || /^\{\d\}$/.test(t) || t === 'KG') continue;
    sedda++;
    if (tabell.has(t)) continue;
    saknas++;
    const rad = kod.slice(0, m.index).split('\n').length;
    console.log(`${fil.pathname.split('/src/')[1]}:${rad}: saknas: ${JSON.stringify(Buffer.from(t, 'latin1').toString('latin1'))}`);
  }
}
console.log(`${sedda} mallar, ${saknas} saknas i tabellen`);
process.exit(saknas ? 1 : 0);
