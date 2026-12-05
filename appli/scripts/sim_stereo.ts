/**
 * Simulation de la station stéréo (calc/stereo.ts, étude docs/ETUDE_STEREO.md).
 *   npx tsx scripts/sim_stereo.ts [nombre de sites] [distance du nid en m]
 * Chaque site : un nid à la distance donnée, un appât, un frelon marqué qui fait 10 départs et 10 arrivées, une
 * station posée 8 m derrière l'appât et pointée à peu près vers le nid. Le banc est étalonné sur le drone (télémétrie
 * GPS), puis chaque vol est vu par les deux caméras (modèle de contraste sur fond de ciel, bruit de position),
 * triangulé et ajusté. Sorties : jusqu'où le frelon est suivi, erreur sur la direction du nid et sur la distance,
 * comparées à la méthode à la main (cap à l'œil, vitesse supposée).
 * Les vitesses de vol viennent du radar harmonique (Lioy et al. 2021). Le reste du comportement du frelon (écart d'un
 * vol à la direction du nid, zigzag, hauteur de vol) est SUPPOSÉ : voir HYP. HYP='{"biaisVolDeg":12}' pour en changer.
 */
import {
  ajusterTrajet, angleParPoint, axes, champDeg, contraste, directionNid, distanceAllerRetour, distanceTrajet, etalonnerSurCible, optique, portee,
  precision, projeter, trianguler, versAnneau, versLigne, SURFACE_FRELON, type Banc, type DirectionNid, type Point3D, type PointImage, type Reperage, type V3,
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
  baseM: 0.9, reculM: 8, vergenceMrad: 0.3, boussoleDeg: 5,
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
function mesurer(banc: Banc, S: V3, obs: Obs[]) {
  let cour: (Point3D & { d: number })[] = [], best: (Point3D & { d: number })[] = [];
  for (const o of obs) {
    const q = trianguler(banc, o.g, o.d);
    if (!q) continue;
    const d = Math.hypot(q.p[0] + S[0], q.p[1] + S[1]);
    if (d < 12) continue;
    if (cour.length && o.t - cour[cour.length - 1].t > 1) { if (cour.length > best.length) best = cour; cour = []; }
    cour.push({ t: o.t, p: q.p, z: q.z, d });
  }
  if (cour.length > best.length) best = cour;
  const tr = best.length >= 30 ? ajusterTrajet(banc, best, HYP.sigPx) : null;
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
const CONFIGS = [
  { nom: '6 mm', f: 6, site: 14, viser: 8 },
  { nom: '16 mm', f: 16, site: 7.5, viser: 3 },
  { nom: '35 mm', f: 35, site: 5, viser: 1.5 },
];
type Mesure = { dir: DirectionNid | null; suivis: number; loin: number[]; vA: number; vR: number; rB: number; rC: number; azErr: number; vergErr: number };
function appat(capNid: number, D: number) {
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
    const az = capNid / R + cfg.viser * gauss();
    const vrai: Banc = { opt: optique(cfg.f), baseM: HYP.baseM, azimutDeg: az, siteDeg: cfg.site, vergenceMrad: HYP.vergenceMrad * gauss() };
    const S: V3 = [-HYP.reculM * Math.sin(az * R), -HYP.reculM * Math.cos(az * R), 0.4];
    const banc = etalonner(vrai, { ...vrai, azimutDeg: az + HYP.boussoleDeg * gauss(), siteDeg: cfg.site + gauss(), vergenceMrad: 0 });
    const caps: { capDeg: number; sigDeg: number }[] = [], va: number[] = [], vr: number[] = [], loin: number[] = [];
    for (const v of deps) { const m = mesurer(banc, S, observer(vrai, S, v)); if (m) { caps.push({ capDeg: m.tr.capDeg, sigDeg: m.tr.sigCapDeg }); va.push(m.tr.vitesse); loin.push(m.loin); } }
    for (const v of arrs) { const m = mesurer(banc, S, observer(vrai, S, v)); if (m) { caps.push({ capDeg: (m.tr.capDeg + 180) % 360, sigDeg: m.tr.sigCapDeg }); vr.push(m.tr.vitesse); } }
    const mA = med(va), mR = vr.length ? med(vr) : (mA * HYP.vRetour[0]) / HYP.vAller[0];
    const rB = Number.isFinite(mA) ? distanceAllerRetour({ dureeS: med(T), auNidS: HYP.auNidS, sigAuNidS: 10, vAller: mA, vRetour: mR, sigV: 0.07 })?.r ?? NaN : NaN;
    const rC = Number.isFinite(mA) ? med([...tAller.map((t) => distanceTrajet(t, mA, 0.07).r), ...(vr.length ? tRetour.map((t) => distanceTrajet(t, mR, 0.07).r) : [])]) : NaN;
    return { dir: directionNid(caps), suivis: caps.length, loin, vA: mA / vA - 1, vR: vr.length ? mR / vR - 1 : NaN, rB, rC, azErr: ecart(banc.azimutDeg, az), vergErr: (banc.vergenceMrad ?? 0) - (vrai.vergenceMrad ?? 0) };
  });
  return { mainDir, mainR, mes };
}

/* ---------- tableaux ---------- */
const N = Number(process.argv[2] ?? 200), DIST = Number(process.argv[3] ?? 400);
console.log('--- optique : caméra Global Shutter (1456 × 1088 points de 3,45 µm), écartement ' + HYP.baseM + ' m ---');
for (const c of CONFIGS) {
  const o = optique(c.f), ch = champDeg(o), b: Banc = { opt: o, baseM: HYP.baseM, azimutDeg: 0, siteDeg: 0 };
  const pd = portee(o, SURFACE_FRELON.face + 0.14 * SURFACE_FRELON.profil), pp = portee(o, SURFACE_FRELON.profil);
  console.log(`${c.nom.padEnd(6)} champ ${ch.l.toFixed(1)}° × ${ch.h.toFixed(1)}° ; un point = ${(angleParPoint(o) * 30000).toFixed(0)} mm à 30 m, ${(angleParPoint(o) * 100000).toFixed(0)} mm à 100 m ; ` +
    `portée de dos ${pd.toFixed(0)} m, de profil ${pp.toFixed(0)} m ; précision en profondeur ${precision(b, 30, HYP.sigPx).profondeurM.toFixed(2)} m à 30 m, ${precision(b, 100, HYP.sigPx).profondeurM.toFixed(2)} m à 100 m ` +
    `(en travers : ${(precision(b, 100, HYP.sigPx).traversM * 100).toFixed(1)} cm à 100 m)`);
}
console.log(`\n--- ${N} sites, nid à ${DIST} m, 10 départs et 10 arrivées par site ---`);
const mainDir: number[] = [], mainR: number[] = [];
const S = CONFIGS.map(() => ({ dir: [] as number[], disp: [] as number[], suivis: [] as number[], loin: [] as number[], vA: [] as number[], vR: [] as number[], rB: [] as number[], rC: [] as number[], az: [] as number[], vg: [] as number[], sig: [] as number[], rien: 0 }));
for (let i = 0; i < N; i++) {
  const capNid = 2 * Math.PI * alea(), a = appat(capNid, DIST);
  mainDir.push(a.mainDir); mainR.push(a.mainR - DIST);
  a.mes.forEach((m, j) => {
    const s = S[j];
    s.suivis.push(m.suivis); s.loin.push(...m.loin); s.az.push(m.azErr); s.vg.push(m.vergErr);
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
  console.log(`${c.nom.padEnd(6)}: vols suivis ${f1(s.suivis.reduce((a, b) => a + b, 0) / N)}/20, départs suivis jusqu'à ${f0(med(s.loin))} m de l'appât (1 sur 4 au-delà de ${f0(pct(s.loin, 0.75))} m), sites sans résultat ${s.rien}/${N}\n` +
    `        étalonnage sur le drone : azimut ${f1(med(abs(s.az)))}°, parallélisme ${(med(abs(s.vg)) * 1000).toFixed(0)} µrad\n` +
    `        direction du nid ${f1(med(abs(s.dir)))}° (8 sur 10 sous ${f1(pct(abs(s.dir), 0.8))}°), annoncée ± ${f1(med(s.sig))}°, dispersion d'un vol ${f1(med(s.disp))}°\n` +
    `        vitesse : aller ${f1(med(abs(s.vA)) * 100)} %, retour ${f1(med(abs(s.vR)) * 100)} %\n` +
    `        distance sans tag ${f0(med(abs(s.rB)))} m (8 sur 10 sous ${f0(pct(abs(s.rB), 0.8))} m), zone ${f1(boite(s.dir, s.rB))} ha ; avec le chrono du tag ${f0(med(abs(s.rC)))} m (8 sur 10 sous ${f0(pct(abs(s.rC), 0.8))} m), zone ${f1(boite(s.dir, s.rC))} ha`);
});

/* ---------- deux stations, versées dans l'estimation unique de l'appli ---------- */
{
  const lat0 = 45.05, lon0 = 3.88, kx = kxOf(lat0), err1: number[] = [], err2: number[] = [], j = 1;     // objectifs de 16 mm
  for (let i = 0; i < Math.min(N, 100); i++) {
    const capNid = 2 * Math.PI * alea(), nid = [DIST * Math.sin(capNid), DIST * Math.cos(capNid)];
    const b2 = [250 * Math.sin(capNid + Math.PI / 2), 250 * Math.cos(capNid + Math.PI / 2)], cap2 = Math.atan2(nid[0] - b2[0], nid[1] - b2[1]), d2 = Math.hypot(nid[0] - b2[0], nid[1] - b2[1]);
    const a1 = appat(capNid, DIST).mes[j], a2 = appat(cap2, d2).mes[j];
    if (!a1.dir || !a2.dir || !Number.isFinite(a1.rC) || !Number.isFinite(a2.rC)) continue;
    const ll = (p: number[]) => ({ lat: lat0 + p[1] / KY, lon: lon0 + p[0] / kx }), p1 = ll([0, 0]), p2 = ll(b2), n = ll(nid);
    const un = estFuse([versLigne(p1.lat, p1.lon, a1.dir)], [], [versAnneau(p1.lat, p1.lon, a1.rC, 0.07 * a1.rC)]);
    const deux = estFuse([versLigne(p1.lat, p1.lon, a1.dir), versLigne(p2.lat, p2.lon, a2.dir)], [], [versAnneau(p1.lat, p1.lon, a1.rC, 0.07 * a1.rC), versAnneau(p2.lat, p2.lon, a2.rC, 0.07 * a2.rC)]);
    if (un.ok) err1.push(distM(un.lat, un.lon, n.lat, n.lon));
    if (deux.ok) err2.push(distM(deux.lat, deux.lon, n.lat, n.lon));
  }
  console.log(`\n--- estimation unique de l'appli (calc/estim.ts), objectifs de 16 mm, chrono du tag ---\n` +
    `une station : nid à ${f0(med(err1))} m du vrai (8 sur 10 sous ${f0(pct(err1, 0.8))} m) ; deux stations à 250 m l'une de l'autre : ${f0(med(err2))} m (8 sur 10 sous ${f0(pct(err2, 0.8))} m)`);
}
console.log('\nhypothèses : ' + JSON.stringify(HYP));
