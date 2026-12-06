/**
 * La porte de vitesse quand plusieurs frelons volent en même temps (docs/BALISE_APPAT.md, § 13).
 *   npx tsx scripts/sim_porte_trafic.ts [sessions]
 *
 * La porte ne lit pas les marques : elle date des passages. La balise, elle, sait quel frelon marqué quitte le pot et à
 * quel instant, et elle voit aussi partir les frelons sans marque. sim_balise.ts suppose que chaque passage est rendu
 * au bon frelon. Ici on ne le suppose plus : des frelons sans marque empruntent la même ligne de vol, des insectes
 * passent, et l'on compare trois façons de retrouver la vitesse d'un frelon marqué.
 *  - « premier passage » : le premier passage qui suit chaque départ, sans précaution ;
 *  - « départs isolés » : seuls comptent les départs sans autre départ à moins de 20 s, avec un seul passage possible ;
 *  - « délais empilés » : tous les délais entre les départs de ce frelon et tous les passages. Les vrais s'empilent au
 *    même endroit, parce que la vitesse d'un frelon change peu d'un vol à l'autre ; les faux s'étalent. On prend le sommet.
 * Rien ici ne vient de mesures : mêmes vitesses que sim_balise.ts, trafic donné en départs par heure sur la ligne.
 */
const HYP = {
  vAller: [4.06, 1.34],        // vitesse d'aller, m/s (radar harmonique) : moyenne, écart d'un frelon à l'autre
  vitesseTrajet: 0.05,         // variation de la vitesse d'un même frelon d'un vol à l'autre
  longueurM: 45,               // du dernier point où l'œil de la balise situe le frelon (≈ 5 m) à la porte (50 m)
  pVu: 0.94,                   // part des passages que la porte date (0,94 pour un œil, 0,6 pour un téléphone : sim_balise.ts)
  sigT: 0.15,                  // erreur sur un délai, s (les deux horloges, l'instant du passage au zénith)
  marques: 3, vols: 10,        // frelons marqués, départs de chacun pendant la séance
  cycleS: 270,                 // un aller-retour et un repas : nid à 400 m
  fauxParHeure: 20,            // autres insectes datés par la porte dans le sens du départ
  isoleS: 20,                  // « départ isolé » : aucun autre départ à moins de tant de secondes
  ...JSON.parse(process.env.HYP ?? '{}'),
};
let g = 20261206;
const alea = () => { g = (g + 0x6d2b79f5) >>> 0; let t = g; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const gauss = () => Math.sqrt(-2 * Math.log(alea() + 1e-12)) * Math.cos(2 * Math.PI * alea());
const borne = (x: number, a: number, b: number) => Math.min(b, Math.max(a, x));
const med = (v: number[]) => { const s = [...v].sort((a, b) => a - b); return s.length ? s[Math.floor(s.length / 2)] : NaN; };
const pct = (v: number[], p: number) => { const s = [...v].sort((a, b) => a - b); return s.length ? s[Math.min(s.length - 1, Math.floor(s.length * p))] : NaN; };
const vitesse = () => borne(HYP.vAller[0] + HYP.vAller[1] * gauss(), 1.8, 8);
const L = HYP.longueurM, FEN: [number, number] = [L / 8 - 0.5, L / 1.8 + 0.5];   // délais possibles, des plus rapides aux plus lents

type Depart = { t: number; qui: number };   // qui : numéro du frelon marqué, -1 sans marque
function seance(parHeure: number) {
  const duree = HYP.vols * HYP.cycleS, deps: Depart[] = [], pass: number[] = [], vrai: number[] = [];
  const passe = (t: number, v: number) => { if (alea() < HYP.pVu) pass.push(t + L / v + HYP.sigT * gauss()); };
  for (let i = 0; i < HYP.marques; i++) {
    const v = vitesse(); vrai.push(v);
    for (let k = 0, t = HYP.cycleS * alea(); k < HYP.vols; k++, t += HYP.cycleS * (1 + 0.2 * gauss())) { deps.push({ t, qui: i }); passe(t, v * (1 + HYP.vitesseTrajet * gauss())); }
  }
  const tire = (parH: number, f: (t: number) => void) => { for (let t = -30 - (3600 / parH) * Math.log(alea() + 1e-12); t < duree + 60; t -= (3600 / parH) * Math.log(alea() + 1e-12)) f(t); };
  if (parHeure > 0) tire(parHeure, (t) => { deps.push({ t, qui: -1 }); passe(t, vitesse() * (1 + HYP.vitesseTrajet * gauss())); });
  if (HYP.fauxParHeure > 0) tire(HYP.fauxParHeure, (t) => pass.push(t));
  pass.sort((a, b) => a - b); deps.sort((a, b) => a.t - b.t);
  return { deps, pass, vrai };
}
/** Les passages dont le délai après le départ t est possible. */
const possibles = (pass: number[], t: number) => pass.filter((p) => p - t >= FEN[0] && p - t <= FEN[1]).map((p) => p - t);

const N = Number(process.argv[2] ?? 2000);
console.log(`${N} séances ; ${HYP.marques} frelons marqués, ${HYP.vols} départs chacun ; la porte date ${Math.round(100 * HYP.pVu)} % des passages ; ${HYP.fauxParHeure} autres insectes par heure`);
console.log('frelons sans marque | départs    | premier passage            | départs isolés             | délais empilés');
console.log('sur la même ligne   | isolés     | erreur (8 sur 10)  > 15 %  | erreur (8 sur 10)  > 15 %  | erreur (8 sur 10)  > 15 %');
for (const parHeure of [0, 30, 120, 300, 600, 1200]) {
  const e: number[][] = [[], [], []], rien = [0, 0, 0];
  let isoles = 0, tous = 0;
  for (let s = 0; s < N; s++) {
    const { deps, pass, vrai } = seance(parHeure);
    for (let i = 0; i < HYP.marques; i++) {
      const miens = deps.filter((d) => d.qui === i), d1: number[] = [], d2: number[] = [], d3: number[] = [];
      for (const d of miens) {
        const c = possibles(pass, d.t);
        if (c.length) d1.push(c[0]);
        const seul = !deps.some((x) => x !== d && Math.abs(x.t - d.t) < HYP.isoleS);
        tous++; if (seul) isoles++;
        if (seul && c.length === 1) d2.push(c[0]);
        d3.push(...c);
      }
      // délais empilés : le délai autour duquel il s'en trouve le plus (à 7 % près), puis la médiane de ceux-là
      let tau = NaN, mieux = 0;
      for (let x = FEN[0]; x <= FEN[1]; x += 0.05) {
        let n = 0; for (const q of d3) n += Math.exp(-0.5 * ((q - x) / (0.07 * x)) ** 2);
        if (n / x > mieux) { mieux = n / x; tau = x; }
      }
      const autour = d3.filter((q) => Math.abs(q - tau) < 0.12 * tau);
      const v = [d1.length >= 3 ? L / med(d1) : NaN, d2.length >= 2 ? L / med(d2) : NaN, autour.length >= 3 ? L / med(autour) : NaN];
      v.forEach((x, k) => { if (Number.isFinite(x)) e[k].push(Math.abs(x / vrai[i] - 1)); else rien[k]++; });
    }
  }
  const col = (k: number) => `${(100 * med(e[k])).toFixed(0).padStart(3)} % (${(100 * pct(e[k], 0.8)).toFixed(0).padStart(3)} %)   ${(100 * e[k].filter((x) => x > 0.15).length / Math.max(1, e[k].length)).toFixed(0).padStart(3)} %${rien[k] ? ` [${(100 * rien[k] / (N * HYP.marques)).toFixed(0)} % sans mesure]` : ''}`.padEnd(27);
  console.log(`${String(parHeure).padStart(5)} par heure     | ${(100 * isoles / tous).toFixed(0).padStart(3)} %      | ${col(0)}| ${col(1)}| ${col(2)}`);
}
console.log('\nerreur : écart médian entre la vitesse retrouvée et la vitesse vraie du frelon marqué ; > 15 % : part des frelons mal mesurés');
console.log('hypothèses : ' + JSON.stringify(HYP));
