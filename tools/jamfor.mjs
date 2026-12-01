// Jämför två spår (tools/spar.mjs och C-versionens spår) och visar första raden där de skiljer sig:
// klockan, vilka hissar som skiljer och vilka personer som skiljer, fält för fält.
//
//   node tools/jamfor.mjs [--klocka] build-host/spar-js.txt build-host/spar-c.txt
import { readFileSync } from 'node:fs';

// --klocka jämför bara stegnumret och klockan (det första som porterades)
const args = process.argv.slice(2);
const klocka = args[0] === '--klocka';
if (klocka) args.shift();
const [a, b] = args.map(f => readFileSync(f, 'utf8').trimEnd().split('\n')
  .map(r => (klocka ? r.split(' p=')[0] : r)));
if (!a || !b) { console.error('användning: node tools/jamfor.mjs <spår A> <spår B>'); process.exit(2); }

/** en rad → { huvud, hissar: Map(namn → fält), folk: Map(id → fält) } */
function tolka(rad) {
  const [huvud, hissar = '', folk = ''] = rad.split(' # ');
  const H = new Map(hissar.split(' | ').filter(Boolean).map(s => { const f = s.split(' '); return [f[0], f.slice(1)]; }));
  const P = new Map(folk.split(' ').filter(Boolean).map(s => { const f = s.split(':'); return [f[0], f.slice(1)]; }));
  return { huvud, H, P };
}
const HF = ['pos', 'v', 'läge', 'dörr', 'passagerare'], PF = ['läge', 'våning', 'mål', 'hiss'];

const n = Math.min(a.length, b.length);
for (let i = 0; i < n; i++) {
  if (a[i] === b[i]) continue;
  const A = tolka(a[i]), B = tolka(b[i]);
  console.log(`Första skillnaden på rad ${i + 1}:`);
  console.log(`  A: ${A.huvud}`);
  console.log(`  B: ${B.huvud}`);
  for (const [namn, fa] of A.H) {
    const fb = B.H.get(namn);
    if (!fb) { console.log(`  hiss ${namn} saknas i B`); continue; }
    const d = HF.filter((_, k) => fa[k] !== fb[k]).map(f => `${f} ${fa[HF.indexOf(f)]} ≠ ${fb[HF.indexOf(f)]}`);
    if (d.length) console.log(`  hiss ${namn}: ${d.join(', ')}`);
  }
  let visade = 0;
  for (const id of new Set([...A.P.keys(), ...B.P.keys()])) {
    const fa = A.P.get(id), fb = B.P.get(id);
    let text = '';
    if (!fa) text = `bara i B (${fb.join(':')})`;
    else if (!fb) text = `bara i A (${fa.join(':')})`;
    else {
      const d = PF.filter((_, k) => fa[k] !== fb[k]).map(f => `${f} ${fa[PF.indexOf(f)]} ≠ ${fb[PF.indexOf(f)]}`);
      if (d.length) text = d.join(', ');
    }
    if (text && visade++ < 12) console.log(`  person ${id}: ${text}`);
  }
  if (visade > 12) console.log(`  … och ${visade - 12} personer till`);
  process.exit(1);
}
if (a.length !== b.length) { console.log(`Lika i ${n} rader, men A har ${a.length} och B ${b.length}.`); process.exit(1); }
console.log(`Spåren är lika (${n} rader).`);
