/**
 * Poursuite au téléobjectif : la barre suit le frelon en vol (docs/ETUDE_POURSUITE.md).
 *   npx tsx scripts/sim_poursuite.ts [nombre de sites] [distance du nid en m]
 * Même modèle de vol et d'image que sim_stereo.ts : vitesses du radar harmonique, le reste SUPPOSÉ (HYP). Le mât porte
 * la paire grand champ (2,8 mm, écartée de 0,5 m) et la paire longue focale (écartée de 0,9 m), montée 13,5° plus bas.
 *   - barre fixe : pointée vers le couloir de vol à 3° près, comme dans le dossier ;
 *   - poursuite : le plateau (azimut) et un axe de site suivent le frelon dès qu'une paire le voit, à vitesse limitée ;
 *     les arrivées sont attendues dans l'axe du couloir, la barre baissée vers l'horizon.
 * Deux façons de placer le nid, avec l'anneau de distance du chrono du tag, par l'estimation unique de l'appli :
 *   A. la direction moyenne des vols, tirée depuis l'appât (directionNid) : la méthode du dossier ;
 *   B. les rayons de fin de trajet des départs (rayonDeFin) : position et cap du frelon au bout du suivi.
 * Résultat (300 sites) : la poursuite double la distance de suivi en terrain dégagé (88 m → 171-176 m) mais ne change
 * presque rien à la position du nid (22 m → 20-21 m à 400 m) ; B ne fait pas mieux que A.
 * HYP='{"horizonDeg":6}' pour des arbres jusqu'à 6° au-dessus de l'horizon.
 */
import {
  ajusterTrajet, contraste, directionNid, optique, precision, projeter, trianguler, versAnneau, versLigne,
  CAPTEUR_GS, CAPTEUR_OV9281, DISPERSION_VOL_DEG, SURFACE_FRELON, type Banc, type Point3D, type V3,
} from '../src/calc/stereo';
import { estFuse, type ELine } from '../src/calc/estim';
import { KY, distM, kxOf } from '../src/calc/geo';

const R = Math.PI / 180;
const HYP = {
  vAller: [4.06, 1.34], vRetour: [6.66, 2.31],
  biaisSiteDeg: 3, biaisVolDeg: 6, zigzagDeg: 10, zigzagS: 1.5, hauteur: [4, 12],
  bruit: 0.015, seuil: 5, horizonDeg: 2.5, sigPx: 0.3,
  viserDeg: 3,                                   // la barre attend dans l'axe du couloir, à 3° près
  decalageDeg: 13.5,                             // la paire grand champ regarde 13,5° plus haut que les longues focales
  vitesseAzDegS: 60, vitesseSiteDegS: 30,        // plateau lent du dossier ; axe de site
  tremblementDeg: 0.1,                           // la barre ne s'arrête jamais exactement où on veut
  etalAzDeg: 0.5, etalVergenceMrad: 0.1,         // ce qui reste après l'étalonnage sur le drone
  anneau: 0.045,                                 // distance par le chrono du tag (sim_stereo : 12 m en médiane à 400 m)
  rayonM: 60,                                    // longueur du tronçon de fin
  ...JSON.parse(process.env.HYP ?? '{}'),
};
let g = 20261205;
const alea = () => { g = (g + 0x6d2b79f5) >>> 0; let t = g; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const gauss = () => Math.sqrt(-2 * Math.log(alea() + 1e-12)) * Math.cos(2 * Math.PI * alea());
const graine = (site: number, objet: string) => { let h = Math.imul(site + 1, 0x9e3779b1) >>> 0; for (let i = 0; i < objet.length; i++) h = Math.imul(h ^ objet.charCodeAt(i), 0x01000193) >>> 0; g = h; };
const borne = (x: number, a: number, b: number) => Math.min(b, Math.max(a, x));
const med = (v: number[]) => { const s = v.filter(Number.isFinite).sort((a, b) => a - b); return s.length ? s[Math.floor(s.length / 2)] : NaN; };
const pct = (v: number[], p: number) => { const s = v.filter(Number.isFinite).sort((a, b) => a - b); return s.length ? s[Math.min(s.length - 1, Math.floor(s.length * p))] : NaN; };
const ecart = (a: number, b: number) => Math.atan2(Math.sin((a - b) * R), Math.cos((a - b) * R)) / R;

/* ---------- vols : le modèle de sim_stereo.ts (origine au sol sous l'appât) ---------- */
type Ech = { t: number; p: V3; v: V3 };
const DT = 1 / 60;
function depart(capNid: number, D: number, biais: number, vC: number, hC: number): Ech[] {
  const out: Ech[] = [], nid = [D * Math.sin(capNid), D * Math.cos(capNid)], limite = D - 15;
  const t1 = 1.5 + 2.5 * alea(), r1 = 1 + 1.5 * alea(), om = (alea() < 0.5 ? -1 : 1) * (2 + alea()), ph = 2 * Math.PI * alea(), h1 = 1.5 + 1.5 * alea();
  let t = 0, x = 0, y = 0, h = 1;
  for (; t < t1; t += DT) {
    const f = t / t1, nx = r1 * f * Math.cos(ph + om * t), ny = r1 * f * Math.sin(ph + om * t), nh = 1 + (h1 - 1) * f;
    out.push({ t, p: [nx, ny, nh], v: [(nx - x) / DT, (ny - y) / DT, (nh - h) / DT] }); x = nx; y = ny; h = nh;
  }
  let w = HYP.zigzagDeg * R * gauss();
  while (Math.hypot(x, y) < limite && t < 400) {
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
  let x = 260 * Math.sin(a0), y = 260 * Math.cos(a0), h = hC, t = 0, w = HYP.zigzagDeg * R * gauss();
  while (Math.hypot(x, y) > 1 && t < 250) {
    const d = Math.hypot(x, y), cap = Math.atan2(-x, -y) + w * Math.min(1, d / 15), vit = d > 12 ? vC : Math.max(1, (vC * d) / 12);
    const cible = d > 30 ? hC : 1 + ((hC - 1) * d) / 30, vh = borne((cible - h) / 0.5, -3, 3), vx = vit * Math.sin(cap), vy = vit * Math.cos(cap);
    x += vx * DT; y += vy * DT; h += vh * DT; t += DT;
    w += (-w * DT) / HYP.zigzagS + HYP.zigzagDeg * R * Math.sqrt((2 * DT) / HYP.zigzagS) * gauss();
    out.push({ t, p: [x, y, h], v: [vx, vy, vh] });
  }
  return out;
}

/* ---------- la barre regarde un vol ---------- */
type Cfg = { nom: string; f: number; capteur: typeof CAPTEUR_GS; poursuite: boolean };
const CONFIGS: Cfg[] = [
  { nom: 'barre fixe, 12 mm (mât du dossier)', f: 12, capteur: CAPTEUR_OV9281, poursuite: false },
  { nom: 'poursuite, 12 mm', f: 12, capteur: CAPTEUR_OV9281, poursuite: true },
  { nom: 'poursuite, 25 mm', f: 25, capteur: CAPTEUR_OV9281, poursuite: true },
  { nom: 'poursuite, 50 mm sur Global Shutter', f: 50, capteur: CAPTEUR_GS, poursuite: true },
];
const LARGE = optique(2.8, CAPTEUR_OV9281);
type Pt = Point3D & { d: number };
type Restes = { az: number; verg: number[]; dVerg: number[] };
/** Points 3D d'un vol, une image sur deux (30 par seconde). La barre attend en az0 ; en poursuite elle va vers le
 *  frelon tant qu'une paire l'a vu depuis moins de 1,5 s. Le banc qui sert à trianguler est celui de l'étalonnage. */
function suivre(cfg: Cfg, vol: Ech[], az0: number, arriveeVol: boolean, rst: Restes): Pt[] {
  const tele = optique(cfg.f, cfg.capteur), pts: Pt[] = [], pas = 2 * DT;
  let az = az0, site = arriveeVol ? 4 : 6.5, vu = -1e9;
  for (let i = 0; i < vol.length; i += 2) {
    const e = vol[i], p: V3 = [e.p[0], e.p[1], e.p[2] - 0.4], dist = Math.hypot(p[0], p[1], p[2]);
    const azC = Math.atan2(p[0], p[1]) / R, siteC = Math.asin(p[2] / dist) / R;
    if (cfg.poursuite && e.t - vu < 1.5) {
      az += borne(ecart(azC, az), -HYP.vitesseAzDegS * pas, HYP.vitesseAzDegS * pas);
      site += borne(borne(siteC, -1, 40) - site, -HYP.vitesseSiteDegS * pas, HYP.vitesseSiteDegS * pas);
    }
    if (siteC < HYP.horizonDeg) continue;                                              // sous l'horizon : pas de fond de ciel
    const vn = Math.hypot(e.v[0], e.v[1], e.v[2]) || 1, c = Math.min(1, Math.abs(p[0] * e.v[0] + p[1] * e.v[1] + p[2] * e.v[2]) / (dist * vn));
    const surface = SURFACE_FRELON.face * c + SURFACE_FRELON.profil * Math.sqrt(1 - c * c);
    for (let k = 0; k < 2; k++) {
      const opt = k ? tele : LARGE, vrai: Banc = { opt, baseM: k ? 0.9 : 0.5, azimutDeg: az + HYP.tremblementDeg * gauss(), siteDeg: site + (k ? 0 : HYP.decalageDeg) + HYP.tremblementDeg * gauss(), vergenceMrad: rst.verg[k] };
      const a = projeter(vrai, p, -1), b = projeter(vrai, p, 1);
      if (!a || !b) continue;
      const snr = contraste(opt, dist, surface) / HYP.bruit;
      if (snr + gauss() < HYP.seuil || snr + gauss() < HYP.seuil) continue;            // chaque caméra doit le voir
      vu = e.t;
      const s = HYP.sigPx * (1 + 4 / snr), n = () => s * gauss();
      const est: Banc = { ...vrai, azimutDeg: vrai.azimutDeg + rst.az, vergenceMrad: rst.verg[k] - rst.dVerg[k] };
      const q = trianguler(est, { x: a.x + n(), y: a.y + n() }, { x: b.x + n(), y: b.y + n() });
      if (!q) continue;
      const d = Math.hypot(q.p[0], q.p[1]);
      if (d >= 12) pts.push({ t: e.t, p: q.p, z: q.z, d, prec: precision(est, q.z, HYP.sigPx) });
    }
  }
  return pts;
}
/** Plus long morceau sans trou de plus d'une seconde, et le banc moyen qui sert à l'ajuster. */
function morceau(cfg: Cfg, pts: Pt[]): { best: Pt[]; banc: Banc } | null {
  pts.sort((a, b) => a.t - b.t);
  let cour: Pt[] = [], best: Pt[] = [];
  for (const q of pts) { if (cour.length && q.t - cour[cour.length - 1].t > 1) { if (cour.length > best.length) best = cour; cour = []; } cour.push(q); }
  if (cour.length > best.length) best = cour;
  if (best.length < 15) return null;
  let sx = 0, sy = 0; for (const q of best) { sx += q.p[0]; sy += q.p[1]; }
  return { best, banc: { opt: optique(cfg.f, cfg.capteur), baseM: 0.9, azimutDeg: Math.atan2(sx, sy) / R, siteDeg: 5 } };
}

/* ---------- méthode B : le bout d'un long suivi ---------- */
type Rayon = { p: V3; capDeg: number; sigDeg: number; longueurM: number };
/** Rayon de fin de trajet : les `longueurM` derniers mètres suivis d'un départ, ajustés. p : milieu du tronçon dans le
 *  repère du banc (est, nord, haut). L'idée : le frelon corrige sa route en chemin, donc la fin d'un long suivi devrait
 *  mieux dire où est le nid que la droite tirée depuis l'appât. La simulation ne le confirme pas : la fonction reste
 *  ici, elle n'entre pas dans l'appli. */
function rayonDeFin(b: Banc, pts: Point3D[], longueurM: number, sigPx: number): Rayon | null {
  if (pts.length < 8) return null;
  const bout = pts[pts.length - 1].p, tr = ajusterTrajet(b, pts.filter((q) => Math.hypot(q.p[0] - bout[0], q.p[1] - bout[1]) <= longueurM), sigPx);
  return tr && tr.longueurM >= longueurM / 3 ? { p: tr.milieu, capDeg: tr.capDeg, sigDeg: tr.sigCapDeg, longueurM: tr.longueurM } : null;
}
/** Relèvement ancré au bout du suivi ; (lat, lon) : position du banc. La dispersion des vols s'y ajoute. */
const versRayon = (lat: number, lon: number, r: Rayon): ELine => ({ lat: lat + r.p[1] / KY, lon: lon + r.p[0] / kxOf(lat), deg: r.capDeg, sigDeg: Math.hypot(r.sigDeg, DISPERSION_VOL_DEG), w: 1 });

/* ---------- un site ---------- */
const lat0 = 45.05, lon0 = 3.88, kx = kxOf(lat0);
type Site = { capNid: number; parCfg: { loin: number[]; suivis: number; caps: { capDeg: number; sigDeg: number; depart: boolean }[]; rayons: Rayon[] }[]; rC: number };
function site(i: number, D: number): Site {
  graine(i, 'vols');
  const capNid = 2 * Math.PI * alea(), biaisSite = HYP.biaisSiteDeg * R * gauss();
  const vA = borne(HYP.vAller[0] + HYP.vAller[1] * gauss(), 1.8, 8), vR = borne(HYP.vRetour[0] + HYP.vRetour[1] * gauss(), 2.5, 12);
  const h = () => HYP.hauteur[0] + (HYP.hauteur[1] - HYP.hauteur[0]) * alea(), deps: Ech[][] = [], arrs: Ech[][] = [];
  for (let k = 0; k < 10; k++) {
    deps.push(depart(capNid, D, biaisSite + HYP.biaisVolDeg * R * gauss(), vA * (1 + 0.05 * gauss()), h()));
    arrs.push(arrivee(capNid, biaisSite + HYP.biaisVolDeg * R * gauss(), vR * (1 + 0.05 * gauss()), h()));
  }
  const rC = D * (1 + HYP.anneau * gauss());
  const parCfg = CONFIGS.map((cfg) => {
    graine(i, cfg.nom);
    const az0 = capNid / R + HYP.viserDeg * gauss();
    const rst: Restes = { az: HYP.etalAzDeg * gauss(), verg: [0.3 * gauss(), 0.3 * gauss()], dVerg: [HYP.etalVergenceMrad * gauss(), HYP.etalVergenceMrad * gauss()] };
    const r = { loin: [] as number[], suivis: 0, caps: [] as { capDeg: number; sigDeg: number; depart: boolean }[], rayons: [] as Rayon[] };
    for (let k = 0; k < 10; k++) {
      for (const dep of [true, false]) {
        const m = morceau(cfg, suivre(cfg, dep ? deps[k] : arrs[k], az0, !dep, rst));
        const tr = m ? ajusterTrajet(m.banc, m.best, HYP.sigPx) : null;
        if (!m || !tr || tr.longueurM < 8) continue;
        r.suivis++;
        r.caps.push({ capDeg: dep ? tr.capDeg : (tr.capDeg + 180) % 360, sigDeg: tr.sigCapDeg, depart: dep });
        if (dep) { r.loin.push(Math.max(...m.best.map((x) => x.d))); const ry = rayonDeFin(m.banc, m.best, HYP.rayonM, HYP.sigPx); if (ry) r.rayons.push(ry); }
      }
    }
    return r;
  });
  return { capNid, parCfg, rC };
}
/** Erreur de position du nid (m) : méthode A (direction depuis l'appât) et B (rayons de fin), avec les n premiers
 *  départs ; la et lb : la part de cette erreur en travers de la direction du nid. */
function erreurs(s: Site, j: number, D: number, n: number): { a: number; b: number; la: number; lb: number } {
  const c = s.parCfg[j], nid = { lat: lat0 + (D * Math.cos(s.capNid)) / KY, lon: lon0 + (D * Math.sin(s.capNid)) / kx }, anneau = [versAnneau(lat0, lon0, s.rC, 0.07 * s.rC)];
  let nd = 0, na = 0; const caps = c.caps.filter((x) => (x.depart ? nd++ < n : na++ < n));
  const dir = directionNid(caps), fa = dir && dir.n >= 3 ? estFuse([versLigne(lat0, lon0, dir)], [], anneau) : null;
  const ry = c.rayons.slice(0, n), fb = ry.length >= 3 ? estFuse(ry.map((x) => versRayon(lat0, lon0, x)), [], anneau) : null;
  const travers = (f: { lat: number; lon: number }) => Math.abs((f.lon - lon0) * kx * Math.cos(s.capNid) - (f.lat - lat0) * KY * Math.sin(s.capNid));
  return { a: fa?.ok ? distM(fa.lat, fa.lon, nid.lat, nid.lon) : NaN, b: fb?.ok ? distM(fb.lat, fb.lon, nid.lat, nid.lon) : NaN, la: fa?.ok ? travers(fa) : NaN, lb: fb?.ok ? travers(fb) : NaN };
}

const N = Number(process.argv[2] ?? 200), DIST = Number(process.argv[3] ?? 400), f0 = (x: number) => (Number.isFinite(x) ? x.toFixed(0) : '—');
console.log(`--- ${N} sites, nid à ${DIST} m, 10 départs et 10 arrivées, fond de ciel au-dessus de ${HYP.horizonDeg}° ; erreur sur la position du nid, médiane (8 fois sur 10 sous) ---`);
const sites = Array.from({ length: N }, (_, i) => site(i, DIST));
CONFIGS.forEach((cfg, j) => {
  const loin = sites.flatMap((s) => s.parCfg[j].loin), o = optique(cfg.f, cfg.capteur);
  const ligne = (n: number) => { const e = sites.map((s) => erreurs(s, j, DIST, n)), a = e.map((x) => x.a), b = e.map((x) => x.b), nb = (v: number[]) => v.filter(Number.isFinite).length;
    return `   ${String(n).padStart(2)} départs : A depuis l'appât ${f0(med(a))} m (${f0(pct(a, 0.8))} m), dont ${f0(med(e.map((x) => x.la)))} m en travers, ${nb(a)}/${N} sites ; B rayons de fin ${f0(med(b))} m (${f0(pct(b, 0.8))} m), dont ${f0(med(e.map((x) => x.lb)))} m en travers, ${nb(b)}/${N} sites`; };
  console.log(`${cfg.nom} (champ ${(2 * Math.atan((o.largeurPx * o.pixelUm) / 2000 / o.focaleMm) / R).toFixed(1)}°) : ${(sites.reduce((a, s) => a + s.parCfg[j].suivis, 0) / N).toFixed(1)} vols suivis sur 20 ; départs suivis jusqu'à ${f0(med(loin))} m (1 sur 4 au-delà de ${f0(pct(loin, 0.75))} m, 1 sur 10 au-delà de ${f0(pct(loin, 0.9))} m)\n${[3, 5, 10].map(ligne).join('\n')}`);
});
console.log('\nhypothèses : ' + JSON.stringify(HYP));
