/**
 * Plateau tournant de la station de rucher : combien de temps pour trouver et mesurer chaque nid ?
 * (docs/DOSSIER_STATION_RUCHER.md)   npx tsx scripts/sim_station_plateau.ts [nombre de journées]
 * Une journée de 10 h : 1 à 3 nids à 400 m dans des directions quelconques (40° d'écart au moins), 1 à 6 frelons par nid
 * qui font la navette entre le nid et l'appât du mât. La barre voit un vol dans son champ large (± 34°, suivi court,
 * cap à ± 7°) ou dans son champ long (± 9°, suivi long, cap à ± 2°).
 * Politique du plateau : un tour en six secteurs pour trouver les couloirs (directionsNids), puis la barre se centre
 * sur chaque couloir par tranches de 20 minutes, à tour de rôle, jusqu'à 20 vols suivis au long pour chacun ; elle se
 * recentre tous les 5 vols et refait un tour toutes les deux heures pour chercher d'autres nids.
 * Trois autres cas : pré-pointage par l'identité (la caméra d'appât reconnaît le frelon marqué pendant qu'il se sert, la
 * barre se tourne avant son départ), pointage à la volée (une caméra de veille au sommet du mât donne le cap de chaque
 * départ, le plateau s'y tourne aussitôt), et barre fixe pointée à la main vers le premier nid (± 10°).
 * Vitesses : radar harmonique (Lioy et al. 2021). Rythme des navettes, pauses, dispersions : HYPOTHÈSES (HYP).
 */
import { directionNid, directionsNids } from '../src/calc/stereo';

const HYP = {
  distM: 400, vAller: [4.06, 1.34], vRetour: [6.66, 2.31], auNidS: [50, 15], aAppatS: [40, 90],
  pauseS: [600, 1800],                       // de temps en temps le frelon s'absente plus longtemps
  biaisSiteDeg: 3, biaisVolDeg: 6,
  champLargeDeg: 34, champLongDeg: 9, vu: 0.9, bruitLongDeg: 2, bruitCourtDeg: 7,
  balayageS: 600, trancheS: 1200, retourS: 7200, deplacementS: 5, volsParNid: 20, recentrage: 5, journeeS: 36000,
  accrochage: 0.75,                          // part des départs que le pointage à la volée réussit à suivre au long
  marques: 1, vuAppat: 0.95,                 // part des frelons marqués (peinture ou tag) ; part des visites où la marque est lue
  ...JSON.parse(process.env.HYP ?? '{}'),
};
const R = Math.PI / 180;
let g = 777;
const alea = () => { g = (g + 0x6d2b79f5) >>> 0; let t = g; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const gauss = () => Math.sqrt(-2 * Math.log(alea() + 1e-12)) * Math.cos(2 * Math.PI * alea());
const borne = (x: number, a: number, b: number) => Math.min(b, Math.max(a, x));
const ecart = (a: number, b: number) => Math.atan2(Math.sin((a - b) * R), Math.cos((a - b) * R)) / R;
const med = (v: number[]) => { const s = v.filter(Number.isFinite).sort((a, b) => a - b); return s.length ? s[Math.floor(s.length / 2)] : NaN; };

type Ev = { t: number; nid: number; frelon: number; cap: number; depart: boolean };
/** Les vols d'une journée : départs (cap vers le nid) et arrivées (cap déjà retourné vers le nid). */
function journee(K: number, parNid: number, pause: number): { nids: number[]; evs: Ev[] } {
  const nids: number[] = [];
  while (nids.length < K) { const c = 360 * alea(); if (nids.every((x) => Math.abs(ecart(x, c)) >= 40)) nids.push(c); }
  const evs: Ev[] = [];
  nids.forEach((cap, k) => {
    const site = HYP.biaisSiteDeg * gauss();
    for (let h = 0; h < parNid; h++) {
      const vA = borne(HYP.vAller[0] + HYP.vAller[1] * gauss(), 1.8, 8), vR = borne(HYP.vRetour[0] + HYP.vRetour[1] * gauss(), 2.5, 12);
      const vol = () => cap + site + HYP.biaisVolDeg * gauss();
      let t = 900 * alea();
      while (t < HYP.journeeS) {
        evs.push({ t, nid: k, frelon: 100 * k + h, cap: vol(), depart: false });                                    // arrivée à l'appât
        t += HYP.aAppatS[0] + (HYP.aAppatS[1] - HYP.aAppatS[0]) * alea();
        if (t >= HYP.journeeS) break;
        evs.push({ t, nid: k, frelon: 100 * k + h, cap: vol(), depart: true });                                     // départ vers le nid
        t += alea() < pause ? HYP.pauseS[0] + (HYP.pauseS[1] - HYP.pauseS[0]) * alea()
          : HYP.distM / vA + HYP.distM / vR + Math.max(15, HYP.auNidS[0] + HYP.auNidS[1] * gauss());
      }
    }
  });
  return { nids, evs: evs.sort((a, b) => a.t - b.t) };
}

type Vol = { capDeg: number; sigDeg: number; long: boolean; t: number; nid: number };
type Resultat = { trouve: number[]; mesure: number[]; erreur: number[] };
function voir(e: Ev, A: number, tBouge: number): Vol | null {
  if (e.t - tBouge < HYP.deplacementS || alea() > HYP.vu) return null;
  const d = Math.abs(ecart(e.cap, A));
  if (d <= HYP.champLongDeg) return { capDeg: e.cap + HYP.bruitLongDeg * gauss(), sigDeg: 3, long: true, t: e.t, nid: e.nid };
  if (d <= HYP.champLargeDeg) return { capDeg: e.cap + HYP.bruitCourtDeg * gauss(), sigDeg: 7, long: false, t: e.t, nid: e.nid };
  return null;
}

function plateau(nids: number[], evs: Ev[]): Resultat {
  const res: Resultat = { trouve: nids.map(() => NaN), mesure: nids.map(() => NaN), erreur: nids.map(() => NaN) };
  const vols: Vol[] = [], recherche: Vol[] = [], couloirs: { cap: number; complet: boolean }[] = [];
  let A = 0, tBouge = -1e9, phase = 'balayage' as 'balayage' | 'mesure', secteur = 0, tPhase = 0, decalage = 0, dernierTour = 0, courant = -1, depuis = 0;
  const aller = (cap: number, t: number) => { if (Math.abs(ecart(cap, A)) > 1) { A = ((cap % 360) + 360) % 360; tBouge = t; } };
  const groupe = () => vols.filter((v) => Math.abs(ecart(v.capDeg, A)) <= 18);
  const balayer = (t: number) => { phase = 'balayage'; secteur = 0; decalage = (decalage + 30) % 60; tPhase = t; aller(decalage, t); };
  /** Couloir suivant : d'abord ceux qui n'ont pas leurs 20 vols, à tour de rôle ; sinon un nouveau tour de recherche
   *  toutes les deux heures ; sinon on continue d'observer les couloirs connus. */
  const choisir = (t: number) => {
    const n = couloirs.length, reste = couloirs.some((c) => !c.complet);
    if (!n || (!reste && t - dernierTour >= HYP.retourS)) return balayer(t);
    for (let k = 1; k <= n; k++) { const i = (courant + k) % n; if (!reste || !couloirs[i].complet) { courant = i; break; } }
    phase = 'mesure'; tPhase = t; depuis = vols.length; aller(couloirs[courant].cap, t);
  };
  const finDuTour = (t: number) => {
    for (const d of directionsNids(recherche, 18, 4, 0).nids) {      // vols des tours de recherche seulement : même temps passé par secteur
      if (couloirs.every((c) => Math.abs(ecart(c.cap, d.capDeg)) > 20)) couloirs.push({ cap: d.capDeg, complet: false });
      nids.forEach((b, k) => { if (!Number.isFinite(res.trouve[k]) && Math.abs(ecart(d.capDeg, b)) <= 15) res.trouve[k] = t; });
    }
    dernierTour = t; choisir(t);
  };
  const avancer = (t: number) => {
    for (;;) {
      if (phase === 'balayage') {
        const fin = tPhase + HYP.balayageS / 2, vus = vols.filter((v) => v.t >= tPhase && v.t < fin).length;
        const finS = vus === 0 ? fin : tPhase + 1.5 * HYP.balayageS;                   // secteur vide : 5 min ; secteur vivant : 15 min
        if (t < finS) return;
        if (++secteur >= 6) finDuTour(finS); else { tPhase = finS; aller(decalage + 60 * secteur, finS); }
      } else {
        const fin = tPhase + HYP.trancheS;
        if (t < fin) return;
        if (fin - dernierTour >= HYP.retourS && couloirs.length < 3) balayer(fin); else choisir(fin);   // chercher d'autres nids de temps en temps
      }
    }
  };
  for (const e of evs) {
    avancer(e.t);
    const v = voir(e, A, tBouge);
    if (!v) continue;
    vols.push(v);
    if (phase !== 'mesure') { recherche.push(v); continue; }
    const c = couloirs[courant], gr = groupe(), longs = gr.filter((x) => x.long);
    if ((vols.length - depuis) % HYP.recentrage === 0 && gr.length >= 4) { c.cap = directionNid(gr)!.capDeg; aller(c.cap, e.t); }
    if (!c.complet && longs.length >= HYP.volsParNid) {
      const d = directionNid(longs)!;
      c.complet = true; c.cap = d.capDeg;
      nids.forEach((b, k) => { if (!Number.isFinite(res.mesure[k]) && Math.abs(ecart(d.capDeg, b)) <= 15) { res.mesure[k] = e.t; res.erreur[k] = Math.abs(ecart(d.capDeg, b)); if (!Number.isFinite(res.trouve[k])) res.trouve[k] = e.t; } });
      choisir(e.t);
    }
  }
  return res;
}
/** Pré-pointage par l'identité : la caméra d'appât lit la marque du frelon qui se sert (ou le récepteur reconnaît son
 *  tag). Pendant le repas la barre se tourne vers le couloir déjà connu de ce frelon ; s'il n'en a pas, vers un couloir
 *  connu d'un autre frelon, puis vers un secteur pas encore essayé pour lui (six secteurs de 60°). Quand plusieurs
 *  frelons se servent, priorité au plus ancien dont le couloir n'a pas ses 20 vols. Aucun matériel de plus, et le
 *  plateau a tout le repas pour tourner. Entre deux repas : si tous les frelons sont marqués la barre attend sur le
 *  dernier couloir (elle y voit les retours) ; sinon elle sert les frelons sans marque, un secteur de recherche de
 *  5 minutes puis 20 minutes sur un de leurs couloirs, à tour de rôle. */
function marque(nids: number[], evs: Ev[]): Resultat {
  const res: Resultat = { trouve: nids.map(() => NaN), mesure: nids.map(() => NaN), erreur: nids.map(() => NaN) }, vols: Vol[] = [];
  const fiches = new Map<number, { vols: Vol[]; essais: number[]; marque: boolean }>(), presents: { f: number; t: number }[] = [];
  const fiche = (f: number) => { if (!fiches.has(f)) fiches.set(f, { vols: [], essais: [], marque: alea() < HYP.marques }); return fiches.get(f)!; };
  const anonymes: Vol[] = [];
  let A = 0, tBouge = -1e9, cible = -1, finRepos = 0, secteur = -1, iAnon = -1, butRepos = 0, alterne = false;
  const capDe = (f: number) => { const v = fiche(f).vols; return v.length ? (directionNid(v)?.capDeg ?? v[0].capDeg) : null; };
  const complet = (c: number) => vols.filter((x) => x.long && Math.abs(ecart(x.capDeg, c)) <= 18).length >= HYP.volsParNid;
  const repos = (t: number) => {
    while (t >= finRepos) {
      const cs = directionsNids(anonymes, 18, 4, 0).nids.map((d) => d.capDeg).filter((c) => !complet(c));
      alterne = !alterne;
      if (cs.length && alterne) { iAnon = (iAnon + 1) % cs.length; butRepos = cs[iAnon]; finRepos += HYP.trancheS; }
      else { secteur = (secteur + 1) % 6; butRepos = 60 * secteur; finRepos += HYP.balayageS / 2; }
    }
    if (Math.abs(ecart(butRepos, A)) > 1) { A = butRepos; tBouge = t; }
  };
  const viser = (t: number) => {
    if (!presents.length) { cible = -1; if (HYP.marques < 1) repos(t); return; }
    const h = (presents.find((p) => { const c = capDe(p.f); return c == null || !complet(c); }) ?? presents[0]).f, c = capDe(h);
    let but = c;
    if (but == null) {
      const e = fiche(h).essais, connus: number[] = [];
      for (const [, x] of fiches) if (x.vols.length) { const k = directionNid(x.vols)?.capDeg ?? x.vols[0].capDeg; if (connus.every((y) => Math.abs(ecart(y, k)) > 20)) connus.push(k); }
      const cands = [...connus, 0, 60, 120, 180, 240, 300];
      let libres = cands.filter((x) => e.every((y) => Math.abs(ecart(x, y)) > 30));
      if (!libres.length) { e.length = 0; libres = cands; }
      but = libres[0];
    }
    cible = h;
    if (Math.abs(ecart(but, A)) > 1) { A = ((but % 360) + 360) % 360; tBouge = t; }
  };
  for (const e of evs) {
    const fi = fiche(e.frelon), v = voir(e, A, tBouge);
    if (v) { vols.push(v); (fi.marque ? fi.vols : anonymes).push(v); }
    else if (e.depart && cible === e.frelon && !fi.vols.length) fi.essais.push(A);        // secteur essayé pour rien
    if (e.depart) { const i = presents.findIndex((p) => p.f === e.frelon); if (i >= 0) presents.splice(i, 1); }
    else if (fi.marque && alea() < HYP.vuAppat) presents.push({ f: e.frelon, t: e.t });
    viser(e.t);
    if (!v) continue;
    const k = v.nid, duNid = vols.filter((x) => x.nid === k), longs = duNid.filter((x) => x.long);
    if (!Number.isFinite(res.trouve[k]) && (longs.length >= 1 || duNid.length >= 4)) res.trouve[k] = e.t;
    if (!Number.isFinite(res.mesure[k]) && longs.length >= HYP.volsParNid) { res.mesure[k] = e.t; res.erreur[k] = Math.abs(ecart(directionNid(longs)!.capDeg, nids[k])); }
  }
  return res;
}
/** Pointage à la volée : une caméra de veille au sommet du mât (grand angle, vers le ciel) voit partir chaque frelon
 *  et donne son cap grossier ; le plateau s'y tourne en une seconde et la barre suit le vol. Un départ est pris s'il
 *  n'y a pas déjà un vol en cours de suivi (25 s) et si l'accrochage réussit (HYP.accrochage). Entre deux départs la
 *  barre reste où elle est : les arrivées ne sont vues que si elles tombent dans son champ. */
function volee(nids: number[], evs: Ev[]): Resultat {
  const res: Resultat = { trouve: nids.map(() => NaN), mesure: nids.map(() => NaN), erreur: nids.map(() => NaN) }, vols: Vol[] = [];
  let A = 0, occupe = -1;
  for (const e of evs) {
    let v: Vol | null = null;
    if (e.depart && e.t >= occupe && alea() < HYP.accrochage) {
      A = e.cap; occupe = e.t + 25;
      v = { capDeg: e.cap + HYP.bruitLongDeg * gauss(), sigDeg: 3, long: true, t: e.t, nid: e.nid };
    } else v = voir(e, A, -1e9);
    if (!v) continue;
    vols.push(v);
    const k = v.nid, longs = vols.filter((x) => x.long && x.nid === k);
    if (v.long && !Number.isFinite(res.trouve[k])) res.trouve[k] = e.t;
    if (!Number.isFinite(res.mesure[k]) && longs.length >= HYP.volsParNid) { res.mesure[k] = e.t; res.erreur[k] = Math.abs(ecart(directionNid(longs)!.capDeg, nids[k])); }
  }
  return res;
}
/** Barre fixe pointée à la main vers le premier nid, à ± 10° : pas de plateau. */
function fixe(nids: number[], evs: Ev[]): Resultat {
  const A = nids[0] + 10 * gauss(), res: Resultat = { trouve: nids.map(() => NaN), mesure: nids.map(() => NaN), erreur: nids.map(() => NaN) }, vols: Vol[] = [];
  for (const e of evs) {
    const v = voir(e, A, -1e9);
    if (!v) continue;
    vols.push(v);
    const k = v.nid, longs = vols.filter((x) => x.long && x.nid === k);
    if (!Number.isFinite(res.trouve[k]) && vols.filter((x) => x.nid === k).length >= 4) res.trouve[k] = e.t;
    if (!Number.isFinite(res.mesure[k]) && longs.length >= HYP.volsParNid) { res.mesure[k] = e.t; res.erreur[k] = Math.abs(ecart(directionNid(longs)!.capDeg, nids[k])); }
  }
  return res;
}

const N = Number(process.argv[2] ?? 300), h = (s: number) => (Number.isFinite(s) ? (s / 3600).toFixed(1) + ' h' : '—');
console.log(`--- ${N} journées de 10 h par cas ; nids à ${HYP.distM} m ; part des journées où tous les nids sont trouvés, puis mesurés (${HYP.volsParNid} vols suivis au long chacun), et heure médiane ---`);
for (const [nom, pause] of [['navette soutenue (une pause longue sur 7 trajets)', 0.15], ['frelons peu assidus (deux pauses longues sur 3 trajets)', 0.67]] as [string, number][]) {
  console.log(`\n${nom}`);
  for (const K of [1, 2, 3]) for (const parNid of [1, 3, 6]) {
    // un tirage par journée et par politique : ajouter une politique ne change pas les résultats des autres
    const cas = 777 + K * 1000 + parNid * 10 + Math.round(pause * 100), tirage = (i: number, p: number) => { g = (cas * 2654435761 + i * 7919 + p * 104729) >>> 0; };
    const P: Resultat[] = [], V: Resultat[] = [], F: Resultat[] = [], M: Resultat[] = []; let visites = 0;
    for (let i = 0; i < N; i++) {
      tirage(i, 0); const j = journee(K, parNid, pause); visites += j.evs.length / 2 / (K * parNid) / 10;
      tirage(i, 1); P.push(plateau(j.nids, j.evs)); tirage(i, 2); V.push(volee(j.nids, j.evs)); tirage(i, 3); F.push(fixe(j.nids, j.evs)); tirage(i, 4); M.push(marque(j.nids, j.evs));
    }
    const tous = (r: Resultat[], c: 'trouve' | 'mesure') => r.map((x) => (x[c].every(Number.isFinite) ? Math.max(...x[c]) : NaN));
    const part = (v: number[]) => Math.round((100 * v.filter(Number.isFinite).length) / v.length);
    const ligne = (nom: string, r: Resultat[]) => `${nom} : trouvés ${part(tous(r, 'trouve'))} % (${h(med(tous(r, 'trouve')))}), mesurés ${part(tous(r, 'mesure'))} % (${h(med(tous(r, 'mesure')))}), direction à ${med(r.flatMap((x) => x.erreur)).toFixed(1)}°`;
    console.log(`${K} nid${K > 1 ? 's' : ' '}, ${parNid} frelon${parNid > 1 ? 's' : ' '} par nid (${(visites / N).toFixed(1)} visites/h chacun)\n   ${ligne('frelons marqués', M)}\n   ${ligne('à la volée', V)}\n   ${ligne('tours et stations', P)}\n   ${ligne('barre fixe', F)}`);
  }
}
console.log('\nhypothèses : ' + JSON.stringify(HYP));
