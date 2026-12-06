/**
 * Station stéréo (étude : docs/ETUDE_STEREO.md). Deux caméras parallèles sur une barre suivent en 3D les frelons qui
 * quittent l'appât ou y arrivent : direction du vol (donc du nid), pente, et surtout vitesse réelle, qui transforme
 * le temps d'aller-retour en distance sans vitesse supposée.
 * Ce module est la géométrie pure : projection, triangulation, ajustement d'un trajet, direction du nid sur plusieurs
 * trajets, distance par les vitesses mesurées, étalonnage du banc sur une cible de position connue (le drone).
 * Repère : est, nord, haut, en mètres, origine au milieu de la barre. Points de l'image comptés depuis le centre,
 * x vers la droite, y vers le haut.
 * Sans dépendance au téléphone (testé, simulé par scripts/sim_stereo.ts). Rien ici n'a encore tourné sur du matériel.
 */
import type { ELine, ERing } from './estim';

const R = Math.PI / 180;
export type V3 = [number, number, number];
const pt = (a: V3, b: V3) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const comb = (x: number, a: V3, y: number, b: V3, z: number, c: V3): V3 => [x * a[0] + y * b[0] + z * c[0], x * a[1] + y * b[1] + z * c[1], x * a[2] + y * b[2] + z * c[2]];

export type Optique = { focaleMm: number; pixelUm: number; largeurPx: number; hauteurPx: number };
/** Caméra Raspberry Pi Global Shutter (Sony IMX296) : 1456 × 1088 points de 3,45 µm, 60 images par seconde. */
export const CAPTEUR_GS = { pixelUm: 3.45, largeurPx: 1456, hauteurPx: 1088 };
/** Caméra OV9281 du kit Arducam à 4 caméras synchronisées : 1280 × 800 points de 3 µm, noir et blanc, obturateur global. */
export const CAPTEUR_OV9281 = { pixelUm: 3, largeurPx: 1280, hauteurPx: 800 };
export const optique = (focaleMm: number, capteur: { pixelUm: number; largeurPx: number; hauteurPx: number } = CAPTEUR_GS): Optique => ({ focaleMm, ...capteur });
/** Angle vu par un point de l'image, en radians. */
export const angleParPoint = (o: Optique) => o.pixelUm / 1000 / o.focaleMm;
export const champDeg = (o: Optique) => ({ l: (2 * Math.atan((o.largeurPx * angleParPoint(o)) / 2)) / R, h: (2 * Math.atan((o.hauteurPx * angleParPoint(o)) / 2)) / R });

/** Banc : deux caméras identiques écartées de baseM, axes parallèles pointés vers azimutDeg (0 = nord, sens des
 *  aiguilles) et levés de siteDeg. vergenceMrad : défaut de parallélisme (il s'ajoute à l'écart mesuré entre les deux
 *  images) ; 0,1 mrad fausse la distance de 1,1 % à 100 m pour 0,9 m d'écartement, d'où l'étalonnage. */
export type Banc = { opt: Optique; baseM: number; azimutDeg: number; siteDeg: number; vergenceMrad?: number };

/** Axe de visée, droite et haut de l'image. */
export function axes(b: Banc): { a: V3; r: V3; u: V3 } {
  const az = b.azimutDeg * R, s = b.siteDeg * R;
  return {
    a: [Math.sin(az) * Math.cos(s), Math.cos(az) * Math.cos(s), Math.sin(s)],
    r: [Math.cos(az), -Math.sin(az), 0],
    u: [-Math.sin(az) * Math.sin(s), -Math.cos(az) * Math.sin(s), Math.cos(s)],
  };
}

export type PointImage = { x: number; y: number };
/** Image d'un point par la caméra de gauche (cote −1) ou de droite (+1) ; null hors du champ. z : profondeur. */
export function projeter(b: Banc, p: V3, cote: -1 | 1): (PointImage & { z: number }) | null {
  const { a, r, u } = axes(b), k = angleParPoint(b.opt), m = (cote * b.baseM) / 2;
  const v: V3 = [p[0] - m * r[0], p[1] - m * r[1], p[2] - m * r[2]], z = pt(v, a);
  if (z < 0.5) return null;
  const x = pt(v, r) / z / k - (cote > 0 ? (b.vergenceMrad ?? 0) / 1000 / k : 0), y = pt(v, u) / z / k;
  if (Math.abs(x) > b.opt.largeurPx / 2 || Math.abs(y) > b.opt.hauteurPx / 2) return null;
  return { x, y, z };
}

/** Position d'un point vu aux endroits g (caméra gauche) et d (caméra droite) ; null au-delà de 2 km ou incohérent. */
export function trianguler(b: Banc, g: PointImage, d: PointImage): { p: V3; z: number } | null {
  const { a, r, u } = axes(b), k = angleParPoint(b.opt), dv = (b.vergenceMrad ?? 0) / 1000;
  const ecart = (g.x - d.x) * k - dv;
  if (ecart < b.baseM / 2000) return null;
  const z = b.baseM / ecart;
  return { p: comb(z * (((g.x + d.x) / 2) * k + dv / 2), r, z * ((g.y + d.y) / 2) * k, u, z, a), z };
}

/** Précision d'un point à la profondeur z pour sigPx point d'image d'erreur par caméra : en travers et en profondeur. */
export const precision = (b: Banc, z: number, sigPx = 0.35) => {
  const k = angleParPoint(b.opt);
  return { traversM: (z * k * sigPx) / Math.SQRT2, profondeurM: (z * z * k * sigPx * Math.SQRT2) / b.baseM };
};

/* ---------- visibilité d'un frelon sur fond de ciel (modèle) ---------- */
/** Surface sombre d'une ouvrière de 20 à 25 mm, en mm² : vue de face ou de dos, vue de profil. Estimations. */
export const SURFACE_FRELON = { face: 45, profil: 130 };
/** Part de lumière que l'insecte retire au point de l'image qui le voit (1 = point entièrement noir). flou : l'objectif
 *  étale un point sur environ deux points de l'image. */
export function contraste(o: Optique, distM: number, surfaceMm2: number, flou = 2): number {
  const cote = angleParPoint(o) * distM * 1000;                      // côté du carré vu par un point, en mm
  return Math.min(1, surfaceMm2 / (flou * cote * cote));
}
/** Distance où le contraste tombe à contrasteMin (0,075 = 5 fois un bruit de 1,5 %). */
export const portee = (o: Optique, surfaceMm2: number, contrasteMin = 0.075, flou = 2) => Math.sqrt(surfaceMm2 / (flou * contrasteMin)) / (angleParPoint(o) * 1000);

/* ---------- trajet ---------- */
/** prec : précision du point quand il ne vient pas du banc passé à ajusterTrajet (barre à deux paires de caméras). */
export type Point3D = { t: number; p: V3; z: number; prec?: { traversM: number; profondeurM: number } };
export type Trajet3D = {
  n: number; dureeS: number; longueurM: number; debut: V3; milieu: V3; fin: V3; v: V3;
  capDeg: number; sigCapDeg: number; penteDeg: number; vitesse: number; sigVitesse: number; ecartM: number;
};
/** Droite à vitesse constante ajustée sur les points d'un trajet (moindres carrés pondérés par la précision de chaque
 *  point, dans le repère du banc : la profondeur est bien moins précise que le travers). ecartVolM : le frelon ne vole
 *  pas droit au centimètre ; sans ce plancher, les points proches, mesurés au centimètre, décideraient seuls de la
 *  direction et le reste du suivi ne servirait à rien. null : moins de 8 points, moins de 0,5 s ou moins de 3 m.
 *  sigCapDeg : précision de mesure, écart du vol à la droite rapporté à sa longueur, et un terme en 1/√longueur
 *  (CAP_PAR_RACINE_M) : un vol suivi sur 100 m dit mieux où va le frelon qu'un vol suivi sur 15 m, même si les deux
 *  sont bien droits. Elle ne dit rien de l'écart entre ce vol et la direction du nid : voir directionNid. */
export const CAP_PAR_RACINE_M = 20;        // degrés × √mètres : 2° pour 100 m, 5° pour 16 m (à apprendre sur de vrais vols)
export function ajusterTrajet(b: Banc, pts: Point3D[], sigPx = 0.35, ecartVolM = 0.5): Trajet3D | null {
  const n = pts.length;
  if (n < 8 || pts[n - 1].t - pts[0].t < 0.5) return null;
  const { a, r, u } = axes(b), e: V3[] = [r, u, a];
  const droite = (c: number) => {
    let sw = 0, st = 0;
    const w = pts.map((q) => { const s = q.prec ?? precision(b, q.z, sigPx), x = c === 2 ? s.profondeurM : s.traversM; return 1 / (x * x + ecartVolM * ecartVolM); });
    pts.forEach((q, i) => { sw += w[i]; st += w[i] * q.t; });
    const tm = st / sw; let stt = 0, sc = 0, stc = 0;
    pts.forEach((q, i) => { const dt = q.t - tm, val = pt(q.p, e[c]); stt += w[i] * dt * dt; sc += w[i] * val; stc += w[i] * dt * val; });
    const c0 = sc / sw, v = stc / stt; let chi = 0;
    pts.forEach((q, i) => { const x = pt(q.p, e[c]) - c0 - v * (q.t - tm); chi += w[i] * x * x; });
    return { tm, c0, v, sv: Math.sqrt(Math.max(1, chi / (n - 2)) / stt) };
  };
  const D = [droite(0), droite(1), droite(2)];
  const a2 = (t: number): V3 => { const c = D.map((d) => d.c0 + d.v * (t - d.tm)); return comb(c[0], r, c[1], u, c[2], a); };
  const v = comb(D[0].v, r, D[1].v, u, D[2].v, a), vh = Math.hypot(v[0], v[1]), vit = Math.hypot(vh, v[2]);
  const debut = a2(pts[0].t), fin = a2(pts[n - 1].t), L = Math.hypot(fin[0] - debut[0], fin[1] - debut[1], fin[2] - debut[2]);
  if (L < 3 || vh < 0.3) return null;
  const cap = Math.atan2(v[0], v[1]), perp: V3 = [Math.cos(cap), -Math.sin(cap), 0], par: V3 = [v[0] / vit, v[1] / vit, v[2] / vit];
  const sig = (d: V3) => Math.sqrt(e.reduce((s, x, i) => s + (pt(d, x) * D[i].sv) ** 2, 0));
  let e2 = 0;
  for (const q of pts) { const m = a2(q.t); e2 += ((q.p[0] - m[0]) * perp[0] + (q.p[1] - m[1]) * perp[1]) ** 2; }
  const ecart = Math.sqrt(e2 / n);
  return {
    n, dureeS: pts[n - 1].t - pts[0].t, longueurM: L, debut, milieu: a2((pts[0].t + pts[n - 1].t) / 2), fin, v,
    capDeg: (cap / R + 360) % 360, sigCapDeg: Math.hypot(Math.hypot(sig(perp) / vh, ecart / L) / R, CAP_PAR_RACINE_M / Math.sqrt(L)), penteDeg: Math.atan2(v[2], vh) / R,
    vitesse: vit, sigVitesse: sig(par), ecartM: ecart,
  };
}

/* ---------- direction du nid sur plusieurs vols ---------- */
export type DirectionNid = { capDeg: number; sigDeg: number; n: number; ecartes: number; dispersionDeg: number };
/** Dispersion supposée d'un vol autour de la direction du nid tant qu'il y a moins de 3 vols pour la mesurer. */
export const DISPERSION_VOL_DEG = 8;
/** Direction du nid : moyenne des caps des départs et des caps inversés des arrivées. Un vol à plus de 30° de la
 *  moyenne est écarté (autre nid, frelon dérangé). La précision annoncée vient de la dispersion réelle des vols
 *  (jamais moins de plancherDeg : étalonnage du banc, détour commun à tous les vols). */
export function directionNid(vols: { capDeg: number; sigDeg: number }[], plancherDeg = 3): DirectionNid | null {
  if (!vols.length) return null;
  const w = vols.map((x) => 1 / Math.max(2, x.sigDeg) ** 2);
  let garde = vols.map(() => true), m = 0;
  for (let passe = 0; passe < 3; passe++) {
    let sx = 0, sy = 0;
    vols.forEach((x, i) => { if (garde[i]) { sx += w[i] * Math.cos(x.capDeg * R); sy += w[i] * Math.sin(x.capDeg * R); } });
    m = Math.atan2(sy, sx);
    if (passe < 2) { const g = vols.map((x) => Math.cos(x.capDeg * R - m) >= 0.866); if (g.some(Boolean)) garde = g; }
  }
  let sw = 0, s2 = 0, sw2 = 0, n = 0;
  vols.forEach((x, i) => {
    if (!garde[i]) return;
    const d = Math.atan2(Math.sin(x.capDeg * R - m), Math.cos(x.capDeg * R - m)) / R;
    sw += w[i]; sw2 += w[i] * w[i]; s2 += w[i] * d * d; n++;
  });
  const disp = n >= 3 ? Math.sqrt((s2 / sw) * (n / (n - 1))) : DISPERSION_VOL_DEG, nEff = (sw * sw) / sw2;
  return { capDeg: (m / R + 360) % 360, sigDeg: Math.max(plancherDeg, disp / Math.sqrt(nEff)), n, ecartes: vols.length - n, dispersionDeg: disp };
}

/** Plusieurs nids vus du même poste : les caps se rangent en groupes. Le groupe le plus fourni est isolé (vols à
 *  moins de demiLargeurDeg de son centre), sa direction calculée, puis on recommence avec les vols restants, tant
 *  qu'un groupe réunit au moins minVols vols et partVols des vols. La fenêtre s'élargit quand les vols du groupe sont
 *  très dispersés, et un petit groupe collé à un gros n'est pas compté comme un nid (c'est la queue de sa dispersion). isoles : vols sans groupe (insecte de passage, frelon dérangé). En simulation (scripts/sim_stereo.ts), deux nids écartés de 30° ou plus sortent en deux groupes plus
 *  de 8 fois sur 10 ; plus serrés, ils se confondent souvent. */
export function directionsNids(vols: { capDeg: number; sigDeg: number }[], demiLargeurDeg = 18, minVols = 4, partVols = 0.15, plancherDeg = 3): { nids: DirectionNid[]; isoles: number } {
  const ec = (a: number, b: number) => Math.abs(Math.atan2(Math.sin((a - b) * R), Math.cos((a - b) * R))) / R;
  const seuil = Math.max(minVols, Math.ceil(partVols * vols.length)), nids: DirectionNid[] = [];
  let reste = [...vols], isoles = 0;
  while (reste.length >= seuil) {
    let centre = 0, mieux = 0;
    for (const x of reste) { const n = reste.filter((y) => ec(y.capDeg, x.capDeg) <= demiLargeurDeg / 1.5).length; if (n > mieux) { mieux = n; centre = x.capDeg; } }
    for (let k = 0; k < 3; k++) {
      let sx = 0, sy = 0;
      for (const y of reste) if (ec(y.capDeg, centre) <= demiLargeurDeg) { sx += Math.cos(y.capDeg * R); sy += Math.sin(y.capDeg * R); }
      if (sx || sy) centre = Math.atan2(sy, sx) / R;
    }
    let large = demiLargeurDeg, groupe = reste.filter((y) => ec(y.capDeg, centre) <= large);
    if (groupe.length < seuil) break;
    // des vols très dispersés débordent de la fenêtre : on l'élargit (jusqu'à 40°) pour ne pas prendre le
    // débordement pour un autre nid. Deux nids plus serrés que cela ne se séparent alors plus, ce qui est honnête.
    const d0 = directionNid(groupe, plancherDeg);
    if (d0 && 2.9 * d0.dispersionDeg > large) {
      large = Math.min(40, 2.9 * d0.dispersionDeg); centre = d0.capDeg;
      groupe = reste.filter((y) => ec(y.capDeg, centre) <= large);
    }
    const d = directionNid(groupe, plancherDeg);
    reste = reste.filter((y) => ec(y.capDeg, centre) > large);
    // un petit groupe collé à un gros (moins du tiers de ses vols, à moins de 2,5 demi-largeurs) est sa queue, pas un nid
    if (d && !nids.some((m) => ec(m.capDeg, d.capDeg) < 2.5 * large && d.n * 3 < m.n)) nids.push(d);
    else if (d) isoles += d.n;
  }
  return { nids, isoles: isoles + reste.length };
}

/* ---------- distance par les vitesses mesurées ---------- */
/** Aller-retour T = d / vAller + d / vRetour + séjour au nid. vAller : frelon chargé, de l'appât au nid ; vRetour : du
 *  nid à l'appât. sigV : erreur relative sur les vitesses (mesure, et vitesse en route différente de celle mesurée
 *  près de l'appât) ; sigAuNidS : incertitude sur le séjour. null si les valeurs ne tiennent pas debout. */
export function distanceAllerRetour(o: { dureeS: number; auNidS: number; sigAuNidS: number; vAller: number; vRetour: number; sigV: number }): { r: number; sig: number } | null {
  const vol = o.dureeS - o.auNidS;
  if (!(vol > 5) || !(o.vAller > 0.5) || !(o.vRetour > 0.5)) return null;
  const parS = 1 / (1 / o.vAller + 1 / o.vRetour), r = vol * parS;      // mètres de distance par seconde de vol
  return { r, sig: Math.hypot(r * o.sigV, o.sigAuNidS * parS) };
}
/** Avec le chrono du tag (firmware 5) : la durée d'un seul trajet suffit, le séjour au nid ne compte plus. */
export const distanceTrajet = (dureeS: number, vitesse: number, sigV: number, sigDureeS = 3) => ({ r: dureeS * vitesse, sig: Math.hypot(dureeS * vitesse * sigV, sigDureeS * vitesse) });

/* ---------- étalonnage du banc sur une cible de position connue ---------- */
export type Reperage = { g: PointImage; d: PointImage; vrai: V3 };
/** Corrige l'azimut, le site et le parallélisme du banc d'après une cible vue par les deux caméras à des positions
 *  connues (le drone, d'après sa télémétrie, décollé du pied de la barre). Au moins 5 repérages, de préférence entre
 *  50 et 200 m. ecartDeg : écart restant en azimut. */
export function etalonnerSurCible(b: Banc, reps: Reperage[]): { banc: Banc; ecartDeg: number; n: number } | null {
  if (reps.length < 5) return null;
  const k = angleParPoint(b.opt), { a, r, u } = axes(b);
  let sx = 0, sy = 0, ds = 0;
  const dAz: number[] = [];
  for (const q of reps) {
    const dir = comb((q.g.x + q.d.x) / 2 * k, r, (q.g.y + q.d.y) / 2 * k, u, 1, a);
    const azM = Math.atan2(dir[0], dir[1]), elM = Math.atan2(dir[2], Math.hypot(dir[0], dir[1]));
    const azV = Math.atan2(q.vrai[0], q.vrai[1]), elV = Math.atan2(q.vrai[2], Math.hypot(q.vrai[0], q.vrai[1]));
    dAz.push(azV - azM); sx += Math.cos(azV - azM); sy += Math.sin(azV - azM); ds += elV - elM;
  }
  const corr = Math.atan2(sy, sx);
  const nb: Banc = { ...b, azimutDeg: (b.azimutDeg + corr / R + 360) % 360, siteDeg: b.siteDeg + ds / reps.length / R };
  const a2 = axes(nb).a;
  let dv = 0;
  for (const q of reps) dv += (q.g.x - q.d.x) * k - b.baseM / Math.max(1, pt(q.vrai, a2));
  nb.vergenceMrad = (dv / reps.length) * 1000;
  const ecart = Math.sqrt(dAz.reduce((s, x) => s + Math.atan2(Math.sin(x - corr), Math.cos(x - corr)) ** 2, 0) / reps.length) / R;
  return { banc: nb, ecartDeg: ecart, n: reps.length };
}

/* ---------- vers l'estimation unique de l'appli (calc/estim.ts) ---------- */
/** Relèvement tiré de la direction du nid mesurée par une station posée en (lat, lon). */
export const versLigne = (lat: number, lon: number, d: DirectionNid): ELine => ({ lat, lon, deg: d.capDeg, sigDeg: d.sigDeg, w: 1 });
/** Anneau de distance autour de l'appât. */
export const versAnneau = (lat: number, lon: number, r: number, sig: number): ERing => ({ lat, lon, r, sig: Math.max(10, sig), w: 1 });
