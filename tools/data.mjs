// Skriver src/karna/data.h och src/karna/data.c ur JS-versionens config.js: konstanterna, tempot, våningarna,
// hissarna, platserna (SPOTS), namnen, personalen (CREW), stamgästerna (CAST) och bohaget (BOHAG).
// Strängar som simuleringen jämför (platsens sort, rastmål, roller, grupper) blir enum; text som visas blir
// Mac Roman. Personalens och stamgästernas repliker kommer med texterna i steg 5.
//
//   node tools/data.mjs [sökväg till tornet]      (standard: tornet)
import { writeFileSync } from 'node:fs';
import { execFileSync } from 'node:child_process';
import { join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { cstr, cid } from './macroman.mjs';

const tornet = resolve(process.argv[2] ?? fileURLToPath(new URL('../tornet', import.meta.url)));
const C = await import(pathToFileURL(join(tornet, 'src/config.js')).href);
let commit = 'okänd';
try { commit = execFileSync('git', ['-C', tornet, 'rev-parse', '--short', 'HEAD'], { encoding: 'utf8' }).trim(); } catch { /* inget git */ }

const h = [], c = [];
const head = `/* Genererad av tools/data.mjs ur Thohig/tornet ${commit}. Ändra inte för hand. */`;
h.push(head, '#ifndef DATA_H', '#define DATA_H', '');
c.push(head, '#include "data.h"', '');

/** double som C-literal (exakt samma värde som i JS) */
const num = x => {
  if (x === Infinity) return '1e300';
  if (Number.isInteger(x)) return x.toFixed(1);
  return String(x);
};
const bool = b => (b ? 1 : 0);

/** enum ur en lista med värden; NONE = 0 för "saknas" */
function enumOf(name, prefix, values) {
  const list = [...new Set(values.filter(v => v !== undefined && v !== null))];
  h.push(`/* ${name} */`, `enum { ${prefix}_INGEN = 0, ${list.map((v, i) => `${prefix}_${cid(v)} = ${i + 1}`).join(', ')} };`);
  h.push(`extern const char *const ${prefix.toLowerCase()}_namn[${list.length + 1}];`, '');
  c.push(`const char *const ${prefix.toLowerCase()}_namn[${list.length + 1}] = { "", ${list.map(cstr).join(', ')} };`);
  return Object.assign(v => (v === undefined || v === null ? `${prefix}_INGEN` : `${prefix}_${cid(v)}`), { list });
}

// ---------- Konstanter ----------
h.push('/* konstanter (config.js) */');
for (const n of ['CAP', 'VMAX', 'ACC', 'DOOR_T', 'DWELL', 'WALK', 'STOP_COST', 'BALANCE', 'FLOOR_M', 'MAXP', 'RATED_KG', 'FULL_LOAD',
  'START_H', 'END_H', 'REF_SCALE', 'GROUND_Y', 'FLOOR_H', 'WAIT_X1', 'STAIR_X', 'TRAIN_X0', 'TRAIN_X1', 'TRAIN_LEN', 'CAR_W', 'CAR_H', 'INNER_X1', 'DOOR_X', 'BOILER_X', 'BOILER_STAND']) {
  if (typeof C[n] !== 'number') throw new Error(`${n} saknas`);
  h.push(`#define K_${n} ${num(C[n])}`);
}
for (const n of ['CAFE', 'CONTROL', 'BREAK', 'SKY', 'ROOF', 'DOCK', 'STATION', 'MEZZ', 'TERRACE_F', 'LOBBY', 'FLOORS', 'TOP', 'SEAM_F'])
  h.push(`#define V_${n} ${C[n]}`);
h.push(`#define HAS_TOWER ${C.TOWER_X1[C.TOP] < C.BX1 ? 1 : 0}`, '#define K_FLOOR_Y(f) (K_GROUND_Y - ((f) - V_LOBBY) * K_FLOOR_H)');
h.push('');

// ---------- Tempot ----------
h.push('/* dygnets tempo (TEMPOS): från klockslag, till klockslag, spelsekunder per simuleringssekund */');
h.push('typedef struct { double from, to, scale; } Fas;', 'typedef struct { const char *namn; double wear; int n; Fas fas[12]; } Tempo;');
const tempos = Object.entries(C.TEMPOS);
h.push(`#define TEMPON ${tempos.length}`, 'extern const Tempo tempon[TEMPON];', `#define TEMPO_LANG 0`, '');
c.push(`const Tempo tempon[TEMPON] = {`);
for (const [key, t] of tempos) {
  const ph = t.phases.map(([from, sec], i) => {
    const to = i + 1 < t.phases.length ? t.phases[i + 1][0] : C.END_H;
    return `{ ${num(from)}, ${num(to)}, ${num((to - from) * 3600 / sec)} }`;
  });
  c.push(`\t{ "${key}", ${num(t.wear)}, ${t.phases.length}, { ${ph.join(', ')} } },`);
}
c.push('};', '');
if (tempos[0][0] !== 'lang') throw new Error('TEMPO_LANG ska vara först');

// ---------- Våningarna ----------
const tags = [...new Set(C.FL.flatMap(f => f.tags))];
h.push('/* våningarnas taggar som bitar */', tags.map((t, i) => `#define TAG_${cid(t)} 0x${(1 << i).toString(16)}UL`).join('\n'), '');
const tema = enumOf('våningens tema', 'TEMA', C.FL.map(f => f.theme));
h.push('typedef struct { const char *etikett; const char *namn; const char *kort; const char *besok; int tema; unsigned long tags; double oppnar, stanger; char lit, open; int variant; } Vaningsdata;');
h.push('extern const Vaningsdata vaningsdata[V_FLOORS];', '');
c.push('const Vaningsdata vaningsdata[V_FLOORS] = {');
for (const f of C.FL) {
  const mask = f.tags.reduce((m, t) => m | (1 << tags.indexOf(t)), 0);
  c.push(`\t{ ${cstr(f.label)}, ${cstr(f.name)}, ${cstr(f.short ?? f.name)}, ${f.visit ? cstr(f.visit) : '0'}, ${tema(f.theme)}, 0x${mask.toString(16)}UL, ${f.hours ? num(f.hours[0]) : '-1.0'}, ${f.hours ? num(f.hours[1]) : '-1.0'}, ${bool(f.lit)}, ${bool(f.open)}, ${f.variant ?? -1} },`);
}
c.push('};', '');

// ---------- Hissarna ----------
const grupp = enumOf('hissgrupp', 'GRUPP', C.EL.map(e => e.group));
const lista = a => `{ ${[...a, ...new Array(20 - a.length).fill(-1)].slice(0, 20).join(', ')} }`;
h.push('/* hissarna (EL): våningslistor slutar med -1; park = parkeringsvåning dag, lunch, kväll (-1 = ingen) */');
h.push('typedef struct {', '\tconst char *namn; unsigned long farg; int grupp;',
  '\tint stops[20], serves[20], upper[20]; int nstops, nserves, nupper;',
  '\tint minF, maxF, topF, startF, home, terraceF, deck2, freight, express, facade; double ratedKg;',
  '\tint park[3]; double shaftX;', '} Hissdata;');
h.push(`#define HISSAR ${C.EL.length}`, 'extern const Hissdata hissdata[HISSAR];', '');
c.push('const Hissdata hissdata[HISSAR] = {');
for (const e of C.EL) {
  const park = e.park ? ['day', 'lunch', 'evening'].map(k => C.idx(e.park[k])) : [-1, -1, -1];
  c.push(`\t{ ${cstr(e.name)}, 0x${e.color.slice(1)}UL, ${grupp(e.group)}, ${lista(e.stops)}, ${lista(e.serves)}, ${lista(e.upper)}, ` +
    `${e.stops.length}, ${e.serves.length}, ${e.upper.length}, ${e.minF}, ${e.maxF}, ${e.topF}, ${e.startF}, ${e.home}, ${e.terraceF}, ` +
    `${bool(e.deck2)}, ${bool(e.freight)}, ${bool(e.express)}, ${bool(e.facade)}, ${num(e.ratedKg)}, { ${park.join(', ')} }, ${num(C.shaftX(e.id))} },`);
}
c.push('};', '');

// ---------- Platserna ----------
const spots = C.SPOTS;
const sk = enumOf('platsens sort (k)', 'PLATS', spots.flat().map(s => s.k));
const win = enumOf('var den som sitter på platsen syns (win)', 'SYNS', spots.flat().map(s => s.win));
const post = enumOf('personalens post (post)', 'POST', [...spots.flat().map(s => s.post), ...C.CREW.map(w => w.post)]);
const where = enumOf('rastmål (where och CREW.breaks)', 'MAL', [...spots.flat().map(s => s.where), ...C.CREW.flatMap(w => w.breaks.map(b => b[2]))]);
const roll = enumOf('roller (role)', 'ROLL', [...spots.flat().map(s => s.role), ...C.CREW.map(w => w.role), ...Object.keys(C.ROLE_NAMES),
  // incidenternas roller (steg 4), sist så att de andra behåller sina värden
  'brandman', 'räddare', 'hund', 'hundfrisör']);
const item = enumOf('sak på bordet (item)', 'SAK', spots.flat().map(s => s.item));
h.push('typedef struct {', '\tdouble x; int k; int face; double lift; int win, post, mal, roll, sak;',
  '\tchar staff, front, jump, brk, bed, tour; int apt; const char *desc;', '} Plats;');
h.push('typedef struct { int n; const Plats *p; } Platslista;', 'extern const Platslista platser[V_FLOORS];', '');
spots.forEach((list, f) => {
  if (!list.length) return;
  c.push(`static const Plats platser_${f}[${list.length}] = {`);
  for (const s of list) {
    c.push(`\t{ ${num(s.x)}, ${sk(s.k)}, ${s.face ?? 0}, ${num(s.lift ?? 0)}, ${win(s.win)}, ${post(s.post)}, ${where(s.where)}, ${roll(s.role)}, ${item(s.item)}, ` +
      `${bool(s.staff)}, ${bool(s.front)}, ${bool(s.jump)}, ${bool(s.brk)}, ${bool(s.bed)}, ${bool(s.tour)}, ${s.apt ?? -1}, ${cstr(s.desc ?? '')} },`);
  }
  c.push('};');
});
c.push('const Platslista platser[V_FLOORS] = {', spots.map((l, f) => (l.length ? `\t{ ${l.length}, platser_${f} }` : '\t{ 0, 0 }')).join(',\n'), '};', '');

// ---------- Namnen ----------
h.push(`#define NAMN_ANTAL ${C.NAMES.length}`, 'extern const char *const namnlista[NAMN_ANTAL];', '');
c.push('const char *const namnlista[NAMN_ANTAL] = {');
for (let i = 0; i < C.NAMES.length; i += 10) c.push('\t' + C.NAMES.slice(i, i + 10).map(cstr).join(', ') + ',');
c.push('};', '');

// ---------- Utseendet (Look) ----------
h.push('/* ett utseende (Look i people.js) */',
  'typedef struct { unsigned long skin, shirt, pants, hairC, tieC; int hair, acc; char tie, stripe; } Utseende;', '');
const look = l => `{ 0x${l.skin.slice(1)}UL, 0x${l.shirt.slice(1)}UL, 0x${l.pants.slice(1)}UL, 0x${l.hairC.slice(1)}UL, 0x${l.tieC.slice(1)}UL, ${l.hair}, ${l.acc}, ${bool(l.tie)}, ${bool(l.stripe)} }`;

// ---------- Personalen ----------
h.push('/* husets personal (CREW): arrive -1 = på posten när dygnet börjar, -2 = kommer med en händelse */');
h.push('typedef struct { double at, sek; int mal; const char *varfor; } Rast;');
h.push('typedef struct {', '\tconst char *id, *namn, *titel; int roll, post; double from, until, arrive, kg, fit, speed; int space; char polite, urgent, guide;',
  '\tint cover, sub; int nrast; Rast rast[6]; Utseende look;', '} Personal;');
h.push(`#define PERSONAL ${C.CREW.length}`, 'extern const Personal personal[PERSONAL];', '');
c.push('const Personal personal[PERSONAL] = {');
for (const w of C.CREW) {
  const br = w.breaks.map(([at, sek, m, why]) => `{ ${num(at)}, ${num(sek)}, ${where(m)}, ${cstr(why)} }`);
  const cover = w.cover ? post(w.cover) : 'POST_INGEN';
  const sub = w.sub ? C.CREW.findIndex(x => x.id === w.sub) : -1;
  const arrive = w.arrive === null ? -1 : w.arrive === 'event' ? -2 : w.arrive;
  c.push(`\t{ "${w.id}", ${cstr(w.name)}, ${cstr(w.title)}, ${roll(w.role)}, ${post(w.post)}, ${num(w.from)}, ${w.until === null ? '-1.0' : num(w.until)}, ` +
    `${num(arrive)}, ${num(w.kg)}, ${num(w.fit)}, ${num(w.speed)}, ${w.space}, ${bool(w.polite)}, ${bool(w.urgent)}, ${bool(w.guide)}, ` +
    `${cover}, ${sub}, ${br.length}, { ${br.join(', ') || '{ 0 }'} }, ${look(w.look)} },`);
}
c.push('};', '');

// ---------- Stamgästerna ----------
const kind = enumOf('personens sort (kind)', 'SORT', ['emp', 'vis', 'staff', 'res', ...C.CAST.map(x => x.kind)]);
const quirk = enumOf('stamgästens egenhet (quirk)', 'EGEN', C.CAST.map(x => x.quirk));
h.push('/* stamgästerna (CAST): home = våning (-1 = ingen), at/leaveAt/lunchAt -1 = saknas, resident = boendetyp eller "" */');
h.push('typedef struct {', '\tconst char *id, *namn, *titel; int quirk, kind, home; double at, leaveAt, lunchAt, speed; const char *resident; Utseende look;', '} Stamgast;');
h.push(`#define STAMGASTER ${C.CAST.length}`, 'extern const Stamgast stamgaster[STAMGASTER];', '');
c.push('const Stamgast stamgaster[STAMGASTER] = {');
const homeOf = x => {
  if (!x.home) return -1;
  const byTheme = C.FL.findIndex(f => f.theme === x.home);
  return byTheme >= 0 ? byTheme : C.idx(x.home);
};
for (const x of C.CAST) {
  c.push(`\t{ "${x.id}", ${cstr(x.name)}, ${cstr(x.title)}, ${quirk(x.quirk)}, ${kind(x.kind)}, ${homeOf(x)}, ${num(x.at ?? -1)}, ${num(x.leaveAt ?? -1)}, ` +
    `${num(x.lunchAt ?? -1)}, ${num(x.speed ?? 1)}, "${x.resident ?? ''}", ${look(x.look)} },`);
}
c.push('};', '');

// ---------- Stamgästernas repliker ----------
// (say() i cast.js drar pick() ur listan, så antalet måste stämma även innan texterna visas)
const replik = enumOf('stamgästernas repliker (lines)', 'REPLIK', C.CAST.flatMap(x => Object.keys(x.lines)));
h.push('typedef struct { int stamgast, nyckel, n; const char *const *rad; } Repliker;');
const rep = C.CAST.flatMap((x, i) => Object.entries(x.lines).map(([k, rows]) => ({ i, k, rows })));
h.push(`#define REPLIKLISTOR ${rep.length}`, 'extern const Repliker repliker[REPLIKLISTOR];', '');
rep.forEach((r, j) => c.push(`static const char *const rep_${j}[${r.rows.length}] = { ${r.rows.map(cstr).join(', ')} };`));
c.push('const Repliker repliker[REPLIKLISTOR] = {', rep.map((r, j) => `\t{ ${r.i}, ${replik(r.k)}, ${r.rows.length}, rep_${j} }`).join(',\n'), '};', '');

// ---------- Bohaget ----------
const storlek = { S: 0, M: 1, L: 2, XL: 3 };
h.push('/* flyttdagens bohag (BOHAG): storlek 0-3 = S, M, L, XL */');
h.push('typedef struct { const char *id, *namn; int storlek; double kg0, kg1; const char *sprite; char lang; } Bohag;');
const bohag = Object.entries(C.BOHAG);
h.push(`#define BOHAG_ANTAL ${bohag.length}`, 'extern const Bohag bohag[BOHAG_ANTAL];');
c.push('const Bohag bohag[BOHAG_ANTAL] = {');
for (const [id, b] of bohag) c.push(`\t{ "${id}", ${cstr(b.name)}, ${storlek[b.size]}, ${num(b.kg[0])}, ${num(b.kg[1])}, ${cstr(b.sprite)}, ${bool(b.long)} },`);
c.push('};', '');
h.push('/* möblerna per boendetyp (BOHAG_BY_TYPE): index i bohag, -1 sist */');
const typer = Object.entries(C.BOHAG_BY_TYPE);
h.push(`#define BOENDETYPER ${typer.length}`, 'typedef struct { const char *typ; int mobler[6]; } Boendetyp;', 'extern const Boendetyp boendetyper[BOENDETYPER];', '');
c.push('const Boendetyp boendetyper[BOENDETYPER] = {');
for (const [typ, ids] of typer) c.push(`\t{ "${typ}", { ${[...ids.map(i => bohag.findIndex(([k]) => k === i)), -1].join(', ')} } },`);
c.push('};', '');

// ---------- Repliker i bilden: personalens (CREW lines) och småpratet från rummen (GAGS i pixfolk.js) ----------
// (småpratets listor står i gränssnittet, pixfolk.js, och läses ur källtexten: modulen går inte att importera i Node)
const rader = (rows, max) => `{ ${[...rows.slice(0, max - 1).map(cstr), '0'].join(', ')} }`;
h.push('/* personalens repliker (CREW lines): [personal][0 = på posten, 1 = på rasten], 0 sist */', '#define PERSONAL_RADER 8',
  'extern const char *const personal_rader[PERSONAL][2][PERSONAL_RADER];', '');
c.push('const char *const personal_rader[PERSONAL][2][PERSONAL_RADER] = {');
for (const w of C.CREW) c.push(`\t{ ${rader(w.lines?.post ?? [], 8)}, ${rader(w.lines?.break ?? [], 8)} },`);
c.push('};', '');
{
  const { readFileSync } = await import('node:fs');
  const src = readFileSync(join(tornet, 'src/pixfolk.js'), 'utf8');
  const block = name => {
    const i = src.indexOf(`const ${name} = `);
    if (i < 0) throw new Error(`${name} saknas i pixfolk.js`);
    let j = src.indexOf('=', i) + 1, d = 0, k = j;
    for (; k < src.length; k++) { const ch = src[k]; if (ch === '{' || ch === '[') d++; else if (ch === '}' || ch === ']') { d--; if (!d) break; } }
    return new Function(`return ${src.slice(j, k + 1)}`)();
  };
  const GAGS = block('GAGS'), ROLE = block('ROLE_GAGS'), DUTY = block('DUTY_GAGS'), STUCK = block('STUCK_GAGS');
  const temor = ['', ...tema.list], ROLL_NAMN = ['', ...roll.list];
  h.push(`#define TEMA_ANTAL ${temor.length}`, `#define ROLL_ANTAL ${ROLL_NAMN.length}`);
  h.push('/* småpratet från rummen (GAGS i pixfolk.js): per tema (TEMA_*), kontorets vanliga, per roll (ROLL_*), vaktmästaren på',
    ' * uppdrag (DUTY_*: 0 = inget, 1 läckan, 2 rulltrappan, 3 hunden, 4 gondolen) och fönsterputsaren som sitter fast; 0 sist */',
    '#define GAG_RADER 8', 'extern const char *const gag_tema[TEMA_ANTAL][GAG_RADER];', 'extern const char *const gag_vanlig[GAG_RADER];',
    'extern const char *const gag_roll[ROLL_ANTAL][GAG_RADER];', 'extern const char *const gag_uppdrag[5][GAG_RADER];', 'extern const char *const gag_fast[GAG_RADER];',
    'extern const char gag_roll_har[ROLL_ANTAL];   /* rollen har en lista (även tom) – annars kontorets */', '');
  c.push('const char *const gag_tema[TEMA_ANTAL][GAG_RADER] = {');
  for (const th of temor) c.push(`\t${rader((th && GAGS[th]) || [], 8)},   /* ${th || '-'} */`);
  c.push('};', `const char *const gag_vanlig[GAG_RADER] = ${rader(GAGS._, 8)};`);
  c.push('const char *const gag_roll[ROLL_ANTAL][GAG_RADER] = {');
  for (const r of ROLL_NAMN) c.push(`\t${rader((r && ROLE[r]) || [], 8)},   /* ${r || '-'} */`);
  c.push('};', `const char gag_roll_har[ROLL_ANTAL] = { ${ROLL_NAMN.map(r => (r in ROLE ? 1 : 0)).join(', ')} };`);
  c.push(`const char *const gag_uppdrag[5][GAG_RADER] = { ${rader([], 8)}, ${rader(DUTY.leak, 8)}, ${rader([], 8)}, ${rader(DUTY.dog, 8)}, ${rader(DUTY.gondola, 8)} };`);
  c.push(`const char *const gag_fast[GAG_RADER] = ${rader(STUCK, 8)};`, '');
}

h.push('#endif', '');
writeFileSync(new URL('../src/karna/data.h', import.meta.url), h.join('\n'));
writeFileSync(new URL('../src/karna/data.c', import.meta.url), c.join('\n'));
console.log(`src/karna/data.[ch]: ${C.FLOORS} våningar, ${C.EL.length} hissar, ${spots.flat().length} platser, ${C.NAMES.length} namn, ` +
  `${C.CREW.length} i personalen, ${C.CAST.length} stamgäster (tornet ${commit})`);
