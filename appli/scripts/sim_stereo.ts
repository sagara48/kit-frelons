/**
 * Simulation de la station stéréo (calc/stereo.ts, étude docs/ETUDE_STEREO.md).
 *   npx tsx scripts/sim_stereo.ts [nombre de sites] [distance du nid en m]
 * Chaque site : un nid à la distance donnée, un appât, un frelon marqué qui fait 10 départs et 10 arrivées, une
 * station pointée à peu près vers le nid. Configurations : deux caméras Global Shutter (6, 16 ou 35 mm) posées 8 m
 * derrière l'appât, ou mât de rucher (docs/ETUDE_STATION_RUCHER.md) : appât dans l'axe du mât, barre à quatre caméras
 * synchronisées (kit Arducam OV9281 : une paire grand champ de 2,8 mm écartée de 0,5 m et une paire longue focale
 * écartée de 0,9 m). En fin de course : séparation de deux nids vus du même poste (directionsNids). Le banc est étalonné sur le drone (télémétrie
 * GPS), puis chaque vol est vu par les deux caméras (modèle de contraste sur fond de ciel, bruit de position),
 * triangulé et ajusté. Sorties : jusqu'où le frelon est suivi, erreur sur la direction du nid et sur la distance,
 * comparées à la méthode à la main (cap à l'œil, vitesse supposée).
 * Les vitesses de vol viennent du radar harmonique (Lioy et al. 2021). Le reste du comportement du frelon (écart d'un
 * vol à la direction du nid, zigzag, hauteur de vol) est SUPPOSÉ : voir HYP. HYP='{"biaisVolDeg":12}' pour en changer.
 */
import {
  ajusterTrajet, angleParPoint, axes, champDeg, contraste, directionNid, directionsNids, distanceAllerRetour, distanceTrajet, etalonnerSurCible, optique, portee,
  precision, projeter, trianguler, versAnneau, versLigne, CAPTEUR_GS, CAPTEUR_OV9281, SURFACE_FRELON, type Banc, type DirectionNid, type Point3D, type PointImage, type Reperage, type V3,
} from '../src/calc/stereo';
import { estFuse } from '../src/calc/estim';
import { KY, distM, kxOf } from '../src/calc/geo';

const R = Math.PI / 180;
const HYP = {
  // vitesses mesurées au radar harmonique (moyenne, écart-type, m/s) : frelon chargé vers le nid, frelon vers le rucher
  vAller: [4.06, 1.34], vRetour: [6.66, 2.31],
  // comportement supposé
  biaisSiteDeg: 3,      // détour commun à tous les vols d'un site (haie, relief) : ne se moyenne pas
  biaisVolDeg: 6,       // écart d'un vol à l'autre
  zigzagDeg: 10, zigzagS: 1.5, hauteur: [4, 12],
  auNidS: 50, auNidTrajetS: 15, auNidIndividuS: 8, vitesseTrajet: 0.05, vitesseRoute: 0.05,
  // image : bruit d'un point, seuil de détection (en fois le bruit), fond de ciel au-dessus de horizonDeg, erreur de position
  bruit: 0.015, seuil: 5, horizonDeg: 2.5, sigPx: 0.3,
  // banc
  reculM: 8, vergenceMrad: 0.3, boussoleDeg: 5,
  // télémétrie du drone par rapport au pied de la barre (décollage au pied de la barre)
  gpsBiaisM: 0.8, gpsBruitM: 0.3,
  // méthode à la main : distance où l'œil perd le frelon (Lioy et al. 2021 : 32 ± 16 m aux jumelles), erreur de lecture du cap
  oeilM: [32, 16], lectureDeg: 5,
  ...JSON.parse(process.env.HYP ?? '{}'),
};
const LIMITE = 260;

// générateur exact sur 32 bits (mulberry32). Celui de sim_recherche.ts, écrit en virgule flottante, perdait des
// chiffres dans le produit et bouclait au bout de 10 466 tirages.
let g = 20261205;
const alea = () => { g = (g + 0x6d2b79f5) >>> 0; let t = g; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const gauss = () => Math.sqrt(-2 * Math.log(alea() + 1e-12)) * Math.cos(2 * Math.PI * alea());
/** Repart d'une graine propre à (site, objet) : ajouter une configuration ne change pas les résultats des autres. */
const graine = (site: number, objet: string) => {
  let h = Math.imul(site + 1, 0x9e3779b1) >>> 0;
  for (let i = 0; i < objet.length; i++) h = Math.imul(h ^ objet.charCodeAt(i), 0x01000193) >>> 0;
  g = h;
};
const borne = (x: number, a: number, b: number) => Math.min(b, Math.max(a, x));
const med = (v: number[]) => { const s = [...v].sort((a, b) => a - b); return s.length ? s[Math.floor(s.length / 2)] : NaN; };
const pct = (v: number[], p: number) => { const s = [...v].sort((a, b) => a - b); return s.length ? s[Math.min(s.length - 1, Math.floor(s.length * p))] : NaN; };
const ecart = (a: number, b: number) => Math.atan2(Math.sin((a - b) * R), Math.cos((a - b) * R)) / R;
const comb = (x: number, a: V3, y: number, b: V3, z: number, c: V3): V3 => [x * a[0] + y * b[0] + z * c[0], x * a[1] + y * b[1] + z * c[1], x * a[2] + y * b[2] + z * c[2]];

/* ---------- vols (repère : est, nord, haut ; origine au sol sous l'appât, appât à 1 m) ---------- */
type Ech = { t: number; p: V3; v: V3 };
const DT = 1 / 60;
function depart(capNid: number, D: number, biais: number, vC: number, hC: number): Ech[] {
  const out: Ech[] = [], nid = [D * Math.sin(capNid), D * Math.cos(capNid)];
  // boucle d'orientation au-dessus de l'appât
  const t1 = 1.5 + 2.5 * alea(), r1 = 1 + 1.5 * alea(), om = (alea() < 0.5 ? -1 : 1) * (2 + alea()), ph = 2 * Math.PI * alea(), h1 = 1.5 + 1.5 * alea();
  let t = 0, x = 0, y = 0, h = 1;
  for (; t < t1; t += DT) {
    const f = t / t1, nx = r1 * f * Math.cos(ph + om * t), ny = r1 * f * Math.sin(ph + om * t), nh = 1 + (h1 - 1) * f;
    out.push({ t, p: [nx, ny, nh], v: [(nx - x) / DT, (ny - y) / DT, (nh - h) / DT] }); x = nx; y = ny; h = nh;
  }
  // puis vers le nid
  let w = HYP.zigzagDeg * R * gauss();
  while (Math.hypot(x, y) < LIMITE && t < 150) {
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
  while (Math.hypot(x, y) > 1 && t < 250) {
    const d = Math.hypot(x, y), cap = Math.atan2(-x, -y) + w * Math.min(1, d / 15), vit = d > 12 ? vC : Math.max(1, (vC * d) / 12);
    const cible = d > 30 ? hC : 1 + ((hC - 1) * d) / 30, vh = borne((cible - h) / 0.5, -3, 3), vx = vit * Math.sin(cap), vy = vit * Math.cos(cap);
    x += vx * DT; y += vy * DT; h += vh * DT; t += DT;
    w += (-w * DT) / HYP.zigzagS + HYP.zigzagDeg * R * Math.sqrt((2 * DT) / HYP.zigzagS) * gauss();
    out.push({ t, p: [x, y, h], v: [vx, vy, vh] });
  }
  return out;
}

/* ---------- ce que voient les deux caméras ---------- */
type Obs = { t: number; g: PointImage; d: PointImage };
function observer(vrai: Banc, S: V3, vol: Ech[]): Obs[] {
  const out: Obs[] = [];
  for (const e of vol) {
    const p: V3 = [e.p[0] - S[0], e.p[1] - S[1], e.p[2] - S[2]];
    const a = projeter(vrai, p, -1), b = projeter(vrai, p, 1);
    if (!a || !b) continue;
    const dist = Math.hypot(p[0], p[1], p[2]);
    if (Math.asin(p[2] / dist) / R < HYP.horizonDeg) continue;                      // sous l'horizon : pas de fond de ciel
    const vn = Math.hypot(e.v[0], e.v[1], e.v[2]) || 1, c = Math.min(1, Math.abs(p[0] * e.v[0] + p[1] * e.v[1] + p[2] * e.v[2]) / (dist * vn));
    const snr = contraste(vrai.opt, dist, SURFACE_FRELON.face * c + SURFACE_FRELON.profil * Math.sqrt(1 - c * c)) / HYP.bruit;
    if (snr + gauss() < HYP.seuil || snr + gauss() < HYP.seuil) continue;           // chaque caméra doit le voir
    const s = HYP.sigPx * (1 + 4 / snr), n = () => s * gauss();
    out.push({ t: e.t, g: { x: a.x + n(), y: a.y + n() }, d: { x: b.x + n(), y: b.y + n() } });
  }
  return out;
}
/** Partie du vol à plus de 12 m de l'appât, plus long morceau sans trou de plus d'une seconde, ajusté. */
function mesurer(bancs: Banc[], S: V3, obs: Obs[][]) {
  // points de toutes les paires de caméras, chacun avec la précision de sa paire, dans l'ordre du temps
  const tous: (Point3D & { d: number })[] = [];
  bancs.forEach((banc, i) => {
    for (const o of obs[i]) {
      const q = trianguler(banc, o.g, o.d);
      if (!q) continue;
      const d = Math.hypot(q.p[0] + S[0], q.p[1] + S[1]);
      if (d >= 12) tous.push({ t: o.t, p: q.p, z: q.z, d, prec: precision(banc, q.z, HYP.sigPx) });
    }
  });
  tous.sort((a, b) => a.t - b.t);
  let cour: (Point3D & { d: number })[] = [], best: (Point3D & { d: number })[] = [];
  for (const q of tous) {
    if (cour.length && q.t - cour[cour.length - 1].t > 1) { if (cour.length > best.length) best = cour; cour = []; }
    cour.push(q);
  }
  if (cour.length > best.length) best = cour;
  const tr = best.length >= 30 ? ajusterTrajet(bancs[bancs.length - 1], best, HYP.sigPx) : null;
  return tr && tr.longueurM >= 8 ? { tr, loin: Math.max(...best.map((x) => x.d)) } : null;
}
/** Étalonnage sur le drone : 16 positions dans le champ, entre 40 et 180 m. */
function etalonner(vrai: Banc, suppose: Banc): Banc {
  const ch = champDeg(vrai.opt), { a, r, u } = axes(vrai), reps: Reperage[] = [];
  const biais: V3 = [HYP.gpsBiaisM * gauss(), HYP.gpsBiaisM * gauss(), gauss()], n = () => 0.2 * gauss();
  for (let i = 0; i < 80 && reps.length < 16; i++) {
    const dist = 40 + 140 * alea(), p = comb(dist * Math.tan((alea() - 0.5) * 0.7 * ch.l * R), r, dist * Math.tan((alea() - 0.5) * 0.6 * ch.h * R), u, dist, a);
    const x = projeter(vrai, p, -1), y = projeter(vrai, p, 1);
    if (!x || !y || Math.atan2(p[2], Math.hypot(p[0], p[1])) / R < 2) continue;
    reps.push({ g: { x: x.x + n(), y: x.y + n() }, d: { x: y.x + n(), y: y.y + n() }, vrai: [p[0] + biais[0] + HYP.gpsBruitM * gauss(), p[1] + biais[1] + HYP.gpsBruitM * gauss(), p[2] + biais[2] + 0.3 * gauss()] });
  }
  return etalonnerSurCible(suppose, reps)?.banc ?? suppose;
}

/* ---------- un appât : vols, méthode à la main, station dans chaque configuration ---------- */
type Paire = { f: number; site: number; base: number; capteur: typeof CAPTEUR_GS };
const gs = (f: number, site: number): Paire => ({ f, site, base: 0.9, capteur: CAPTEUR_GS });
const CONFIGS: { nom: string; paires: Paire[]; viser: number; recul?: number }[] = [
  { nom: '2 caméras GS 6 mm', paires: [gs(6, 14)], viser: 8 },
  { nom: '2 caméras GS 16 mm', paires: [gs(16, 7.5)], viser: 3 },
  { nom: '2 caméras GS 35 mm', paires: [gs(35, 5)], viser: 1.5 },
  // mât de rucher : appât dans l'axe du mât (recul nul), barre à 4 caméras synchronisées au ras du sol sur un plateau
  // tournant qui la recentre sur le couloir de vol (visée à 3°) ; la paire grand champ voit le départ, l'autre suit
  { nom: 'mât 4 caméras 2,8 + 12 mm', paires: [{ f: 2.8, site: 20, base: 0.5, capteur: CAPTEUR_OV9281 }, { f: 12, site: 6.5, base: 0.9, capteur: CAPTEUR_OV9281 }], viser: 3, recul: 0 },
  { nom: 'mât 4 caméras 2,8 + 16 mm', paires: [{ f: 2.8, site: 20, base: 0.5, capteur: CAPTEUR_OV9281 }, { f: 16, site: 5.5, base: 0.9, capteur: CAPTEUR_OV9281 }], viser: 3, recul: 0 },
];
type Mesure = { dir: DirectionNid | null; suivis: number; loin: number[]; vA: number; vR: number; rB: number; rC: number; azErr: number; vergErr: number; ecarts: { capDeg: number; sigDeg: number }[] };
function appat(site: number, D: number, cap?: number) {
  graine(site, 'vols');
  const capNid = cap ?? 2 * Math.PI * alea();
  const biaisSite = HYP.biaisSiteDeg * R * gauss();
  const vA = borne(HYP.vAller[0] + HYP.vAller[1] * gauss(), 1.8, 8), vR = borne(HYP.vRetour[0] + HYP.vRetour[1] * gauss(), 2.5, 12);
  const fA = 1 + HYP.vitesseRoute * gauss(), fR = 1 + HYP.vitesseRoute * gauss(), pInd = HYP.auNidS + HYP.auNidIndividuS * gauss();
  const deps: Ech[][] = [], arrs: Ech[][] = [], T: number[] = [], tAller: number[] = [], tRetour: number[] = [];
  for (let k = 0; k < 10; k++) {
    const va = vA * (1 + HYP.vitesseTrajet * gauss()), vr = vR * (1 + HYP.vitesseTrajet * gauss()), h = () => HYP.hauteur[0] + (HYP.hauteur[1] - HYP.hauteur[0]) * alea();
    deps.push(depart(capNid, D, biaisSite + HYP.biaisVolDeg * R * gauss(), va, h()));
    arrs.push(arrivee(capNid, biaisSite + HYP.biaisVolDeg * R * gauss(), vr, h()));
    const p = Math.max(15, pInd + HYP.auNidTrajetS * gauss());
    T.push(D / (va * fA) + D / (vr * fR) + p); tAller.push(D / (va * fA) + 3 * gauss()); tRetour.push(D / (vr * fR) + 3 * gauss());
  }
  // à la main : cap du point où l'œil perd le frelon, lu à ± 5° ; vitesse = moyenne de la population
  let sx = 0, sy = 0;
  for (const v of deps) {
    const lim = Math.max(8, HYP.oeilM[0] + HYP.oeilM[1] * gauss()), e = v.find((q) => Math.hypot(q.p[0], q.p[1]) >= lim) ?? v[v.length - 1];
    const c = Math.atan2(e.p[0], e.p[1]) + HYP.lectureDeg * R * gauss(); sx += Math.cos(c); sy += Math.sin(c);
  }
  const mainDir = ecart(Math.atan2(sy, sx) / R, capNid / R), vPop = 2 / (1 / HYP.vAller[0] + 1 / HYP.vRetour[0]);
  const mainR = ((med(T) - HYP.auNidS) * vPop) / 2;
  // station
  const mes: Mesure[] = CONFIGS.map((cfg) => {
    graine(site, cfg.nom);
    const az = capNid / R + cfg.viser * gauss(), boussole = HYP.boussoleDeg * gauss();
    const vrais: Banc[] = cfg.paires.map((p) => ({ opt: optique(p.f, p.capteur), baseM: p.base, azimutDeg: az, siteDeg: p.site, vergenceMrad: HYP.vergenceMrad * gauss() }));
    const recul = cfg.recul ?? HYP.reculM, S: V3 = [-recul * Math.sin(az * R), -recul * Math.cos(az * R), 0.4];
    const bancs = vrais.map((vrai) => etalonner(vrai, { ...vrai, azimutDeg: az + boussole, siteDeg: vrai.siteDeg + gauss(), vergenceMrad: 0 }));
    const banc = bancs[bancs.length - 1], vrai = vrais[vrais.length - 1], voir = (v: Ech[]) => mesurer(bancs, S, vrais.map((b) => observer(b, S, v)));
    const caps: { capDeg: number; sigDeg: number }[] = [], va: number[] = [], vr: number[] = [], loin: number[] = [];
    for (const v of deps) { const m = voir(v); if (m) { caps.push({ capDeg: m.tr.capDeg, sigDeg: m.tr.sigCapDeg }); va.push(m.tr.vitesse); loin.push(m.loin); } }
    for (const v of arrs) { const m = voir(v); if (m) { caps.push({ capDeg: (m.tr.capDeg + 180) % 360, sigDeg: m.tr.sigCapDeg }); vr.push(m.tr.vitesse); } }
    const mA = med(va), mR = vr.length ? med(vr) : (mA * HYP.vRetour[0]) / HYP.vAller[0];
    const rB = Number.isFinite(mA) ? distanceAllerRetour({ dureeS: med(T), auNidS: HYP.auNidS, sigAuNidS: 10, vAller: mA, vRetour: mR, sigV: 0.07 })?.r ?? NaN : NaN;
    const rC = Number.isFinite(mA) ? med([...tAller.map((t) => distanceTrajet(t, mA, 0.07).r), ...(vr.length ? tRetour.map((t) => distanceTrajet(t, mR, 0.07).r) : [])]) : NaN;
    return { dir: directionNid(caps), suivis: caps.length, loin, vA: mA / vA - 1, vR: vr.length ? mR / vR - 1 : NaN, rB, rC, azErr: ecart(banc.azimutDeg, az), vergErr: (banc.vergenceMrad ?? 0) - (vrai.vergenceMrad ?? 0), ecarts: caps.map((c) => ({ capDeg: ecart(c.capDeg, capNid / R), sigDeg: c.sigDeg })) };
  });
  return { capNid, mainDir, mainR, mes };
}

/* ---------- tableaux ---------- */
const N = Number(process.argv[2] ?? 200), DIST = Number(process.argv[3] ?? 400);
console.log('--- optique : GS = Raspberry Pi Global Shutter (1456 × 1088 points de 3,45 µm) ; OV = Arducam OV9281 (1280 × 800 points de 3 µm) ---');
const vues = new Set<string>();
for (const p of CONFIGS.flatMap((c) => c.paires)) {
  const nom = `${p.capteur === CAPTEUR_GS ? 'GS' : 'OV'} ${p.f} mm, écart ${p.base} m`;
  if (vues.has(nom)) continue;
  vues.add(nom);
  const o = optique(p.f, p.capteur), ch = champDeg(o), b: Banc = { opt: o, baseM: p.base, azimutDeg: 0, siteDeg: 0 };
  const pd = portee(o, SURFACE_FRELON.face + 0.14 * SURFACE_FRELON.profil), pp = portee(o, SURFACE_FRELON.profil);
  console.log(`${nom.padEnd(24)} champ ${ch.l.toFixed(1)}° × ${ch.h.toFixed(1)}° ; un point = ${(angleParPoint(o) * 30000).toFixed(0)} mm à 30 m, ${(angleParPoint(o) * 100000).toFixed(0)} mm à 100 m ; ` +
    `portée de dos ${pd.toFixed(0)} m, de profil ${pp.toFixed(0)} m ; précision en profondeur ${precision(b, 30, HYP.sigPx).profondeurM.toFixed(2)} m à 30 m, ${precision(b, 100, HYP.sigPx).profondeurM.toFixed(2)} m à 100 m ` +
    `(en travers : ${(precision(b, 100, HYP.sigPx).traversM * 100).toFixed(1)} cm à 100 m)`);
}
console.log(`\n--- ${N} sites, nid à ${DIST} m, 10 départs et 10 arrivées par site ---`);
const mainDir: number[] = [], mainR: number[] = [], faits: ReturnType<typeof appat>[] = [];
const parSite = CONFIGS.map(() => [] as { capDeg: number; sigDeg: number }[][]);
const S = CONFIGS.map(() => ({ dir: [] as number[], disp: [] as number[], suivis: [] as number[], loin: [] as number[], vA: [] as number[], vR: [] as number[], rB: [] as number[], rC: [] as number[], az: [] as number[], vg: [] as number[], sig: [] as number[], rien: 0 }));
for (let i = 0; i < N; i++) {
  const a = appat(i, DIST), capNid = a.capNid;
  faits.push(a);
  mainDir.push(a.mainDir); mainR.push(a.mainR - DIST);
  a.mes.forEach((m, j) => {
    const s = S[j];
    s.suivis.push(m.suivis); s.loin.push(...m.loin); s.az.push(m.azErr); s.vg.push(m.vergErr);
    if (m.ecarts.length >= 12) parSite[j].push(m.ecarts);
    if (!m.dir || m.dir.n < 3) { s.rien++; return; }
    s.dir.push(ecart(m.dir.capDeg, capNid / R)); s.disp.push(m.dir.dispersionDeg); s.sig.push(m.dir.sigDeg);
    if (Number.isFinite(m.vA)) s.vA.push(m.vA); if (Number.isFinite(m.vR)) s.vR.push(m.vR);
    if (Number.isFinite(m.rB)) s.rB.push(m.rB - DIST); if (Number.isFinite(m.rC)) s.rC.push(m.rC - DIST);
  });
}
const abs = (v: number[]) => v.map(Math.abs), f1 = (x: number) => x.toFixed(1), f0 = (x: number) => x.toFixed(0);
const boite = (dirDeg: number[], r: number[]) => (4 * DIST * Math.sin(pct(abs(dirDeg), 0.8) * R) * pct(abs(r), 0.8)) / 10000;
console.log(`à la main (cap à l'œil vers ${HYP.oeilM[0]} m, vitesse supposée) : direction ${f1(med(abs(mainDir)))}° (8 fois sur 10 sous ${f1(pct(abs(mainDir), 0.8))}°) ; ` +
  `distance ${f0(med(abs(mainR)))} m (8 sur 10 sous ${f0(pct(abs(mainR), 0.8))} m) ; zone à fouiller ${f1(boite(mainDir, mainR))} ha`);
CONFIGS.forEach((c, j) => {
  const s = S[j];
  console.log(`${c.nom} : vols suivis ${f1(s.suivis.reduce((a, b) => a + b, 0) / N)}/20, départs suivis jusqu'à ${f0(med(s.loin))} m de l'appât (1 sur 4 au-delà de ${f0(pct(s.loin, 0.75))} m), sites sans résultat ${s.rien}/${N}\n` +
    `        étalonnage sur le drone : azimut ${f1(med(abs(s.az)))}°, parallélisme ${(med(abs(s.vg)) * 1000).toFixed(0)} µrad\n` +
    `        direction du nid ${f1(med(abs(s.dir)))}° (8 sur 10 sous ${f1(pct(abs(s.dir), 0.8))}°), annoncée ± ${f1(med(s.sig))}°, dispersion d'un vol ${f1(med(s.disp))}°\n` +
    `        vitesse : aller ${f1(med(abs(s.vA)) * 100)} %, retour ${f1(med(abs(s.vR)) * 100)} %\n` +
    `        distance sans tag ${f0(med(abs(s.rB)))} m (8 sur 10 sous ${f0(pct(abs(s.rB), 0.8))} m), zone ${f1(boite(s.dir, s.rB))} ha ; avec le chrono du tag ${f0(med(abs(s.rC)))} m (8 sur 10 sous ${f0(pct(abs(s.rC), 0.8))} m), zone ${f1(boite(s.dir, s.rC))} ha`);
});

/* ---------- deux stations, versées dans l'estimation unique de l'appli ---------- */
{
  const lat0 = 45.05, lon0 = 3.88, kx = kxOf(lat0), REF = [1, 3], err1 = REF.map(() => [] as number[]), err2 = REF.map(() => [] as number[]);
  for (let i = 0; i < Math.min(N, 150); i++) {
    const a = faits[i], capNid = a.capNid, nid = [DIST * Math.sin(capNid), DIST * Math.cos(capNid)];
    const b2 = [250 * Math.sin(capNid + Math.PI / 2), 250 * Math.cos(capNid + Math.PI / 2)], cap2 = Math.atan2(nid[0] - b2[0], nid[1] - b2[1]), d2 = Math.hypot(nid[0] - b2[0], nid[1] - b2[1]);
    const autre = appat(1000000 + i, d2, cap2);
    const ll = (p: number[]) => ({ lat: lat0 + p[1] / KY, lon: lon0 + p[0] / kx }), p1 = ll([0, 0]), p2 = ll(b2), n = ll(nid);
    REF.forEach((j, k) => {
      const a1 = a.mes[j], a2 = autre.mes[j];
      if (!a1.dir || !a2.dir || !Number.isFinite(a1.rC) || !Number.isFinite(a2.rC)) return;
      const un = estFuse([versLigne(p1.lat, p1.lon, a1.dir)], [], [versAnneau(p1.lat, p1.lon, a1.rC, 0.07 * a1.rC)]);
      const deux = estFuse([versLigne(p1.lat, p1.lon, a1.dir), versLigne(p2.lat, p2.lon, a2.dir)], [], [versAnneau(p1.lat, p1.lon, a1.rC, 0.07 * a1.rC), versAnneau(p2.lat, p2.lon, a2.rC, 0.07 * a2.rC)]);
      if (un.ok) err1[k].push(distM(un.lat, un.lon, n.lat, n.lon));
      if (deux.ok) err2[k].push(distM(deux.lat, deux.lon, n.lat, n.lon));
    });
  }
  console.log(`\n--- estimation unique de l'appli (calc/estim.ts), chrono du tag ---`);
  REF.forEach((j, k) => console.log(`${CONFIGS[j].nom} : une station, nid à ${f0(med(err1[k]))} m du vrai (8 sur 10 sous ${f0(pct(err1[k], 0.8))} m) ; deux stations à 250 m l'une de l'autre, ${f0(med(err2[k]))} m (8 sur 10 sous ${f0(pct(err2[k], 0.8))} m)`));
}

/* ---------- deux nids vus du même poste : les caps mesurés plus haut, mélangés ---------- */
{
  console.log('\n--- deux nids vus du même poste (20 vols vers le premier, 12 vers le second) : part des cas où ils sortent en deux groupes, chacun du bon côté ---');
  graine(0, 'deux nids');
  for (const j of [0, 3]) {
    const sites = parSite[j], tirer = () => sites[Math.floor(alea() * sites.length)];
    if (sites.length < 10) continue;
    let faux = 0; const lignes: string[] = [];
    for (let k = 0; k < 2000; k++) if (directionsNids(tirer()).nids.length !== 1) faux++;
    for (const delta of [25, 30, 40, 50, 60, 90]) {
      let ok = 0;
      for (let k = 0; k < 2000; k++) {
        const a = tirer(), b = tirer().slice(0, 12).map((c) => ({ capDeg: c.capDeg + delta, sigDeg: c.sigDeg }));
        const r = directionsNids([...a, ...b]).nids;
        const lim = Math.min(10, delta / 2);
        if (r.length === 2 && r.some((n) => Math.abs(ecart(n.capDeg, 0)) <= lim) && r.some((n) => Math.abs(ecart(n.capDeg, delta)) <= lim)) ok++;
      }
      lignes.push(`${delta}° : ${Math.round(ok / 20)} %`);
    }
    console.log(`${CONFIGS[j].nom} : ${lignes.join(', ')} ; un seul nid pris pour plusieurs (ou aucun) : ${(faux / 20).toFixed(1)} %`);
  }
}
console.log('\nhypothèses : ' + JSON.stringify(HYP));
