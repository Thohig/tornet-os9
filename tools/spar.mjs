// Spåret av ett lugnt dygn i JS-versionen: en rad per simulerad sekund (var 30:e steg) med klockan, hissarna
// och folket. C-versionen (tools/spar.c) skriver samma format, och tools/jamfor.mjs visar första raden där de skiljer sig.
//
//   node tools/spar.mjs [frö] [steg per rad] [lugn|normal|kaos] > build-host/spar-js.txt     (standard: 101, 30, lugn)
//   node tools/spar.mjs --slump [frö]       de första talen i några slumpströmmar efter setSeed (för slump.c)
//
// Lugnt dygn: styrlogiken Smart, slumpen av, inga felknappar, ingen nattservice, långt dygn (spelets tempo).
import { fileURLToPath, pathToFileURL } from 'node:url';

const src = pathToFileURL(fileURLToPath(new URL('../tornet/src/', import.meta.url))).href;
const { S, hooks, hour } = await import(src + 'state.js');
const { DT, step, newSim, daySeed } = await import(src + 'sim.js');
const rng = await import(src + 'rng.js');

const args = process.argv.slice(2);
const slump = args[0] === '--slump';
if (slump) args.shift();
const seed = Number(args[0] ?? 101), every = Number(args[1] ?? 30), lage = args[2] ?? 'lugn';

hooks.incident = () => {}; hooks.dayEnd = () => {};
export const LUGN = { strategy: 'smart', incLevel: 'av', mistakes: 'av', maint: 'av', chiefStrat: false };
// spelets vanliga dygn (steg 4) och ett kaosdygn med sällsynta incidenter
export const NORMAL = { strategy: 'smart', incLevel: 'normal', mistakes: 'lite', maint: 'natt', chiefStrat: true };
export const KAOS = { ...NORMAL, incLevel: 'kaos' };
const LAGEN = { lugn: LUGN, normal: NORMAL, kaos: KAOS };

const f6 = x => (typeof x === 'number' ? x.toFixed(6) : String(x));

if (slump) {
  // strömmarna seedas i newSim → resetDay → setSeed(daySeed()); här samma sak utan att köra något
  S.seed = seed >>> 0; S.day = 1;
  rng.setSeed(daySeed());
  console.log(`daySeed ${daySeed()}`);
  // spelets strömmar går inte att hämta utifrån, så talen räknas fram med samma algoritm som rng.js
  // (mulberry32, FNV-1a över namnet, splitmix32-finalisering)
  const hashName = name => { let h = 0x811c9dc5; for (let i = 0; i < name.length; i++) h = Math.imul(h ^ name.charCodeAt(i), 0x01000193); return h >>> 0; };
  const seedOf = name => {
    let z = (((Math.imul(S.seed >>> 0, 1000003) + S.day) >>> 0 || 1) ^ hashName(name)) >>> 0;
    z = Math.imul(z ^ (z >>> 16), 0x85ebca6b); z = Math.imul(z ^ (z >>> 13), 0xc2b2ae35);
    return (z ^ (z >>> 16)) >>> 0;
  };
  for (const name of ['anställda', 'besökare', 'slitage', 'gestalt', 'inkallade', 'tåg']) {
    let s = seedOf(name) | 0;
    const tal = [];
    for (let i = 0; i < 5; i++) {
      s = (s + 0x6D2B79F5) | 0;
      let t = s;
      t = Math.imul(t ^ (t >>> 15), t | 1);
      t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
      tal.push((((t ^ (t >>> 14)) >>> 0) / 4294967296).toFixed(12));
    }
    console.log(`${name} ${tal.join(' ')}`);
  }
  process.exit(0);
}

if (!LAGEN[lage]) { console.error(`okänt läge: ${lage} (lugn, normal, kaos)`); process.exit(2); }
// DAGAR=3: tre dygn med det mjuka dygnsskiftet (spelets roll: 'mjuk')
const dagar = process.env.DAGAR ? Number(process.env.DAGAR) : 0;
newSim(seed, { ...LAGEN[lage], strategy: args[3] ?? 'smart', ...(dagar ? { roll: 'mjuk' } : {}) });
let n = 0;
const rad = () => {
  const hissar = S.elevators.map(e => `${e.name} ${f6(e.pos)} ${f6(e.v)} ${e.state} ${f6(e.door)} ${e.passengers.length}`).join(' | ');
  const folk = S.people.map(p => `${p.id}:${p.state}:${p.floor}:${p.dest}:${p.assigned ?? '-'}`).join(' ');
  console.log(`${n} h=${f6(hour())} p=${S.people.length} # ${hissar} # ${folk}`);
};
// BUSS=10.5: spelaren skickar Stadsturen klockan 10.30 (act('bus'))
const buss = process.env.BUSS ? Number(process.env.BUSS) : null;
const { spawnBus } = await import(src + 'tour.js');
let bussSkickad = false;
// VISNING=10.2: spelaren beställer en rundvisning klockan 10.12 (VISNU=1: direkt)
const visn = process.env.VISNING ? Number(process.env.VISNING) : null;
const { orderVisning } = await import(src + 'visning.js');
let visnBest = false;
rad();
while (!S.summaryShown && !(dagar && S.day > dagar)) {
  if (buss !== null && !bussSkickad && hour() >= buss) { bussSkickad = true; spawnBus(); }
  if (visn !== null && !visnBest && hour() >= visn) { visnBest = true; orderVisning(!!process.env.VISNU); }
  step(DT); n++;
  if (n % every === 0) rad();
}
rad();
