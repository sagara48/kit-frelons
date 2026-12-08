/**
 * Chrono sans marque : la station peut-elle trouver la distance d'un nid sans reconnaître les frelons un par un ?
 * (docs/ETUDE_CHRONO_SANS_MARQUE.md)   npx tsx scripts/sim_chrono_sans_marque.ts [nombre de journées]
 * Le calcul est celui de la station : src/calc/chronoSansMarque.ts. Ici, seulement les frelons simulés et les tableaux.
 * Comparé au même chrono quand chaque frelon est reconnu (point de peinture, chrono caméra de ETUDE_STEREO.md).
 * Frelons simulés : src/sim/navettes.ts (vitesses du radar harmonique, le reste en HYPOTHÈSES).
 * Deux mondes : la vitesse d'un frelon se répète d'un trajet à l'autre (à 3 % près), ou elle est retirée au sort à
 * chaque trajet. On ne sait pas lequel est le vrai : l'empreinte ne sert que dans le premier.
 */
import { distanceAppatSeul, distanceSansMarque } from '../src/calc/chronoSansMarque';
import { HYP_NAVETTES, observerNavettes, type Vol } from '../src/sim/navettes';

const HYP = { ...HYP_NAVETTES, sejourSupposeS: 50, ...JSON.parse(process.env.HYP ?? '{}') };   // séjour au nid supposé : non mesuré sans tag
const REGLAGES = JSON.parse(process.env.REGLAGES ?? '{}');
const med = (v: number[]) => { const s = v.filter(Number.isFinite).sort((a, b) => a - b); return s.length ? s[Math.floor(s.length / 2)] : NaN; };
const centile = (v: number[], p: number) => { const s = v.filter(Number.isFinite).sort((a, b) => a - b); return s.length ? s[Math.min(s.length - 1, Math.floor(p * s.length))] : NaN; };
const observer = (distM: number, frelons: number, dureeS: number, pause: number, repete: boolean) => observerNavettes(distM, frelons, dureeS, pause, repete, g, HYP);
let g = 777;

/** Avec marques : chaque frelon est reconnu, le retour qui suit son départ est le sien. Les trajets allongés par une
 *  pause sont écartés comme dans la méthode publiée : on garde ceux qui valent les plus courts, à 30 % près. */
function avecMarques(departs: Vol[], arrivees: Vol[]): number {
  const ds: number[] = [];
  for (const d of departs) {
    const a = arrivees.find((r) => r.frelon === d.frelon && r.tour === d.tour);
    if (a) ds.push((a.t - d.t - HYP.sejourSupposeS) / (1 / d.v + 1 / a.v));
  }
  ds.sort((x, y) => x - y);
  if (ds.length < 2) return NaN;
  return med(ds.filter((x) => x <= 1.3 * ds[Math.floor(0.1 * ds.length)] + 40));
}

const N = Number(process.argv[2] ?? 300), CAS = process.env.CAS ?? 'tout';
const f = (x: number) => (Number.isFinite(x) ? x.toFixed(0) : '—');
const pc = (a: number, b: number) => String(b ? Math.round(100 * a / b) : 0).padStart(3);
type Bilan = { e: number[]; faux: number; muet: number; sur: number; surFaux: number };
const bilan = (): Bilan => ({ e: [], faux: 0, muet: 0, sur: 0, surFaux: 0 });
const noter = (b: Bilan, x: number | null | undefined, vrai: number, sure = false, tol = 100) => {
  if (x == null || !Number.isFinite(x)) { b.muet++; return; }
  const e = Math.abs(x - vrai); b.e.push(e); if (e > tol) b.faux++;
  if (sure) { b.sur++; if (e > tol) b.surFaux++; }
};
const dire = (b: Bilan, n: number) => `${f(med(b.e)).padStart(3)} m (${f(centile(b.e, 0.8)).padStart(4)}), faux${pc(b.faux, b.e.length)} %, muet${pc(b.muet, n)} %`;

console.log(`Chrono sans marque : ${N} essais par cas ; erreur sur la distance du nid, médiane (tenue 8 fois sur 10) ; « faux » = réponse à plus de 100 m du nid ; « muet » = pas de réponse`);
console.log(`Hypothèses : séjour au nid ${HYP.auNidS[0]} s ± ${HYP.auNidFrelonS} s d'un frelon à l'autre ± ${HYP.auNidS[1]} s d'un trajet à l'autre, supposé de ${HYP.sejourSupposeS} s ; ${Math.round(HYP.vu * 100)} % des vols suivis ; vitesse à ${Math.round(HYP.erreurVitesse * 100)} % près`);
const RYTHMES: [string, number][] = [['navette soutenue (une pause longue sur 7 trajets)', 0.15], ['frelons peu assidus (deux pauses longues sur 3 trajets)', 0.67]];
const LIGNES: Record<string, [number, number, number][]> = {
  '0.15': [[400, 3, 20], [400, 3, 60], [400, 3, 120], [400, 1, 60], [400, 6, 60], [200, 3, 60], [800, 3, 60], [1500, 3, 120]],
  '0.67': [[400, 3, 60], [400, 3, 120], [400, 3, 360], [400, 1, 360], [400, 6, 120], [800, 3, 360]],
};
const graine = (distM: number, frelons: number, minutes: number, pause: number, i: number) => (777 + distM * 131 + frelons * 10007 + minutes * 331 + Math.round(pause * 100) * 7919 + i * 104729) >>> 0;
const sansE = (v: Vol[]) => v.map(({ t, v: vit }) => ({ t, v: vit }));
const R0 = { sejourS: HYP.sejourSupposeS, ...REGLAGES };

if (CAS === 'tout' || CAS === 'base') for (const [nom, pause] of RYTHMES) {
  console.log(`\n${nom} — la vitesse d'un frelon se répète d'un trajet à l'autre`);
  console.log('nid à   frelons  durée    sans marque                       dont « sûres »      empreinte si le 1er calcul se tait   avec marques (peinture)');
  for (const [distM, frelons, minutes] of LIGNES[String(pause)]) {
    const S = bilan(), E = bilan(), M = bilan();
    for (let i = 0; i < N; i++) {
      g = graine(distM, frelons, minutes, pause, i);
      const { departs, arrivees } = observer(distM, frelons, minutes * 60, pause, true);
      const s = distanceSansMarque(sansE(departs), sansE(arrivees), R0);
      const e = s ?? distanceSansMarque(departs, arrivees, { ...R0, empreinte: true });
      noter(S, s?.distM, distM, s?.sure); noter(E, e?.distM, distM, e?.sure); noter(M, avecMarques(departs, arrivees), distM);
    }
    console.log(`${String(distM).padStart(4)} m  ${String(frelons).padStart(4)}    ${String(minutes).padStart(3)} min  ${dire(S, N)}   ${pc(S.sur, N)} %, faux${pc(S.surFaux, S.sur)} %   ${dire(E, N)}   ${dire(M, N)}`);
  }
}
if (CAS === 'tout' || CAS === 'monde2') {
  console.log(`\nSi la vitesse d'un frelon ne se répète pas (retirée au sort à chaque trajet) — nid à 400 m, 3 frelons`);
  console.log('rythme                 durée    sans marque                       empreinte employée à tort            ressemblance mesurée (médiane ; monde où elle se répète : voir plus bas)');
  for (const [, pause] of RYTHMES) for (const minutes of pause < 0.5 ? [60, 120] : [120, 360]) {
    const S = bilan(), E = bilan(), res: number[] = [];
    for (let i = 0; i < N; i++) {
      g = graine(400, 3, minutes, pause, i) ^ 0x5bd1e995;
      const { departs, arrivees } = observer(400, 3, minutes * 60, pause, false);
      const s = distanceSansMarque(departs, arrivees, R0);
      const e = s ?? distanceSansMarque(departs, arrivees, { ...R0, empreinte: true });
      noter(S, s?.distM, 400); noter(E, e?.distM, 400); if (s?.ressemblance != null) res.push(s.ressemblance);
    }
    console.log(`${(pause < 0.5 ? 'navette soutenue' : 'frelons peu assidus').padEnd(21)}  ${String(minutes).padStart(3)} min  ${dire(S, N)}   ${dire(E, N)}   ${med(res).toFixed(2)}`);
  }
  const res: number[] = [];
  for (let i = 0; i < N; i++) {
    g = graine(400, 3, 120, 0.15, i) ^ 0x5bd1e995;
    const { departs, arrivees } = observer(400, 3, 7200, 0.15, true);
    const s = distanceSansMarque(departs, arrivees, R0); if (s?.ressemblance != null) res.push(s.ressemblance);
  }
  console.log(`Ressemblance mesurée quand la vitesse se répète (navette soutenue, 120 min) : médiane ${med(res).toFixed(2)}, 9 fois sur 10 au-dessus de ${centile(res, 0.1).toFixed(2)}`);
}
if (CAS === 'tout' || CAS === 'appat') {
  console.log(`\nCaméra d'appât seule (ni barre ni vitesse : 4,06 et 6,66 m/s supposés, tous les passages vus) — « faux » = à plus d'un tiers de la distance`);
  console.log('nid à   frelons  durée    distance');
  for (const [nom, pause] of RYTHMES) for (const [distM, frelons, minutes] of [[400, 3, 60], [400, 3, 180], [400, 6, 180], [800, 3, 180]] as [number, number, number][]) {
    const S = bilan();
    for (let i = 0; i < N; i++) {
      g = graine(distM, frelons, minutes, pause, i) ^ 0x1b873593;
      const vu0 = HYP.vu; HYP.vu = 1;
      const { departs, arrivees } = observer(distM, frelons, minutes * 60, pause, true);
      HYP.vu = vu0;
      const s = distanceAppatSeul(departs.map((d) => d.t), arrivees.map((a) => a.t), HYP.vAller[0], HYP.vRetour[0], R0);
      noter(S, s?.distM, distM, false, distM / 3);
    }
    console.log(`${String(distM).padStart(4)} m  ${String(frelons).padStart(4)}    ${String(minutes).padStart(3)} min  ${dire(S, N)}   ${pause < 0.5 ? 'navette soutenue' : 'peu assidus'}`);
  }
}
