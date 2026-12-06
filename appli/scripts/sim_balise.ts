/**
 * Simulation de la balise d'appât (docs/STATION_LEGERE.md) : un pot à mèche, une caméra dessus pour le chrono, et
 * UN œil grand angle tourné vers le ciel pour la direction. Pas de stéréo, pas de plateau.
 *   npx tsx scripts/sim_balise.ts [nombre de sites] [distance du nid en m]
 *
 * Même modèle de vol et mêmes hypothèses que sim_stereo.ts (vitesses du radar harmonique, boucle d'orientation,
 * écart d'un vol à l'autre, zigzag), pour que les chiffres se comparent à ceux de ETUDE_STEREO.md.
 *
 * Ce qu'un œil seul peut et ne peut pas faire :
 *  - il ne connaît pas la distance de ce qu'il voit, donc pas la vitesse : la distance du nid reste celle du chrono
 *    avec une vitesse supposée (comme à la main) ;
 *  - il note l'azimut du point où il perd le frelon. Ce n'est le cap du vol que si le frelon est parti de l'appât :
 *    la boucle d'orientation le décale de 1 à 2,5 m, ce qui fausse l'azimut d'autant plus que l'œil porte moins loin ;
 *  - tant que le frelon est près (tache d'au moins `tacheMinPx` points), la taille de la tache donne sa distance à
 *    `tailleRel` près : l'œil connaît donc le point de sortie de la boucle et peut corriger l'azimut final.
 * HYP='{"ventBoucleM":1}' déplace toutes les boucles d'un site du même côté (frelons qui décollent face au vent) :
 * c'est le cas qui fait le plus de tort à un œil seul.
 */
import { angleParPoint, contraste, directionNid, portee, versAnneau, versLigne, SURFACE_FRELON, type DirectionNid, type Optique, type V3 } from '../src/calc/stereo';
import { estFuse } from '../src/calc/estim';
import { KY, distM, kxOf } from '../src/calc/geo';

const R = Math.PI / 180;
const HYP = {
  // vitesses mesurées au radar harmonique (moyenne, écart-type, m/s) : frelon chargé vers le nid, frelon vers le rucher
  vAller: [4.06, 1.34], vRetour: [6.66, 2.31],
  // comportement supposé (mêmes valeurs que sim_stereo.ts)
  biaisSiteDeg: 3, biaisVolDeg: 6, zigzagDeg: 10, zigzagS: 1.5, hauteur: [4, 12],
  auNidS: 50, auNidTrajetS: 15, auNidIndividuS: 8, vitesseTrajet: 0.05, vitesseRoute: 0.05,
  ventBoucleM: 0,       // déplacement commun à toutes les boucles d'orientation d'un site (0 = boucles sans préférence)
  // image
  bruit: 0.015, seuil: 5, horizonDeg: 2.5, sigPx: 0.4, ips: 10,
  tacheMinPx: 4, tailleRel: 0.2,   // distance tirée de la taille de la tache : possible au-dessus de 4 points, à 20 % près
  nordDeg: 1,           // erreur sur le nord de la balise (recalage sur le soleil)
  // méthode à la main : distance où l'œil perd le frelon (Lioy et al. 2021 : 32 ± 16 m aux jumelles), erreur de lecture
  oeilM: [32, 16], lectureDeg: 5,
  // chrono : erreur relative annoncée sur la distance quand la vitesse est supposée (un frelon), plancher à plusieurs
  sigChrono: 0.3, sigChronoMin: 0.12,
  ...JSON.parse(process.env.HYP ?? '{}'),
};
const LIMITE = 95;                 // on ne simule que le voisinage de l'appât
const OEIL_POS: V3 = [0, 0, 1.5];  // l'œil est 0,5 m au-dessus du pot (pot à 1 m dans le modèle)

let g = 20261206;
const alea = () => { g = (g + 0x6d2b79f5) >>> 0; let t = g; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const gauss = () => Math.sqrt(-2 * Math.log(alea() + 1e-12)) * Math.cos(2 * Math.PI * alea());
const graine = (site: number, objet: string) => {
  let h = Math.imul(site + 1, 0x9e3779b1) >>> 0;
  for (let i = 0; i < objet.length; i++) h = Math.imul(h ^ objet.charCodeAt(i), 0x01000193) >>> 0;
  g = h;
};
const borne = (x: number, a: number, b: number) => Math.min(b, Math.max(a, x));
const med = (v: number[]) => { const s = [...v].sort((a, b) => a - b); return s.length ? s[Math.floor(s.length / 2)] : NaN; };
const pct = (v: number[], p: number) => { const s = [...v].sort((a, b) => a - b); return s.length ? s[Math.min(s.length - 1, Math.floor(s.length * p))] : NaN; };
const moy = (v: number[]) => v.reduce((a, b) => a + b, 0) / Math.max(1, v.length);
const ecart = (a: number, b: number) => Math.atan2(Math.sin((a - b) * R), Math.cos((a - b) * R)) / R;
const moyAz = (v: number[]) => Math.atan2(moy(v.map(Math.sin)), moy(v.map(Math.cos)));

/* ---------- vols : même modèle que sim_stereo.ts (repère est, nord, haut ; appât à 1 m) ---------- */
type Ech = { t: number; p: V3; v: V3 };
const DT = 1 / 60;
function depart(capNid: number, D: number, biais: number, vC: number, hC: number, vent: [number, number]): Ech[] {
  const out: Ech[] = [], nid = [D * Math.sin(capNid), D * Math.cos(capNid)];
  const t1 = 1.5 + 2.5 * alea(), r1 = 1 + 1.5 * alea(), om = (alea() < 0.5 ? -1 : 1) * (2 + alea()), ph = 2 * Math.PI * alea(), h1 = 1.5 + 1.5 * alea();
  let t = 0, x = 0, y = 0, h = 1;
  for (; t < t1; t += DT) {
    const f = t / t1, nx = r1 * f * Math.cos(ph + om * t) + f * vent[0], ny = r1 * f * Math.sin(ph + om * t) + f * vent[1], nh = 1 + (h1 - 1) * f;
    out.push({ t, p: [nx, ny, nh], v: [(nx - x) / DT, (ny - y) / DT, (nh - h) / DT] }); x = nx; y = ny; h = nh;
  }
  let w = HYP.zigzagDeg * R * gauss();
  while (Math.hypot(x, y) < LIMITE && t < 90) {
    const cap = Math.atan2(nid[0] - x, nid[1] - y) + biais + w, vit = 0.8 + (vC - 0.8) * (1 - Math.exp(-(t - t1) / 1.5));
    const vh = ((hC - h) / 20) * vit, vx = vit * Math.sin(cap), vy = vit * Math.cos(cap);
    x += vx * DT; y += vy * DT; h += vh * DT; t += DT;
    w += (-w * DT) / HYP.zigzagS + HYP.zigzagDeg * R * Math.sqrt((2 * DT) / HYP.zigzagS) * gauss();
    out.push({ t, p: [x, y, h], v: [vx, vy, vh] });
  }
  return out;
}
function arrivee(capNid: number, biais: number, vC: number, hC: number): Ech[] {
  const out: Ech[] = [], a0 = capNid + biais;
  let x = LIMITE * Math.sin(a0), y = LIMITE * Math.cos(a0), h = hC, t = 0, w = HYP.zigzagDeg * R * gauss();
  while (Math.hypot(x, y) > 1 && t < 120) {
    const d = Math.hypot(x, y), cap = Math.atan2(-x, -y) + w * Math.min(1, d / 15), vit = d > 12 ? vC : Math.max(1, (vC * d) / 12);
    const cible = d > 30 ? hC : 1 + ((hC - 1) * d) / 30, vh = borne((cible - h) / 0.5, -3, 3), vx = vit * Math.sin(cap), vy = vit * Math.cos(cap);
    x += vx * DT; y += vy * DT; h += vh * DT; t += DT;
    w += (-w * DT) / HYP.zigzagS + HYP.zigzagDeg * R * Math.sqrt((2 * DT) / HYP.zigzagS) * gauss();
    out.push({ t, p: [x, y, h], v: [vx, vy, vh] });
  }
  return out;
}

/* ---------- l'œil ---------- */
/** flou : le frelon, plus petit qu'un point de l'image, est étalé par l'objectif sur n points ; en additionnant ces
 *  points on retrouve toute l'ombre mais √n fois le bruit. flou = √n. Lire le capteur en regroupant les points par
 *  quatre revient au même tant que l'objectif étale plus que deux points : la portée ne dépend que de l'angle vu par
 *  un point du capteur entier et du flou. */
type Oeil = { nom: string; opt: Optique; flou: number };
const OEILS: Oeil[] = [
  { nom: 'IMX219, objectif de 200° (0,87 mm)', opt: { focaleMm: 0.87, pixelUm: 1.12, largeurPx: 3280, hauteurPx: 2464 }, flou: 5 },
  { nom: 'même œil, objectif plus net (flou 3)', opt: { focaleMm: 0.87, pixelUm: 1.12, largeurPx: 3280, hauteurPx: 2464 }, flou: 3 },
  { nom: 'même œil, objectif moins net (flou 8)', opt: { focaleMm: 0.87, pixelUm: 1.12, largeurPx: 3280, hauteurPx: 2464 }, flou: 8 },
  { nom: 'caméra HQ 12 Mpx, objectif de 190° (1,45 mm)', opt: { focaleMm: 1.45, pixelUm: 1.55, largeurPx: 4056, hauteurPx: 3040 }, flou: 3 },
];
type Det = { t: number; az: number; el: number; rEst: number; dH: number };
function voir(o: Oeil, vol: Ech[]): Det[] {
  const out: Det[] = [], pas = Math.max(1, Math.round(60 / HYP.ips)), ifov = angleParPoint(o.opt);
  for (let i = Math.floor(alea() * pas); i < vol.length; i += pas) {
    const e = vol[i], p: V3 = [e.p[0] - OEIL_POS[0], e.p[1] - OEIL_POS[1], e.p[2] - OEIL_POS[2]];
    const dist = Math.hypot(p[0], p[1], p[2]), el = Math.asin(p[2] / dist);
    if (el / R < HYP.horizonDeg) continue;                                          // sous l'horizon : pas de fond de ciel
    const vn = Math.hypot(e.v[0], e.v[1], e.v[2]) || 1, c = Math.min(1, Math.abs(p[0] * e.v[0] + p[1] * e.v[1] + p[2] * e.v[2]) / (dist * vn));
    const snr = contraste(o.opt, dist, SURFACE_FRELON.face * c + SURFACE_FRELON.profil * Math.sqrt(1 - c * c), o.flou) / HYP.bruit;
    if (snr + gauss() < HYP.seuil) continue;
    const s = HYP.sigPx * (1 + 4 / snr) * ifov, tache = 0.028 / dist / ifov;
    out.push({ t: e.t, az: Math.atan2(p[0], p[1]) + (s * gauss()) / Math.max(0.2, Math.cos(el)), el: el + s * gauss(),
      rEst: tache >= HYP.tacheMinPx ? dist * (1 + HYP.tailleRel * gauss()) : NaN, dH: Math.hypot(e.p[0], e.p[1]) });
  }
  return out;
}
/** Dernier morceau suivi sans trou de plus d'une seconde. */
function dernierMorceau(d: Det[]): Det[] {
  let i = d.length - 1;
  while (i > 0 && d[i].t - d[i - 1].t <= 1) i--;
  return d.slice(i);
}
/** Départ : azimut du point où l'œil perd le frelon, brut et corrigé du point de sortie de la boucle. */
function capDepart(o: Oeil, det: Det[]): { brut: number; corrige: number; loin: number } | null {
  const m = dernierMorceau(det);
  if (m.length < 5 || m[m.length - 1].t - m[0].t < 0.5) return null;
  const tFin = m[m.length - 1].t, fin = m.filter((q) => q.t >= tFin - 0.4), azFin = moyAz(fin.map((q) => q.az));
  // dernier point dont la taille donne encore la distance, pris après la boucle (à plus de 2,5 m)
  const pres = m.filter((q) => Number.isFinite(q.rEst) && q.rEst >= 2.5);
  let corrige = azFin;
  if (pres.length) {
    const q = pres[pres.length - 1], rh = q.rEst * Math.cos(q.el), x3 = rh * Math.sin(q.az), y3 = rh * Math.cos(q.az);
    const rf = Math.max(rh + 1, portee(o.opt, SURFACE_FRELON.face + 0.14 * SURFACE_FRELON.profil, HYP.seuil * HYP.bruit, o.flou));
    corrige = Math.atan2(rf * Math.sin(azFin) - x3, rf * Math.cos(azFin) - y3);
  }
  return { brut: azFin, corrige, loin: m[m.length - 1].dH };
}
/** Arrivée : azimut du point où l'œil accroche le frelon qui vient se poser. */
function capArrivee(det: Det[]): number | null {
  const m = dernierMorceau(det);
  if (m.length < 5 || m[m.length - 1].t - m[0].t < 0.5) return null;
  return moyAz(m.filter((q) => q.t <= m[0].t + 0.4).map((q) => q.az));
}

/* ---------- un appât ---------- */
type Mes = { brut: DirectionNid | null; corr: DirectionNid | null; loin: number[]; suivis: number; ecartsVol: number[] };
function appat(site: number, D: number, nDep: number, nArr: number, nFrelons: number, cap?: number) {
  graine(site, 'vols');
  const capNid = cap ?? 2 * Math.PI * alea(), biaisSite = HYP.biaisSiteDeg * R * gauss();
  const azVent = 2 * Math.PI * alea(), vent: [number, number] = [HYP.ventBoucleM * Math.sin(azVent), HYP.ventBoucleM * Math.cos(azVent)];
  const frelons = Array.from({ length: nFrelons }, () => ({
    vA: borne(HYP.vAller[0] + HYP.vAller[1] * gauss(), 1.8, 8), vR: borne(HYP.vRetour[0] + HYP.vRetour[1] * gauss(), 2.5, 12),
    fA: 1 + HYP.vitesseRoute * gauss(), fR: 1 + HYP.vitesseRoute * gauss(), pInd: HYP.auNidS + HYP.auNidIndividuS * gauss(), T: [] as number[],
  }));
  const deps: Ech[][] = [], arrs: Ech[][] = [], h = () => HYP.hauteur[0] + (HYP.hauteur[1] - HYP.hauteur[0]) * alea();
  for (let k = 0; k < Math.max(nDep, nArr, 10); k++) {
    const f = frelons[k % nFrelons], va = f.vA * (1 + HYP.vitesseTrajet * gauss()), vr = f.vR * (1 + HYP.vitesseTrajet * gauss());
    if (k < Math.max(nDep, 10)) deps.push(depart(capNid, D, biaisSite + HYP.biaisVolDeg * R * gauss(), va, h(), vent));
    if (k < nArr) arrs.push(arrivee(capNid, biaisSite + HYP.biaisVolDeg * R * gauss(), vr, h()));
    f.T.push(D / (va * f.fA) + D / (vr * f.fR) + Math.max(15, f.pInd + HYP.auNidTrajetS * gauss()));
  }
  // à la main : cap du point où l'œil humain perd le frelon, lu à ± 5°, sur 10 départs ; vitesse moyenne supposée
  const lus: number[] = [];
  for (const v of deps.slice(0, 10)) {
    const lim = Math.max(8, HYP.oeilM[0] + HYP.oeilM[1] * gauss()), e = v.find((q) => Math.hypot(q.p[0], q.p[1]) >= lim) ?? v[v.length - 1];
    lus.push(Math.atan2(e.p[0], e.p[1]) + HYP.lectureDeg * R * gauss());
  }
  const mainDir = ecart(moyAz(lus) / R, capNid / R), vPop = 2 / (1 / HYP.vAller[0] + 1 / HYP.vRetour[0]);
  // chrono : la médiane des allers-retours de chaque frelon marqué, vitesse moyenne supposée ; moyenne entre frelons
  const rChrono = moy(frelons.filter((f) => f.T.length).map((f) => ((med(f.T) - HYP.auNidS) * vPop) / 2));
  const sigChrono = Math.max(HYP.sigChronoMin, HYP.sigChrono / Math.sqrt(nFrelons)) * rChrono;
  // balise, pour chaque œil
  const mes: Mes[] = OEILS.map((o) => {
    graine(site, o.nom);
    const nord = HYP.nordDeg * gauss(), brut: number[] = [], corr: number[] = [], loin: number[] = [], ev: number[] = [];
    for (const v of deps.slice(0, nDep)) {
      const c = capDepart(o, voir(o, v));
      if (!c) continue;
      brut.push(c.brut / R + nord); corr.push(c.corrige / R + nord); loin.push(c.loin); ev.push(ecart(c.corrige / R, capNid / R));
    }
    for (const v of arrs) {
      const c = capArrivee(voir(o, v));
      if (c === null) continue;
      brut.push(c / R + nord); corr.push(c / R + nord);
    }
    const dn = (c: number[]) => directionNid(c.map((x) => ({ capDeg: (x + 720) % 360, sigDeg: 4 })));
    return { brut: dn(brut), corr: dn(corr), loin, suivis: brut.length, ecartsVol: ev };
  });
  return { capNid, mainDir, rChrono, sigChrono, mes };
}

/* ---------- tableaux ---------- */
const N = Number(process.argv[2] ?? 300), DIST = Number(process.argv[3] ?? 400), RAPIDE = process.env.RAPIDE === '1';   // RAPIDE=1 : sans les balises multiples
const f0 = (x: number) => x.toFixed(0), f1 = (x: number) => x.toFixed(1), abs = (v: number[]) => v.map(Math.abs);
const boite = (dirDeg: number[], r: number[]) => (4 * DIST * Math.sin(pct(abs(dirDeg), 0.8) * R) * pct(abs(r), 0.8)) / 10000;

console.log('--- portée de l\'œil (ombre de 5 fois le bruit, sur fond de ciel) ---');
for (const o of OEILS) {
  const pd = portee(o.opt, SURFACE_FRELON.face + 0.14 * SURFACE_FRELON.profil, HYP.seuil * HYP.bruit, o.flou), pp = portee(o.opt, SURFACE_FRELON.profil, HYP.seuil * HYP.bruit, o.flou);
  console.log(`${o.nom.padEnd(46)} un point = ${(angleParPoint(o.opt) * 10000).toFixed(0)} mm à 10 m ; frelon perdu de dos à ${f0(pd)} m, de profil à ${f0(pp)} m ; taille lisible jusqu'à ${f1(0.028 / (HYP.tacheMinPx * angleParPoint(o.opt)))} m`);
}

for (const [nDep, nArr, nFrelons, titre] of [[10, 10, 1, 'un frelon marqué, 10 départs et 10 arrivées (comme ETUDE_STEREO.md)'], [30, 30, 3, 'trois frelons marqués, 30 départs et 30 arrivées (une demi-journée)'], [30, 0, 3, 'trois frelons marqués, 30 départs, arrivées non vues (œil réveillé par le repas)']] as [number, number, number, string][]) {
  console.log(`\n--- ${N} sites, nid à ${DIST} m, ${titre} ---`);
  const mainDir: number[] = [], rC: number[] = [], faits: ReturnType<typeof appat>[] = [];
  const S = OEILS.map(() => ({ brut: [] as number[], corr: [] as number[], loin: [] as number[], suivis: [] as number[], ev: [] as number[], rien: 0 }));
  for (let i = 0; i < N; i++) {
    const a = appat(i, DIST, nDep, nArr, nFrelons);
    faits.push(a); mainDir.push(a.mainDir); rC.push(a.rChrono - DIST);
    a.mes.forEach((m, j) => {
      const s = S[j];
      s.suivis.push(m.suivis); s.loin.push(...m.loin); s.ev.push(...m.ecartsVol);
      if (!m.brut || !m.corr || m.brut.n < 3) { s.rien++; return; }
      s.brut.push(ecart(m.brut.capDeg, a.capNid / R)); s.corr.push(ecart(m.corr.capDeg, a.capNid / R));
    });
  }
  console.log(`chrono, vitesse supposée : distance à ${f0(med(abs(rC)))} m près (8 fois sur 10 à moins de ${f0(pct(abs(rC), 0.8))} m)`);
  console.log(`à la main (cap à l'œil vers ${HYP.oeilM[0]} m, 10 départs) : direction ${f1(med(abs(mainDir)))}° (8 sur 10 sous ${f1(pct(abs(mainDir), 0.8))}°) ; zone à fouiller ${f1(boite(mainDir, rC))} ha`);
  OEILS.forEach((o, j) => {
    const s = S[j];
    console.log(`${o.nom}\n        vols vus ${f1(moy(s.suivis))}/${nDep + nArr}, départs suivis jusqu'à ${f1(med(s.loin))} m (1 sur 4 au-delà de ${f1(pct(s.loin, 0.75))} m), écart d'un départ ${f1(Math.sqrt(moy(s.ev.map((x) => x * x))))}°, sites sans résultat ${s.rien}/${N}\n` +
      `        direction brute ${f1(med(abs(s.brut)))}° (8 sur 10 sous ${f1(pct(abs(s.brut), 0.8))}°) ; corrigée de la boucle ${f1(med(abs(s.corr)))}° (8 sur 10 sous ${f1(pct(abs(s.corr), 0.8))}°) ; zone ${f1(boite(s.corr, rC))} ha`);
  });

  /* ---------- une, deux ou trois balises, versées dans l'estimation unique de l'appli ---------- */
  const lat0 = 45.05, lon0 = 3.88, kx = kxOf(lat0), ll = (p: number[]) => ({ lat: lat0 + p[1] / KY, lon: lon0 + p[0] / kx });
  for (const ecartM of RAPIDE ? [] : [150, 250, 400]) {
    const e1: number[] = [], e2: number[] = [], e3: number[] = [], a3: number[] = [];
    for (let i = 0; i < Math.min(N, 200); i++) {
      const a = faits[i], capNid = a.capNid, nid = [DIST * Math.sin(capNid), DIST * Math.cos(capNid)];
      const pos = [[0, 0], [ecartM * Math.sin(capNid + Math.PI / 2), ecartM * Math.cos(capNid + Math.PI / 2)], [ecartM * Math.sin(capNid - Math.PI / 3), ecartM * Math.cos(capNid - Math.PI / 3)]];
      const vues = pos.map((b, k) => {
        if (k === 0) return a;
        return appat(1000000 * k + i, Math.hypot(nid[0] - b[0], nid[1] - b[1]), nDep, nArr, nFrelons, Math.atan2(nid[0] - b[0], nid[1] - b[1]));
      });
      if (vues.some((v) => !v.mes[0].corr)) continue;
      const lignes = vues.map((v, k) => versLigne(ll(pos[k]).lat, ll(pos[k]).lon, v.mes[0].corr as DirectionNid));
      const anneaux = vues.map((v, k) => versAnneau(ll(pos[k]).lat, ll(pos[k]).lon, v.rChrono, v.sigChrono));
      const n = ll(nid), err = (k: number) => { const r = estFuse(lignes.slice(0, k), [], anneaux.slice(0, k)); return r.ok ? distM(r.lat, r.lon, n.lat, n.lon) : NaN; };
      const [x1, x2, x3] = [err(1), err(2), err(3)];
      if (Number.isFinite(x1)) e1.push(x1); if (Number.isFinite(x2)) e2.push(x2); if (Number.isFinite(x3)) e3.push(x3);
      const sansOeil = estFuse([], [], anneaux);                                    // trois balises sans œil : les anneaux du chrono seuls
      if (sansOeil.ok) a3.push(distM(sansOeil.lat, sansOeil.lon, n.lat, n.lon));
    }
    if (ecartM === 150) console.log(`estimation unique de l'appli, ${OEILS[0].nom} : une balise, nid à ${f0(med(e1))} m du vrai (8 sur 10 sous ${f0(pct(e1, 0.8))} m)`);
    console.log(`        balises écartées de ${ecartM} m : deux, ${f0(med(e2))} m (8 sur 10 sous ${f0(pct(e2, 0.8))} m) ; trois, ${f0(med(e3))} m (8 sur 10 sous ${f0(pct(e3, 0.8))} m) ; trois sans œil (chrono seul), ${f0(med(a3))} m (8 sur 10 sous ${f0(pct(a3, 0.8))} m)`);
  }
}
console.log('\nhypothèses : ' + JSON.stringify(HYP));
