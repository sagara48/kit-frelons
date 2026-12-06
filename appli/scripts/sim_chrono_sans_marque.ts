/**
 * Chrono sans marque : la station peut-elle trouver la distance d'un nid sans reconnaître les frelons un par un ?
 * (docs/IDEES_STATION.md, idée 1)   npx tsx scripts/sim_chrono_sans_marque.ts [nombre de journées]
 * La barre reste sur un couloir de vol. Pour chaque départ et chaque arrivée qu'elle suit, elle a l'heure à l'appât et
 * la vitesse du vol. On ne sait pas quel retour va avec quel départ : on les essaie tous. Chaque couple (départ, retour
 * plus tard) donne une distance, d = (durée − séjour au nid) / (1/vAller + 1/vRetour). Les vrais couples donnent tous
 * la distance du nid, quels que soient le frelon et sa vitesse ; les faux s'éparpillent. À la bonne distance, presque
 * chaque départ trouve donc un retour qui lui va ; ailleurs, seulement par hasard, et ce hasard se mesure sur les mêmes
 * vols en décalant les retours de plusieurs minutes. Si l'accord ne dépasse pas nettement le hasard, la station se tait.
 * Comparé au même calcul quand chaque frelon est reconnu (point de peinture, chrono caméra de ETUDE_STEREO.md).
 * Vitesses : radar harmonique (Lioy et al. 2021). Rythme des navettes, pauses, séjour au nid, part des vols suivis,
 * erreur sur la vitesse : HYPOTHÈSES (HYP), les mêmes que sim_station_plateau.ts et sim_stereo.ts.
 */
const HYP = {
  vAller: [4.06, 1.34], vRetour: [6.66, 2.31], auNidS: [50, 15], auNidFrelonS: 8, aAppatS: [40, 90],
  pauseS: [600, 1800],
  sejourSupposeS: 50,                        // le séjour au nid n'est pas mesuré sans tag : valeur supposée
  vu: 0.9,                                   // part des vols que la barre suit quand elle est sur le couloir
  erreurVitesse: 0.05,                       // écart entre la vitesse mesurée près de l'appât et la vitesse en route
  ...JSON.parse(process.env.HYP ?? '{}'),
};
let g = 777;
const alea = () => { g = (g + 0x6d2b79f5) >>> 0; let t = g; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const gauss = () => Math.sqrt(-2 * Math.log(alea() + 1e-12)) * Math.cos(2 * Math.PI * alea());
const borne = (x: number, a: number, b: number) => Math.min(b, Math.max(a, x));
const med = (v: number[]) => { const s = v.filter(Number.isFinite).sort((a, b) => a - b); return s.length ? s[Math.floor(s.length / 2)] : NaN; };
const centile = (v: number[], p: number) => { const s = v.filter(Number.isFinite).sort((a, b) => a - b); return s.length ? s[Math.min(s.length - 1, Math.floor(p * s.length))] : NaN; };

type Vol = { t: number; v: number; frelon: number; tour: number };
/** Les vols suivis pendant `dureeS` sur le couloir d'un nid à `distM` : départs (vitesse chargé) et arrivées (à vide). */
function observer(distM: number, frelons: number, dureeS: number, pause: number): { departs: Vol[]; arrivees: Vol[] } {
  const departs: Vol[] = [], arrivees: Vol[] = [];
  for (let h = 0; h < frelons; h++) {
    const vA = borne(HYP.vAller[0] + HYP.vAller[1] * gauss(), 1.8, 8), vR = borne(HYP.vRetour[0] + HYP.vRetour[1] * gauss(), 2.5, 12);
    const sejour = HYP.auNidS[0] + HYP.auNidFrelonS * gauss();
    let t = -900 * alea(), tour = 0;
    while (t < dureeS) {
      const mesure = (v: number) => v * (1 + HYP.erreurVitesse * gauss());
      if (t >= 0 && alea() < HYP.vu) arrivees.push({ t, v: mesure(vR), frelon: h, tour });
      t += HYP.aAppatS[0] + (HYP.aAppatS[1] - HYP.aAppatS[0]) * alea();
      tour++;
      if (t >= 0 && t < dureeS && alea() < HYP.vu) departs.push({ t, v: mesure(vA), frelon: h, tour });
      t += alea() < pause ? HYP.pauseS[0] + (HYP.pauseS[1] - HYP.pauseS[0]) * alea()
        : distM / (vA * (1 + 0.03 * gauss())) + distM / (vR * (1 + 0.03 * gauss())) + Math.max(15, sejour + HYP.auNidS[1] * gauss());
    }
  }
  return { departs, arrivees };
}
const distance = (d: Vol, a: Vol) => (a.t - d.t - HYP.sejourSupposeS) / (1 / d.v + 1 / a.v);

type Couple = { d: number; i: number; j: number };
const sigma = (x: number) => 22 + 0.07 * x;              // dispersion des vrais couples : séjour au nid, puis vitesses
const GRILLE: number[] = []; for (let x = 30; x <= 2500; x += 5) GRILLE.push(x);
function couplesDe(departs: Vol[], arrivees: Vol[]): Couple[] {
  const couples: Couple[] = [];
  departs.forEach((d, i) => arrivees.forEach((a, j) => {
    if (a.t <= d.t + 20 || a.t > d.t + 1800) return;
    const x = distance(d, a);
    if (x > 20 && x < 3000) couples.push({ d: x, i, j });
  }));
  return couples.sort((a, b) => a.d - b.d);
}
/** Pour chaque distance essayée : combien de départs y trouvent un retour qui leur va, et de retours un départ.
 *  Un départ ne compte qu'une fois, un retour aussi (son meilleur couple). */
function accords(couples: Couple[], nd: number, na: number): Float64Array {
  const notes = new Float64Array(GRILLE.length);
  GRILLE.forEach((x, g0) => {
    const s = sigma(x), pd = new Float64Array(nd), pa = new Float64Array(na);
    for (const c of couples) {
      if (c.d < x - 3 * s) continue;
      if (c.d > x + 3 * s) break;
      const k = Math.exp(-0.5 * ((c.d - x) / s) ** 2);
      if (k > pd[c.i]) pd[c.i] = k;
      if (k > pa[c.j]) pa[c.j] = k;
    }
    let note = 0; for (const v of pd) note += v; for (const v of pa) note += v;
    notes[g0] = note;
  });
  return notes;
}
/** Sans marque : tous les couples (départ, retour dans la demi-heure). À la bonne distance, presque chaque départ trouve
 *  un retour qui lui va ; à une mauvaise, seulement par hasard. La part du hasard se mesure sur les mêmes vols, en
 *  décalant les retours de plusieurs minutes (plus aucun couple n'est vrai) ; on garde la distance qui la dépasse le plus. */
function sansMarque(departs: Vol[], arrivees: Vol[], dureeS: number): number {
  if (departs.length < 2 || arrivees.length < 2) return NaN;
  const couples = couplesDe(departs, arrivees);
  if (couples.length < 3) return NaN;
  const vrai = accords(couples, departs.length, arrivees.length);
  const hasard = new Float64Array(GRILLE.length), DECALAGES = [0.23, 0.41, 0.59, 0.77];
  for (const part of DECALAGES) {
    const decales = arrivees.map((a) => ({ ...a, t: (a.t + part * dureeS) % dureeS }));
    const h = accords(couplesDe(departs, decales), departs.length, arrivees.length);
    for (let k = 0; k < h.length; k++) hasard[k] += h[k] / DECALAGES.length;
  }
  let meilleure = -Infinity, x0 = NaN;
  GRILLE.forEach((x, k) => { const note = vrai[k] - hasard[k]; if (note > meilleure) { meilleure = note; x0 = x; } });
  // il faut que l'accord dépasse nettement le hasard : sinon la station ne dit rien
  if (meilleure < SEUIL * Math.sqrt(departs.length + arrivees.length)) return NaN;
  const s0 = sigma(x0);
  return med(couples.filter((c) => Math.abs(c.d - x0) <= 1.5 * s0).map((c) => c.d));
}
const SEUIL = Number(process.env.SEUIL ?? 1);            // en écarts-types du hasard, à peu près
/** Avec marques : chaque frelon est reconnu, le retour qui suit son départ est le sien. */
function avecMarques(departs: Vol[], arrivees: Vol[]): number {
  const ds: number[] = [];
  for (const d of departs) { const a = arrivees.find((r) => r.frelon === d.frelon && r.tour === d.tour); if (a && a.t - d.t < 500) ds.push(distance(d, a)); }
  return med(ds);
}

const N = Number(process.argv[2] ?? 300);
console.log(`Chrono sans marque : ${N} essais par cas ; erreur sur la distance du nid, médiane (tenue 8 fois sur 10) ; « faux » = réponse à plus de 100 m du nid ; « muet » = pas de réponse`);
console.log(`Hypothèses : séjour au nid ${HYP.auNidS[0]} s ± ${HYP.auNidFrelonS} s d'un frelon à l'autre ± ${HYP.auNidS[1]} s d'un trajet à l'autre, supposé de ${HYP.sejourSupposeS} s ; ${Math.round(HYP.vu * 100)} % des vols suivis ; vitesse à ${Math.round(HYP.erreurVitesse * 100)} % près`);
const f = (x: number) => (Number.isFinite(x) ? x.toFixed(0) : '—');
for (const [nom, pause] of [['navette soutenue (une pause longue sur 7 trajets)', 0.15], ['frelons peu assidus (deux pauses longues sur 3 trajets)', 0.67]] as [string, number][]) {
  console.log(`\n${nom}`);
  console.log('nid à   frelons  durée    sans marque                                avec marques (peinture)');
  for (const distM of [200, 400, 800]) for (const frelons of [1, 3, 6]) for (const minutes of [20, 60, 120]) {
    if (distM !== 400 && (frelons !== 3 || minutes !== 60)) continue;
    const eS: number[] = [], eM: number[] = []; let perdus = 0, rienS = 0, rienM = 0;
    for (let i = 0; i < N; i++) {
      g = (777 + distM * 131 + frelons * 10007 + minutes * 331 + Math.round(pause * 100) * 7919 + i * 104729) >>> 0;
      const { departs, arrivees } = observer(distM, frelons, minutes * 60, pause);
      const s = sansMarque(departs, arrivees, minutes * 60), m = avecMarques(departs, arrivees);
      if (Number.isFinite(s)) { eS.push(Math.abs(s - distM)); if (Math.abs(s - distM) > 100) perdus++; } else rienS++;
      if (Number.isFinite(m)) eM.push(Math.abs(m - distM)); else rienM++;
    }
    const pc = (a: number, b: number) => String(b ? Math.round(100 * a / b) : 0).padStart(3);
    console.log(`${String(distM).padStart(4)} m  ${String(frelons).padStart(4)}    ${String(minutes).padStart(3)} min  ${f(med(eS)).padStart(3)} m (${f(centile(eS, 0.8)).padStart(4)} m), faux ${pc(perdus, eS.length)} % des réponses, muet ${pc(rienS, N)} %    ${f(med(eM)).padStart(3)} m (${f(centile(eM, 0.8)).padStart(3)} m), muet ${pc(rienM, N)} %`);
  }
}
