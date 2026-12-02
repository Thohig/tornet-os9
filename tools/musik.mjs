// Gör om husmusiken (tornet/src/scoreData.js) och hissmusiken (music.js) till C: src/musikdata.h.
// Styckena läggs ut per steg (sextondel) med layout() ur scoreData.js, så att C-versionen spelar exakt samma toner.
//
//   node tools/musik.mjs
import { writeFileSync } from 'node:fs';
import { execFileSync } from 'node:child_process';
import { fileURLToPath, pathToFileURL } from 'node:url';

const tornet = fileURLToPath(new URL('../tornet', import.meta.url));
const src = pathToFileURL(tornet + '/src/').href;
const { PIECES, CUES, layout } = await import(src + 'scoreData.js');
const { SONG, hz } = await import(src + 'music.js');
const commit = execFileSync('git', ['-C', tornet, 'rev-parse', '--short', 'HEAD']).toString().trim();

const INST = ['sq', 'pulse', 'tri', 'comp', 'vib', 'mute', 'soft', 'pad', 'box', 'boxlo', 'tuba', 'hum', 'whistle', 'chime', 'sn', 'brush', 'hat', 'thump'];
const ii = n => { const i = INST.indexOf(n); if (i < 0) throw new Error(`okänt instrument ${n}`); return i; };
const f3 = x => (Math.round(x * 1000) / 1000).toString();
const ev = (inst, fs, len, extra = 0) => `{ ${inst}, ${fs.length}, { ${[...fs, 0, 0, 0, 0].slice(0, 4).map(f3).join(', ')} }, ${len}, ${extra} }`;

const ut = [`/* Genererad av tools/musik.mjs ur tornet/src/scoreData.js och music.js (tornet ${commit}) – ändra inte för hand. */`,
  '/* Husmusikens stycken och korta inslag, och kassetten i hissarna (ljud.c). */', '',
  `enum { ${INST.map(n => `I_${n.toUpperCase()}`).join(', ')}, I_ANTAL };`,
  '/* en ton (eller ett slag) som börjar i ett steg: instrument, antal toner, tonerna i Hz, längd i steg, extra (kassetten: accent) */',
  'typedef struct { unsigned char inst, nf; float f[4]; unsigned char len, extra; } Ton;',
  '/* ett stycke: tempo, steg per takt, swing, eko (tid, återkoppling, mix), svaret på tågets signal, stegen */',
  'typedef struct { const char *nyckel; float bpm; int bar; float swing, echoT, echoFb, echoMix; float ans[2]; int nsteg; const short *start; const Ton *ton; } Stycke;',
  'typedef struct { unsigned char inst; float f, at, dur; } Inslag;', ''];

const keys = Object.keys(PIECES);
for (const k of keys) {
  const P = PIECES[k], steps = layout(P);
  const start = [], tons = [];
  for (const s of steps) { start.push(tons.length); for (const e of s) tons.push(ev(`I_${e.inst.toUpperCase()}`, e.f, e.len)); }
  start.push(tons.length);
  ut.push(`static const short ${k}_start[${start.length}] = { ${start.join(', ')} };`);
  ut.push(`static const Ton ${k}_ton[${Math.max(1, tons.length)}] = {\n\t${tons.join(',\n\t')}\n};`);
}
ut.push(`#define STYCKEN ${keys.length}`);
ut.push(`enum { ${keys.map(k => `S_${k.toUpperCase()}`).join(', ')} };`);
ut.push('static const Stycke stycken[STYCKEN] = {');
for (const k of keys) {
  const P = PIECES[k], e = P.echo || { time: 0, fb: 0, mix: 0 };
  ut.push(`\t{ "${k}", ${P.bpm}, ${P.bar}, ${P.swing || 0}, ${e.time}, ${e.fb}, ${e.mix}, { ${P.ans.map(n => f3(hz(n))).join(', ')} }, ${layout(P).length}, ${k}_start, ${k}_ton },`);
}
ut.push('};', '');
const cues = Object.keys(CUES);
ut.push(`enum { ${cues.map(c => `C_${c.toUpperCase()}`).join(', ')}, C_ANTAL };`);
for (const c of cues) ut.push(`static const Inslag cue_${c}[${CUES[c].length}] = { ${CUES[c].map(([i, n, at, d]) => `{ I_${i.toUpperCase()}, ${f3(hz(n))}, ${at}, ${d} }`).join(', ')} };`);
ut.push(`static const Inslag *const inslag[C_ANTAL] = { ${cues.map(c => `cue_${c}`).join(', ')} };`);
ut.push(`static const int ninslag[C_ANTAL] = { ${cues.map(c => CUES[c].length).join(', ')} };`, '');

// kassetten (music.js): låten utlagd per sextondel, som EVENTS där
const LEN = SONG.length * 16;
const BASS = [[0, 0, 6], [6, 1, 2], [8, 1, 6], [14, 0, 2]], COMP = [0, 3, 6, 10, 12, 18, 22, 24, 28], RIM = [0, 6, 12, 20, 26];
const kstart = [], kton = [];
for (let i = 0; i < LEN; i++) {
  const bar = SONG[Math.floor(i / 16)], s = i % 16, two = i % 32;
  kstart.push(kton.length);
  for (const [n, at, len] of bar.mel) if (at === s) kton.push(ev('K_MEL', [hz(n)], len));
  for (const [at, kk, len] of BASS) if (at === s) kton.push(ev('K_BASS', [hz(bar.bass[kk])], len));
  if (COMP.includes(two)) kton.push(ev('K_COMP', bar.chord.map(hz), 2));
  if (RIM.includes(two)) kton.push(ev('K_RIM', [], 1));
  kton.push(ev('K_SHK', [], 1, s % 4 === 2 ? 1 : 0));
}
kstart.push(kton.length);
ut.push('enum { K_MEL, K_BASS, K_COMP, K_RIM, K_SHK };');
ut.push(`#define KASSETT_LEN ${LEN}`);
ut.push(`static const short kassett_start[${kstart.length}] = { ${kstart.join(', ')} };`);
ut.push(`static const Ton kassett_ton[${kton.length}] = {\n\t${kton.join(',\n\t')}\n};`, '');
writeFileSync(new URL('../src/musikdata.h', import.meta.url), ut.join('\n'));
console.log(`src/musikdata.h: ${keys.length} stycken, ${cues.length} inslag, kassetten ${LEN} steg (tornet ${commit})`);
