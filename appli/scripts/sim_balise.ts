/**
 * Simulation de la balise d'appât (docs/BALISE_APPAT.md) : un pot à mèche, une caméra dessus pour le chrono, et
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
 * HYP='{"porteM":50}' ajoute une porte de vitesse à 50 m : un second œil (ou un téléphone, "porteType":"telephone")
 * qui date le passage de chaque frelon au-dessus de lui. La distance du nid ne repose plus sur une vitesse supposée.
 * "porte2M":100 en ajoute une seconde : la vitesse est prise entre les deux, en plein vol. "demarrageS" et "freinageM"
 * règlent ce que le frelon met à prendre sa vitesse et à la perdre : c'est ce qui fausse une porte seule.
 * HYP='{"etalonne":true}' remplace la règle des vitesses moyennes par une règle apprise sur des nids trouvés.
 * HYP='{"lunetteMm":16}' ajoute une « lunette » : une seconde caméra à focale plus longue (un zoom), fixe, visée à la
 * main dans la direction que l'œil a trouvée sur les dix premiers départs. Elle voit plus loin, dans une fenêtre.
 * "lunetteSuit":true la fait suivre le frelon (deux axes motorisés) : plus de limite de champ, c'est la borne haute.
 * HYP='{"erranceDeg":40}' fait errer le frelon à la sortie de sa boucle : il ne prend son cap qu'au bout de quinze à
 * trente mètres. C'est le cas où un œil qui porte à 11 m ne suffit plus.
 * HYP='{"lunetteMm":5,"lunetteZoomMm":50}' remplace la lunette par un objectif à zoom motorisé, large au départ et serré
 * quand le frelon s'éloigne. Zoom supposé parfait : c'est une borne haute.
 * "lunettePivot":true la pose sur un seul axe motorisé : à chaque départ elle se tourne vers le cap que l'œil annonce.
 * NIDS='[0,60]' met plusieurs nids autour du même pot, écartés de tant de degrés : les départs se mêlent, et l'on
 * regarde si la balise retrouve chaque direction (NDEP=30 départs vers chacun).
 * HYP='{"detourM":30}' rend local le détour commun à tous les vols d'un site : il s'efface en 30 m au lieu de durer
 * tout le trajet. C'est le cas où suivre le frelon plus loin améliore vraiment la direction.
 * TRACE=1 n'écrit que douze départs tels que l'œil les voit, en JSON (SITE=n pour changer de site) : c'est la matière
 * de la figure `materiel/balise/plans/suivi_oeil.png` (plans_balise.py suivi), à ranger dans plans/trace_oeil.json.
 */
import { angleParPoint, champDeg, contraste, directionNid, directionsNids, portee, versAnneau, versLigne, SURFACE_FRELON, type DirectionNid, type Optique, type V3 } from '../src/calc/stereo';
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
  demarrageS: 1.5,      // temps que met le frelon à prendre sa vitesse de route après sa boucle
  // errance : le frelon ne prend pas son cap dès la sortie de sa boucle. Son zigzag vaut erranceDeg au départ et retombe à
  // zigzagDeg avec la distance (échelle erranceM). 0 = pas d'errance (hypothèse de base).
  erranceDeg: 0, erranceM: 15,
  // détour local : le détour commun à tous les vols d'un site (biaisSiteDeg) s'efface avec la distance à l'appât, sur
  // detourM mètres (un obstacle près du rucher). 0 = il dure tout le trajet (hypothèse de base). Départs seulement.
  detourM: 0,
  freinageM: 12,        // distance de l'appât à partir de laquelle le frelon qui arrive ralentit
  // image
  bruit: 0.015, seuil: 5, horizonDeg: 2.5, sigPx: 0.4, ips: 10,
  tacheMinPx: 4, tailleRel: 0.2,   // distance tirée de la taille de la tache : possible au-dessus de 4 points, à 20 % près
  nordDeg: 1,           // erreur sur le nord de la balise (recalage sur le soleil)
  // méthode à la main : distance où l'œil perd le frelon (Lioy et al. 2021 : 32 ± 16 m aux jumelles), erreur de lecture
  oeilM: [32, 16], lectureDeg: 5,
  // chrono : erreur relative annoncée sur la distance quand la vitesse est supposée (un frelon), plancher à plusieurs
  sigChrono: 0.3, sigChronoMin: 0.12,
  // etalonne : la règle « tant de mètres par seconde d'absence » a été apprise sur des nids déjà trouvés, au lieu d'être
  // déduite des vitesses moyennes. Les deux diffèrent : un frelon lent pèse plus dans les durées qu'un frelon rapide.
  etalonne: false,
  // porte de vitesse : un second œil posé à porteM de l'appât, sur la direction trouvée par la balise (0 = pas de porte).
  // Elle date le passage de chaque frelon : la vitesse de route est mesurée au lieu d'être supposée.
  porteM: 0, porteHautM: 1, porteType: 'oeil',   // 'oeil' : le même œil que la balise ; 'telephone' : un téléphone posé au sol, vidéo 4K
  porte2M: 0,           // seconde porte plus loin sur la même ligne : la vitesse est prise ENTRE les deux portes, en plein vol de route
  portePoseM: 2,        // écart de pose de la porte par rapport à la ligne visée
  porteConnueM: 0.5,    // position de la porte connue à 0,5 m près (décamètre ; azimut relevé par l'œil de la balise sur un repère lumineux)
  porteHauteurM: 6,     // hauteur de vol supposée au-dessus de la porte quand la taille de la tache ne donne pas la distance
  sigPorte: 0.08,       // erreur relative annoncée sur la distance quand les vitesses sont mesurées
  // lunette : une seconde caméra à focale plus longue sur la balise (un « zoom »), fixe, visée à la main dans la direction
  // que l'œil a trouvée sur les premiers départs (0 = pas de lunette). Par défaut le capteur de la caméra HQ.
  lunetteMm: 0, lunettePixelUm: 1.55, lunettePx: [4056, 3040], lunetteFlou: 3,
  lunetteApres: 10,     // départs suivis par l'œil seul avant de viser la lunette
  lunetteViseeDeg: 3,   // erreur de visée à la main
  lunetteRefDeg: 1,     // erreur sur l'azimut de la lunette par rapport à celui de l'œil (index gradué), commune à tous les vols
  lunetteSuit: false,   // true : la lunette suit le frelon sur deux axes motorisés, sans limite de champ (borne haute)
  lunettePivot: false,  // true : la lunette pivote sur un axe motorisé ; à chaque départ elle se tourne vers le cap annoncé par l'œil
  lunetteSeule: false,  // true : dès que la lunette a mesuré 8 vols, la direction ne vient plus que d'elle (l'œil ne sert qu'à viser)
  // objectif à zoom motorisé : la focale va de lunetteMm (au plus large) à lunetteZoomMm, et se règle à chaque image sur la
  // plus longue qui garde le frelon dans les 7/10 du champ. Zoom supposé parfait (ni retard, ni axe qui bouge) : borne haute.
  lunetteZoomMm: 0,
  lunettePerteZoom: 0.2, // part des images perdues pendant que le zoom bouge
  limiteM: 0,            // > 0 : distance jusqu'où les vols sont simulés (sinon 95 m, ou la portée de la lunette, 320 m au plus)
  ...JSON.parse(process.env.HYP ?? '{}'),
};
const LUNETTE: Oeil | null = HYP.lunetteMm > 0 ? { nom: HYP.lunetteZoomMm > 0 ? `lunette à zoom motorisé de ${HYP.lunetteMm} à ${HYP.lunetteZoomMm} mm` : `lunette de ${HYP.lunetteMm} mm`, opt: { focaleMm: HYP.lunetteMm, pixelUm: HYP.lunettePixelUm, largeurPx: HYP.lunettePx[0], hauteurPx: HYP.lunettePx[1] }, flou: HYP.lunetteFlou } : null;
/** Distance où la lunette perd le frelon sur fond de ciel : vu de dos, vu de profil. */
const PORTEE_LUNETTE = LUNETTE ? [SURFACE_FRELON.face + 0.14 * SURFACE_FRELON.profil, SURFACE_FRELON.profil].map((s) => portee({ ...LUNETTE.opt, focaleMm: Math.max(HYP.lunetteMm, HYP.lunetteZoomMm) }, s, HYP.seuil * HYP.bruit, LUNETTE.flou)) : [0, 0];
// on ne simule que le voisinage de l'appât (et des portes ; avec une lunette, jusqu'où elle porte)
const LIMITE = HYP.limiteM > 0 ? HYP.limiteM : Math.max(95, Math.max(HYP.porteM, HYP.porte2M) + 45, LUNETTE ? Math.min(320, PORTEE_LUNETTE[1] + 15) : 0);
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
function depart(capNid: number, D: number, biais: number, vC: number, hC: number, vent: [number, number], site = 0): Ech[] {
  const out: Ech[] = [], nid = [D * Math.sin(capNid), D * Math.cos(capNid)], lim = Math.min(LIMITE, D - 10), tMax = LUNETTE ? Math.max(90, LIMITE) : 90;
  const t1 = 1.5 + 2.5 * alea(), r1 = 1 + 1.5 * alea(), om = (alea() < 0.5 ? -1 : 1) * (2 + alea()), ph = 2 * Math.PI * alea(), h1 = 1.5 + 1.5 * alea();
  let t = 0, x = 0, y = 0, h = 1;
  for (; t < t1; t += DT) {
    const f = t / t1, nx = r1 * f * Math.cos(ph + om * t) + f * vent[0], ny = r1 * f * Math.sin(ph + om * t) + f * vent[1], nh = 1 + (h1 - 1) * f;
    out.push({ t, p: [nx, ny, nh], v: [(nx - x) / DT, (ny - y) / DT, (nh - h) / DT] }); x = nx; y = ny; h = nh;
  }
  const zz = (d: number) => (HYP.erranceDeg > 0 ? HYP.zigzagDeg + (HYP.erranceDeg - HYP.zigzagDeg) * Math.exp(-d / HYP.erranceM) : HYP.zigzagDeg);
  let w = zz(Math.hypot(x, y)) * R * gauss();
  while (Math.hypot(x, y) < lim && t < tMax) {
    const bT = site * (HYP.detourM > 0 ? Math.exp(-Math.hypot(x, y) / HYP.detourM) : 1) + biais;   // détour du site (local ou non) + écart propre à ce vol
    const cap = Math.atan2(nid[0] - x, nid[1] - y) + bT + w, vit = 0.8 + (vC - 0.8) * (1 - Math.exp(-(t - t1) / HYP.demarrageS));
    const vh = ((hC - h) / 20) * vit, vx = vit * Math.sin(cap), vy = vit * Math.cos(cap);
    x += vx * DT; y += vy * DT; h += vh * DT; t += DT;
    w += (-w * DT) / HYP.zigzagS + zz(Math.hypot(x, y)) * R * Math.sqrt((2 * DT) / HYP.zigzagS) * gauss();
    out.push({ t, p: [x, y, h], v: [vx, vy, vh] });
  }
  return out;
}
function arrivee(capNid: number, biais: number, vC: number, hC: number, lim = LIMITE): Ech[] {
  const out: Ech[] = [], a0 = capNid + biais, tMax = LUNETTE ? 120 + LIMITE : 120;
  let x = lim * Math.sin(a0), y = lim * Math.cos(a0), h = hC, t = 0, w = HYP.zigzagDeg * R * gauss();
  while (Math.hypot(x, y) > 1 && t < tMax) {
    const d = Math.hypot(x, y), cap = Math.atan2(-x, -y) + w * Math.min(1, d / 15), vit = d > HYP.freinageM ? vC : Math.max(1, (vC * d) / HYP.freinageM);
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
const TELEPHONE: Oeil = { nom: 'téléphone posé au sol, vidéo 4K', opt: { focaleMm: 4.3, pixelUm: 1.55, largeurPx: 3840, hauteurPx: 2160 }, flou: 2 };
type Det = { t: number; az: number; el: number; rEst: number; dH: number; tache: number };
/** champ : pour un appareil qui ne voit pas tout le ciel, demi-angles autour du zénith, en travers et le long de l'azimut az. */
type Champ = { az: number; travers: number; long: number };
/** visee : pour une caméra visée vers l'horizon (la lunette), son axe et ses demi-champs, en radians. */
type Visee = { az: number; el: number; demiH: number; demiV: number };
const horsAxe = (az: number, el: number, v: Visee) => Math.abs(Math.atan2(Math.sin(az - v.az), Math.cos(az - v.az))) * Math.cos(el);
/** zoom motorisé : focale la plus longue, part du demi-champ où l'on garde le frelon, part des images perdues en zoomant. */
type Zoom = { fMax: number; marge: number; perte: number };
function voir(o: Oeil, vol: Ech[], pos: V3 = OEIL_POS, champ?: Champ, visee?: Visee, zoom?: Zoom): Det[] {
  const out: Det[] = [], pas = Math.max(1, Math.round(60 / HYP.ips)), ifov0 = angleParPoint(o.opt);
  for (let i = Math.floor(alea() * pas); i < vol.length; i += pas) {
    const e = vol[i], p: V3 = [e.p[0] - pos[0], e.p[1] - pos[1], e.p[2] - pos[2]];
    const dist = Math.hypot(p[0], p[1], p[2]), el = Math.asin(p[2] / dist);
    if (el / R < HYP.horizonDeg) continue;                                          // sous l'horizon : pas de fond de ciel
    let opt = o.opt, ifov = ifov0;
    if (visee && zoom) {
      const dl = (o.opt.largeurPx * o.opt.pixelUm) / 2000, dh = (o.opt.hauteurPx * o.opt.pixelUm) / 2000;   // demi-capteur, mm
      const f = Math.min(zoom.fMax, dl / Math.tan(Math.min(1.4, horsAxe(Math.atan2(p[0], p[1]), el, visee) / zoom.marge)), dh / Math.tan(Math.min(1.4, Math.abs(el - visee.el) / zoom.marge)));
      if (f < o.opt.focaleMm || alea() < zoom.perte) continue;   // hors du champ même au plus large, ou image perdue pendant que le zoom bouge
      opt = { ...o.opt, focaleMm: f }; ifov = angleParPoint(opt);
    } else if (visee && (horsAxe(Math.atan2(p[0], p[1]), el, visee) > visee.demiH || Math.abs(el - visee.el) > visee.demiV)) continue;
    if (champ) {
      const lo = p[0] * Math.sin(champ.az) + p[1] * Math.cos(champ.az), tr = p[0] * Math.cos(champ.az) - p[1] * Math.sin(champ.az);
      if (Math.atan2(Math.abs(lo), p[2]) / R > champ.long || Math.atan2(Math.abs(tr), p[2]) / R > champ.travers) continue;
    }
    const vn = Math.hypot(e.v[0], e.v[1], e.v[2]) || 1, c = Math.min(1, Math.abs(p[0] * e.v[0] + p[1] * e.v[1] + p[2] * e.v[2]) / (dist * vn));
    const snr = contraste(opt, dist, SURFACE_FRELON.face * c + SURFACE_FRELON.profil * Math.sqrt(1 - c * c), o.flou) / HYP.bruit;
    if (snr + gauss() < HYP.seuil) continue;
    const s = HYP.sigPx * (1 + 4 / snr) * ifov, tache = 0.028 / dist / ifov;
    out.push({ t: e.t, az: Math.atan2(p[0], p[1]) + (s * gauss()) / Math.max(0.2, Math.cos(el)), el: el + s * gauss(),
      rEst: tache >= HYP.tacheMinPx ? dist * (1 + HYP.tailleRel * gauss()) : NaN, dH: Math.hypot(e.p[0], e.p[1]), tache });
  }
  return out;
}
/** Dernier morceau suivi sans trou de plus d'une seconde. */
function dernierMorceau(d: Det[]): Det[] {
  let i = d.length - 1;
  while (i > 0 && d[i].t - d[i - 1].t <= 1) i--;
  return d.slice(i);
}
/** Pour la lunette, qui porte loin : le dernier morceau d'au moins cinq images et une demi-seconde. Au bout de sa portée
 *  le frelon n'est plus vu que par à-coups ; ces images isolées ne ferment pas la piste, elles n'en font pas partie. */
function dernierMorceauSuivi(d: Det[]): Det[] | null {
  for (let fin = d.length; fin > 0; ) {
    let i = fin - 1;
    while (i > 0 && d[i].t - d[i - 1].t <= 1) i--;
    if (fin - i >= 5 && d[fin - 1].t - d[i].t >= 0.5) return d.slice(i, fin);
    fin = i;
  }
  return null;
}
/** Départ : azimut du point où l'œil perd le frelon, brut et corrigé du point de sortie de la boucle. */
function capDepart(o: Oeil, det: Det[]): { brut: number; corrige: number; loin: number; sortie: [number, number] | null } | null {
  const m = dernierMorceau(det);
  if (m.length < 5 || m[m.length - 1].t - m[0].t < 0.5) return null;
  const tFin = m[m.length - 1].t, fin = m.filter((q) => q.t >= tFin - 0.4), azFin = moyAz(fin.map((q) => q.az));
  // dernier point dont la taille donne encore la distance, pris après la boucle (à plus de 2,5 m)
  const pres = m.filter((q) => Number.isFinite(q.rEst) && q.rEst >= 2.5);
  let corrige = azFin, sortie: [number, number] | null = null;
  if (pres.length) {
    const q = pres[pres.length - 1], rh = q.rEst * Math.cos(q.el), x3 = rh * Math.sin(q.az), y3 = rh * Math.cos(q.az);
    const rf = Math.max(rh + 1, portee(o.opt, SURFACE_FRELON.face + 0.14 * SURFACE_FRELON.profil, HYP.seuil * HYP.bruit, o.flou));
    corrige = Math.atan2(rf * Math.sin(azFin) - x3, rf * Math.cos(azFin) - y3);
    sortie = [x3, y3];
  }
  return { brut: azFin, corrige, loin: m[m.length - 1].dH, sortie };
}
/** Arrivée : azimut du point où l'œil accroche le frelon qui vient se poser. */
function capArrivee(det: Det[]): number | null {
  const m = dernierMorceau(det);
  if (m.length < 5 || m[m.length - 1].t - m[0].t < 0.5) return null;
  return moyAz(m.filter((q) => q.t <= m[0].t + 0.4).map((q) => q.az));
}

/* ---------- un appât ---------- */
/** Mètres de distance par seconde de vol aller et retour, appris sur la population (tirage à part, sans toucher aux vols). */
const K_ETALONNE = (() => {
  graine(987654, 'etalonnage');
  let somme = 0;
  const n = 40000;
  for (let i = 0; i < n; i++) somme += 1 / (borne(HYP.vAller[0] + HYP.vAller[1] * gauss(), 1.8, 8) * (1 + HYP.vitesseRoute * gauss())) + 1 / (borne(HYP.vRetour[0] + HYP.vRetour[1] * gauss(), 2.5, 12) * (1 + HYP.vitesseRoute * gauss()));
  return n / somme;
})();
type Mes = { brut: DirectionNid | null; corr: DirectionNid | null; loin: number[]; suivis: number; ecartsVol: number[]; nord: number;
  parVol: (number | null)[]; sorties: ([number, number] | null)[]; parArr: (number | null)[] };   // par départ, par arrivée : cap (°) et sortie de boucle
type Lun = { dir: DirectionNid | null; part: number; sortis: number; loin: number[]; ev: number[]; parVol: (number | null)[] };   // parVol : cap (°) de chaque départ mesuré par la lunette
type Porte = { nDep: number; nArr: number; eA: number[]; eR: number[]; r: number; sig: number; rTag: number; dir: DirectionNid | null };
function appat(site: number, D: number, nDep: number, nArr: number, nFrelons: number, cap?: number) {
  graine(site, 'vols');
  const capNid = cap ?? 2 * Math.PI * alea(), biaisSite = HYP.biaisSiteDeg * R * gauss();
  const azVent = 2 * Math.PI * alea(), vent: [number, number] = [HYP.ventBoucleM * Math.sin(azVent), HYP.ventBoucleM * Math.cos(azVent)];
  const frelons = Array.from({ length: nFrelons }, () => ({
    vA: borne(HYP.vAller[0] + HYP.vAller[1] * gauss(), 1.8, 8), vR: borne(HYP.vRetour[0] + HYP.vRetour[1] * gauss(), 2.5, 12),
    fA: 1 + HYP.vitesseRoute * gauss(), fR: 1 + HYP.vitesseRoute * gauss(), pInd: HYP.auNidS + HYP.auNidIndividuS * gauss(), T: [] as number[],
  }));
  const deps: Ech[][] = [], arrs: Ech[][] = [], h = () => HYP.hauteur[0] + (HYP.hauteur[1] - HYP.hauteur[0]) * alea();
  const vaVol: number[] = [], vrVol: number[] = [], tAller: number[] = [], tRetour: number[] = [];
  for (let k = 0; k < Math.max(nDep, nArr, 10); k++) {
    const f = frelons[k % nFrelons], va = f.vA * (1 + HYP.vitesseTrajet * gauss()), vr = f.vR * (1 + HYP.vitesseTrajet * gauss());
    if (k < Math.max(nDep, 10)) deps.push(depart(capNid, D, HYP.biaisVolDeg * R * gauss(), va, h(), vent, biaisSite));
    if (k < nArr) arrs.push(arrivee(capNid, biaisSite + HYP.biaisVolDeg * R * gauss(), vr, h(), Math.min(LIMITE, D - 10)));
    f.T.push(D / (va * f.fA) + D / (vr * f.fR) + Math.max(15, f.pInd + HYP.auNidTrajetS * gauss()));
    vaVol.push(va); vrVol.push(vr); tAller.push(D / (va * f.fA)); tRetour.push(D / (vr * f.fR));
  }
  // à la main : cap du point où l'œil humain perd le frelon, lu à ± 5°, sur 10 départs ; vitesse moyenne supposée
  const lus: number[] = [];
  for (const v of deps.slice(0, 10)) {
    const lim = Math.max(8, HYP.oeilM[0] + HYP.oeilM[1] * gauss()), e = v.find((q) => Math.hypot(q.p[0], q.p[1]) >= lim) ?? v[v.length - 1];
    lus.push(Math.atan2(e.p[0], e.p[1]) + HYP.lectureDeg * R * gauss());
  }
  const mainDir = ecart(moyAz(lus) / R, capNid / R), vPop = 2 / (1 / HYP.vAller[0] + 1 / HYP.vRetour[0]);
  // chrono : la médiane des allers-retours de chaque frelon marqué, vitesse moyenne supposée ; moyenne entre frelons
  const parSeconde = HYP.etalonne ? K_ETALONNE : vPop / 2;
  const rChrono = moy(frelons.filter((f) => f.T.length).map((f) => (med(f.T) - HYP.auNidS) * parSeconde));
  const sigChrono = Math.max(HYP.sigChronoMin, HYP.sigChrono / Math.sqrt(nFrelons)) * rChrono;
  // balise, pour chaque œil
  const mes: Mes[] = OEILS.map((o) => {
    graine(site, o.nom);
    const nord = HYP.nordDeg * gauss(), brut: number[] = [], corr: number[] = [], loin: number[] = [], ev: number[] = [];
    const parVol: (number | null)[] = [], sorties: ([number, number] | null)[] = [], parArr: (number | null)[] = [];
    for (const v of deps.slice(0, nDep)) {
      const c = capDepart(o, voir(o, v));
      parVol.push(c ? c.corrige / R + nord : null); sorties.push(c ? c.sortie : null);
      if (!c) continue;
      brut.push(c.brut / R + nord); corr.push(c.corrige / R + nord); loin.push(c.loin); ev.push(ecart(c.corrige / R, capNid / R));
    }
    for (const v of arrs) {
      const c = capArrivee(voir(o, v));
      parArr.push(c === null ? null : c / R + nord);
      if (c === null) continue;
      brut.push(c / R + nord); corr.push(c / R + nord);
    }
    const dn = (c: number[]) => directionNid(c.map((x) => ({ capDeg: (x + 720) % 360, sigDeg: 4 })));
    return { brut: dn(brut), corr: dn(corr), loin, suivis: brut.length, ecartsVol: ev, nord, parVol, sorties, parArr };
  });

  /* lunette : l'œil donne la direction sur les premiers départs, on vise, et la lunette mesure les vols suivants.
     Un vol qu'elle ne voit pas, ou qui sort par le côté de son champ, garde le cap donné par l'œil. */
  let lun: Lun | null = null;
  if (LUNETTE && mes[0].corr) {
    graine(site, 'lunette');
    const pivot = HYP.lunettePivot && !HYP.lunetteSuit;   // sur un axe : visée refaite à chaque départ, d'après l'œil
    const o0 = mes[0], n0 = pivot ? 0 : Math.min(HYP.lunetteApres, nDep), ch = champDeg(LUNETTE.opt);
    const chLong = HYP.lunetteZoomMm > 0 ? champDeg({ ...LUNETTE.opt, focaleMm: HYP.lunetteZoomMm }) : ch;   // un zoom se vise bas : son champ le plus serré posé sur l'horizon
    const premiers = o0.parVol.slice(0, n0).filter((x): x is number => x !== null);
    const d0 = pivot ? mes[0].corr : premiers.length >= 3 ? directionNid(premiers.map((x) => ({ capDeg: (x + 720) % 360, sigDeg: 4 }))) : null;
    if (d0) {
      const ref = HYP.lunetteRefDeg * gauss();
      const visee: Visee | undefined = HYP.lunetteSuit ? undefined
        : { az: (d0.capDeg - o0.nord + HYP.lunetteViseeDeg * gauss()) * R, el: (HYP.horizonDeg - 1 + chLong.h / 2) * R, demiH: (ch.l / 2) * R, demiV: (ch.h / 2) * R };
      const zoom: Zoom | undefined = HYP.lunetteZoomMm > 0 && visee ? { fMax: HYP.lunetteZoomMm, marge: 0.7, perte: HYP.lunettePerteZoom } : undefined;
      // fin de suivi supposée, quand la taille de la tache ne la donne pas : la portée, ou l'endroit où un vol à 8 m passe sous l'horizon
      const Lsup = Math.min(PORTEE_LUNETTE[0], 6.5 / Math.tan(HYP.horizonDeg * R));
      const caps: { capDeg: number; sigDeg: number }[] = [], capsL: { capDeg: number; sigDeg: number }[] = [], loin: number[] = [], ev: number[] = [], PRES_M = 12;
      let parLunette = 0, sortis = 0, total = 0;
      const parVolL: (number | null)[] = deps.slice(0, nDep).map(() => null);
      const parOeil = (x: number | null) => { if (x !== null) caps.push({ capDeg: (x + 720) % 360, sigDeg: 4 }); };
      const parLun = (az: number) => { parLunette++; const c = { capDeg: (az / R + o0.nord + ref + 720) % 360, sigDeg: 2.5 }; caps.push(c); capsL.push(c); };
      for (let k = 0; k < n0; k++) parOeil(o0.parVol[k]);
      for (let k = n0; k < nDep; k++) {
        total++;
        // lunette sur un axe : elle se tourne vers le cap que l'œil donne à ce départ (aucun cap, aucune visée)
        const annonce = o0.parVol[k], vz: Visee | undefined | null = !pivot ? visee : annonce === null || !visee ? null : { ...visee, az: (annonce - o0.nord + HYP.lunetteViseeDeg * gauss()) * R };
        const m = vz === null ? null : dernierMorceauSuivi(voir(LUNETTE, deps[k], OEIL_POS, undefined, vz, zoom));
        let cap: number | null = null;
        // une piste qui s'arrête en grosse tache, à moins de 12 m, n'a pas quitté le voisinage du pot : la lunette n'apprend rien
        if (m && !(m[m.length - 1].rEst < PRES_M)) {
          const der = m[m.length - 1], azFin = moyAz(m.filter((q) => q.t >= der.t - 0.4).map((q) => q.az));
          if (vz && horsAxe(azFin, der.el, vz) > 0.85 * vz.demiH) sortis++;
          else {
            const L = Number.isFinite(der.rEst) ? der.rEst * Math.cos(der.el) : Lsup, s = o0.sorties[k];
            cap = s ? Math.atan2(L * Math.sin(azFin) - s[0], L * Math.cos(azFin) - s[1]) : azFin;
            loin.push(der.dH); ev.push(ecart(cap / R, capNid / R));
          }
        }
        if (cap !== null) { parLun(cap); parVolL[k] = cap / R + o0.nord + ref; } else parOeil(o0.parVol[k]);
      }
      for (let k = 0; k < arrs.length; k++) {
        if (pivot) { parOeil(o0.parArr[k]); continue; }   // une arrivée ne s'annonce pas : la lunette qui pivote ne la voit pas venir
        total++;
        const m = dernierMorceauSuivi(voir(LUNETTE, arrs[k], OEIL_POS, undefined, visee, zoom));
        let cap: number | null = null;
        if (m && !(m[0].rEst < PRES_M)) {
          const az = moyAz(m.filter((q) => q.t <= m[0].t + 0.4).map((q) => q.az));
          if (visee && horsAxe(az, m[0].el, visee) > 0.85 * visee.demiH) sortis++; else cap = az;
        }
        if (cap !== null) parLun(cap); else parOeil(o0.parArr[k]);
      }
      const retenus = HYP.lunetteSeule && capsL.length >= 8 ? capsL : caps;
      lun = { dir: retenus.length >= 3 ? directionNid(retenus) : null, part: parLunette / Math.max(1, total), sortis: sortis / Math.max(1, total), loin, ev, parVol: parVolL };
    }
  }

  /* porte de vitesse (seulement pour l'appât étudié, pas pour les balises ajoutées autour) */
  let porte: Porte | null = null;
  if (HYP.porteM > 0 && cap === undefined && mes[0].corr) {
    graine(site, 'porte');
    const o = OEILS[0], az = mes[0].corr.capDeg * R, nd = mes[0].nord * R;
    const pose = (L: number) => {
      const ecartPose = HYP.portePoseM * gauss();
      const G: V3 = [L * Math.sin(az) + ecartPose * Math.cos(az), L * Math.cos(az) - ecartPose * Math.sin(az), HYP.porteHautM];
      // ce que la balise croit de la place de la porte : le nord de l'œil, et l'erreur du relevé
      const gx = G[0] * Math.cos(nd) + G[1] * Math.sin(nd) + HYP.porteConnueM * gauss(), gy = -G[0] * Math.sin(nd) + G[1] * Math.cos(nd) + HYP.porteConnueM * gauss();
      return { G, gx, gy, Lc: Math.hypot(gx, gy) };
    };
    const P1 = pose(HYP.porteM), P2 = HYP.porte2M > 0 ? pose(HYP.porte2M) : null;
    const tel = HYP.porteType === 'telephone', og = tel ? TELEPHONE : o, champ: Champ | undefined = tel ? { az, travers: 35.8, long: 21.5 } : undefined;
    const rAcq = portee(o.opt, SURFACE_FRELON.face + 0.14 * SURFACE_FRELON.profil, HYP.seuil * HYP.bruit, o.flou);   // distance supposée où l'œil accroche une arrivée
    const passage = (d: Det[]) => (d.length >= 3 ? d.reduce((a, b) => (b.el > a.el ? b : a)) : null);                   // au plus près du zénith de la porte
    const vA: number[][] = frelons.map(() => []), vR: number[][] = frelons.map(() => []), caps: number[] = [], eA: number[] = [], eR: number[] = [];
    const point = (c: Det, q: { gx: number; gy: number }) => {
      const rho = Number.isFinite(c.rEst) ? c.rEst : HYP.porteHauteurM / Math.max(0.25, Math.sin(c.el)), rh = rho * Math.cos(c.el);
      caps.push(Math.atan2(q.gx + rh * Math.sin(c.az), q.gy + rh * Math.cos(c.az)) / R);
    };
    for (let k = 0; k < nDep; k++) {
      // départ : de l'instant où la taille de la tache donne encore la distance (vers 5 m) au passage de la porte
      const pres = dernierMorceau(voir(o, deps[k])).filter((q) => Number.isFinite(q.rEst) && q.rEst >= 2.5), c = passage(voir(og, deps[k], P1.G, champ));
      if (P2) {                                                 // deux portes : la vitesse entre elles, sans rien supposer du démarrage
        const c2 = passage(voir(og, deps[k], P2.G, champ));
        if (!c || !c2 || c2.t - c.t < 1) continue;
        const v = (P2.Lc - P1.Lc) / (c2.t - c.t);
        vA[k % nFrelons].push(v); eA.push(v / vaVol[k] - 1); point(c2, P2);
        continue;
      }
      if (!pres.length || !c) continue;
      const q = pres[pres.length - 1], dt = c.t - q.t;
      if (dt < 2) continue;
      const v = (P1.Lc - q.rEst * Math.cos(q.el)) / dt;
      vA[k % nFrelons].push(v); eA.push(v / vaVol[k] - 1); point(c, P1);
    }
    for (let k = 0; k < arrs.length; k++) {
      // arrivée : du passage de la porte à l'instant où l'œil de la balise accroche le frelon
      const c = passage(voir(og, arrs[k], P1.G, champ)), m = dernierMorceau(voir(o, arrs[k]));
      if (P2) {
        const c2 = passage(voir(og, arrs[k], P2.G, champ));
        if (!c || !c2 || c.t - c2.t < 1) continue;
        const v = (P2.Lc - P1.Lc) / (c.t - c2.t);
        vR[k % nFrelons].push(v); eR.push(v / vrVol[k] - 1); point(c2, P2);
        continue;
      }
      if (!c || m.length < 5) continue;
      const dt = m[0].t - c.t;
      if (dt < 2) continue;
      const v = (P1.Lc - rAcq) / dt;
      vR[k % nFrelons].push(v); eR.push(v / vrVol[k] - 1); point(c, P1);
    }
    const tousA = vA.flat(), tousR = vR.flat();
    const vitA = (i: number) => (vA[i].length ? med(vA[i]) : tousA.length ? med(tousA) : HYP.vAller[0]), vitR = (i: number) => (vR[i].length ? med(vR[i]) : tousR.length ? med(tousR) : HYP.vRetour[0]);
    const r = moy(frelons.map((f, i) => (med(f.T) - HYP.auNidS) / (1 / vitA(i) + 1 / vitR(i))));
    // un des frelons marqués porte un tag : durée de chaque trajet connue, le séjour au nid ne compte plus
    const tr: number[] = [];
    for (let k = 0; k < tAller.length; k += nFrelons) tr.push((vitA(0) * tAller[k] + vitR(0) * tRetour[k]) / 2);
    porte = { nDep: eA.length, nArr: eR.length, eA, eR, r, sig: HYP.sigPorte * r, rTag: med(tr),
      dir: caps.length >= 3 ? directionNid(caps.map((x) => ({ capDeg: (x + 720) % 360, sigDeg: 3 }))) : null };
  }
  return { capNid, mainDir, rChrono, sigChrono, mes, porte, lun };
}

/* ---------- tableaux ---------- */
const N = Number(process.argv[2] ?? 300), DIST = Number(process.argv[3] ?? 400), RAPIDE = process.env.RAPIDE === '1';   // RAPIDE=1 : sans les balises multiples
const f0 = (x: number) => x.toFixed(0), f1 = (x: number) => x.toFixed(1), abs = (v: number[]) => v.map(Math.abs);
const boite = (dirDeg: number[], r: number[]) => (4 * DIST * Math.sin(pct(abs(dirDeg), 0.8) * R) * pct(abs(r), 0.8)) / 10000;

/* NIDS='[0,60]' : plusieurs nids autour du même pot, dans des directions écartées de tant de degrés. Les départs se
   mêlent ; la balise doit retrouver chaque direction (directionsNids, la fonction de l'appli). */
if (process.env.NIDS) {
  const ecarts: number[] = JSON.parse(process.env.NIDS), nDep = Number(process.env.NDEP ?? 30);
  type Bilan = { tous: number; manques: number; enTrop: number; err: number[] };
  const B: Bilan[] = [0, 1].map(() => ({ tous: 0, manques: 0, enTrop: 0, err: [] }));
  for (let i = 0; i < N; i++) {
    graine(i, 'nids');
    const cap0 = 2 * Math.PI * alea();
    const vues = ecarts.map((e, j) => appat(i + 7000000 * (j + 1), DIST, nDep, 0, 3, cap0 + e * R)), vrais = ecarts.map((e) => cap0 / R + e);
    const juge = (b: Bilan, caps: { capDeg: number; sigDeg: number }[], demi: number) => {
      const r = directionsNids(caps, demi).nids, pris = new Set<number>();
      for (const v of vrais) {            // chaque vrai nid prend le groupe le plus proche, s'il est à moins de 12°
        let k0 = -1, d0 = 12;
        r.forEach((g, k) => { const d = Math.abs(ecart(g.capDeg, v)); if (d <= d0 && !pris.has(k)) { d0 = d; k0 = k; } });
        if (k0 >= 0) { pris.add(k0); b.err.push(d0); } else b.manques++;
      }
      b.enTrop += r.length - pris.size;
      if (pris.size === vrais.length && r.length === vrais.length) b.tous++;
    };
    const cap = (x: number, sig: number) => ({ capDeg: ((x % 360) + 720) % 360, sigDeg: sig });
    juge(B[0], vues.flatMap((v) => v.mes[0].parVol.filter((x): x is number => x !== null).map((x) => cap(x, 4))), 18);
    // avec la lunette : son cap quand elle a mesuré le vol, sinon celui de l'œil ; fenêtre plus serrée, les caps étant plus groupés
    if (LUNETTE) juge(B[1], vues.flatMap((v) => v.mes[0].parVol.map((x, k) => { const l = v.lun ? v.lun.parVol[k] : null; return l !== null ? cap(l, 2.5) : x !== null ? cap(x, 4) : null; }).filter((c): c is { capDeg: number; sigDeg: number } => c !== null)), 12);
  }
  console.log(`\n--- ${N} sites, ${ecarts.length} nids à ${DIST} m dans des directions écartées de ${ecarts.join('°, ')}°, ${nDep} départs vers chacun ---`);
  B.forEach((b, k) => {
    if (k === 1 && !LUNETTE) return;
    console.log(`${k === 0 ? 'œil seul' : `œil et ${(LUNETTE as Oeil).nom}${HYP.lunettePivot ? ' qui pivote vers chaque départ' : ''}`} : tous les nids trouvés, et eux seuls, sur ${f0((100 * b.tous) / N)} % des sites ; nids manqués ${f0((100 * b.manques) / (N * ecarts.length))} % ; directions en trop ${f0((100 * b.enTrop) / N)} pour 100 sites ; direction d'un nid trouvé ${f1(med(b.err))}° (8 sur 10 sous ${f1(pct(b.err, 0.8))}°)`);
  });
  console.log('hypothèses : ' + JSON.stringify(HYP));
  process.exit(0);
}

/* TRACE=1 : douze départs d'un même site, tels que l'œil les voit, en JSON sur la sortie, puis on s'arrête (figure suivi_oeil) */
if (process.env.TRACE) {
  const o = OEILS[0], a3 = (x: number) => Math.round(x * 1000) / 1000, a2 = (x: number) => Math.round(x * 100) / 100;
  graine(Number(process.env.SITE ?? 0), 'trace');
  const capNid = 2 * Math.PI * alea(), biaisSite = HYP.biaisSiteDeg * R * gauss();
  const azVent = 2 * Math.PI * alea(), vent: [number, number] = [HYP.ventBoucleM * Math.sin(azVent), HYP.ventBoucleM * Math.cos(azVent)];
  const vols = Array.from({ length: 12 }, () => {
    const va = borne(HYP.vAller[0] + HYP.vAller[1] * gauss(), 1.8, 8), hC = HYP.hauteur[0] + (HYP.hauteur[1] - HYP.hauteur[0]) * alea();
    const v = depart(capNid, DIST, HYP.biaisVolDeg * R * gauss(), va, hC, vent, biaisSite), det = voir(o, v), c = capDepart(o, det);
    return {
      vol: v.filter((e, i) => i % 6 === 0 && Math.hypot(e.p[0], e.p[1]) < 30).map((e) => [a2(e.t), a2(e.p[0]), a2(e.p[1]), a2(e.p[2])]),
      det: det.map((q) => [a3(q.t), a3(q.az), a3(q.el), a3(q.tache), Number.isFinite(q.rEst) ? a3(q.rEst) : null]),
      cap: c && { brut: a3(c.brut), corrige: a3(c.corrige), loin: a3(c.loin) },
    };
  });
  const porteeDos = portee(o.opt, SURFACE_FRELON.face + 0.14 * SURFACE_FRELON.profil, HYP.seuil * HYP.bruit, o.flou);
  console.log(JSON.stringify({ oeil: o.nom, pointRad: angleParPoint(o.opt), oeilPos: OEIL_POS, tacheMinPx: HYP.tacheMinPx,
    porteeDos: a3(porteeDos), capNid: a3(capNid), distance: DIST, vols }));
  process.exit(0);
}

console.log('--- portée de l\'œil (ombre de 5 fois le bruit, sur fond de ciel) ---');
for (const o of OEILS) {
  const pd = portee(o.opt, SURFACE_FRELON.face + 0.14 * SURFACE_FRELON.profil, HYP.seuil * HYP.bruit, o.flou), pp = portee(o.opt, SURFACE_FRELON.profil, HYP.seuil * HYP.bruit, o.flou);
  console.log(`${o.nom.padEnd(46)} un point = ${(angleParPoint(o.opt) * 10000).toFixed(0)} mm à 10 m ; frelon perdu de dos à ${f0(pd)} m, de profil à ${f0(pp)} m ; taille lisible jusqu'à ${f1(0.028 / (HYP.tacheMinPx * angleParPoint(o.opt)))} m`);
}

// CAS='[[60,60,6,"six frelons marqués, 60 départs et 60 arrivées"]]' remplace les trois cas d'origine
const CAS: [number, number, number, string][] = process.env.CAS ? JSON.parse(process.env.CAS) : [[10, 10, 1, 'un frelon marqué, 10 départs et 10 arrivées (comme ETUDE_STEREO.md)'], [30, 30, 3, 'trois frelons marqués, 30 départs et 30 arrivées (une demi-journée)'], [30, 0, 3, 'trois frelons marqués, 30 départs, arrivées non vues (œil réveillé par le repas)']];
for (const [nDep, nArr, nFrelons, titre] of CAS) {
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

  const lat0 = 45.05, lon0 = 3.88, kx = kxOf(lat0), ll = (p: number[]) => ({ lat: lat0 + p[1] / KY, lon: lon0 + p[0] / kx });
  /* ---------- lunette ---------- */
  if (LUNETTE) {
    const avec = faits.filter((a) => a.lun && a.lun.dir), dL: number[] = [], dO: number[] = [], loinL: number[] = [], evL: number[] = [], pos0: number[] = [], pos1: number[] = [], ch = champDeg(LUNETTE.opt);
    for (const a of avec) {
      const l = a.lun as Lun, n = ll([DIST * Math.sin(a.capNid), DIST * Math.cos(a.capNid)]), o0 = ll([0, 0]);
      dL.push(ecart((l.dir as DirectionNid).capDeg, a.capNid / R)); dO.push(ecart((a.mes[0].corr as DirectionNid).capDeg, a.capNid / R)); loinL.push(...l.loin); evL.push(...l.ev);
      const place = (d: DirectionNid) => { const e = estFuse([versLigne(o0.lat, o0.lon, d)], [], [versAnneau(o0.lat, o0.lon, a.rChrono, a.sigChrono)]); return e.ok ? distM(e.lat, e.lon, n.lat, n.lon) : NaN; };
      const x0 = place(a.mes[0].corr as DirectionNid), x1 = place(l.dir as DirectionNid);
      if (Number.isFinite(x0)) pos0.push(x0); if (Number.isFinite(x1)) pos1.push(x1);
    }
    console.log(`${LUNETTE.nom} (champ ${f0(ch.l)}° × ${f0(ch.h)}°, frelon perdu de dos à ${f0(PORTEE_LUNETTE[0])} m, de profil à ${f0(PORTEE_LUNETTE[1])} m)${HYP.lunetteSuit ? ', qui suit le frelon' : `, fixe, visée après ${Math.min(HYP.lunetteApres, nDep)} départs`} :\n` +
      `        vols mesurés par la lunette ${f0(100 * moy(avec.map((a) => (a.lun as Lun).part)))} %, sortis par le côté ${f0(100 * moy(avec.map((a) => (a.lun as Lun).sortis)))} % ; départs suivis jusqu'à ${f0(med(loinL))} m (1 sur 4 au-delà de ${f0(pct(loinL, 0.75))} m) ; écart d'un départ ${f1(Math.sqrt(moy(evL.map((x) => x * x))))}°\n` +
      `        direction ${f1(med(abs(dL)))}° (8 sur 10 sous ${f1(pct(abs(dL), 0.8))}°) contre ${f1(med(abs(dO)))}° (${f1(pct(abs(dO), 0.8))}°) pour l'œil seul sur les mêmes vols, obtenue sur ${avec.length}/${N} sites\n` +
      `        une balise, nid placé à ${f0(med(pos1))} m (8 sur 10 sous ${f0(pct(pos1, 0.8))} m) contre ${f0(med(pos0))} m (${f0(pct(pos0, 0.8))} m) avec la direction de l'œil seul`);
  }
  /* ---------- porte de vitesse ---------- */
  if (HYP.porteM > 0) {
    const avec = faits.filter((a) => a.porte), pD: number[] = [], pA: number[] = [], eA: number[] = [], eR: number[] = [], rP: number[] = [], rT: number[] = [], dP: number[] = [], pos1: number[] = [], posT: number[] = [], posD: number[] = [];
    for (const a of avec) {
      const q = a.porte as Porte, n = ll([DIST * Math.sin(a.capNid), DIST * Math.cos(a.capNid)]), o0 = ll([0, 0]);
      pD.push(q.nDep / nDep); if (nArr) pA.push(q.nArr / nArr); eA.push(...q.eA); eR.push(...q.eR); rP.push(q.r - DIST); rT.push(q.rTag - DIST);
      const dirOeil = a.mes[0].corr as DirectionNid, dir = q.dir ?? dirOeil;
      if (q.dir) dP.push(ecart(q.dir.capDeg, a.capNid / R));
      const place = (d: DirectionNid, r: number, sig: number) => { const e = estFuse([versLigne(o0.lat, o0.lon, d)], [], [versAnneau(o0.lat, o0.lon, r, sig)]); return e.ok ? distM(e.lat, e.lon, n.lat, n.lon) : NaN; };
      const x1 = place(dirOeil, q.r, q.sig), xD = place(dir, q.r, q.sig), xT = place(dir, q.rTag, 0.06 * q.rTag);
      if (Number.isFinite(x1)) pos1.push(x1); if (Number.isFinite(xD)) posD.push(xD); if (Number.isFinite(xT)) posT.push(xT);
    }
    console.log(`${HYP.porte2M > 0 ? `deux portes de vitesse, à ${HYP.porteM} et ${HYP.porte2M} m` : `porte de vitesse à ${HYP.porteM} m`} (${HYP.porteType === 'telephone' ? TELEPHONE.nom : 'un second œil'}) : départs datés ${f0(100 * moy(pD))} %, arrivées ${pA.length ? f0(100 * moy(pA)) : '—'} % ; vitesse d'aller à ${f0(100 * med(abs(eA)))} % près (biais ${f0(100 * med(eA))} %), de retour à ${eR.length ? f0(100 * med(abs(eR))) : '—'} % (biais ${eR.length ? f0(100 * med(eR)) : '—'} %)`);
    console.log(`        distance à ${f0(med(abs(rP)))} m près (8 sur 10 sous ${f0(pct(abs(rP), 0.8))} m), biais ${f0(med(rP))} m ; avec un tag sur un frelon ${f0(med(abs(rT)))} m (8 sur 10 sous ${f0(pct(abs(rT), 0.8))} m)`);
    console.log(`        direction par la porte ${f1(med(abs(dP)))}° (8 sur 10 sous ${f1(pct(abs(dP), 0.8))}°), obtenue sur ${dP.length}/${avec.length} sites`);
    console.log(`        nid placé, une balise et sa porte : ${f0(med(pos1))} m (8 sur 10 sous ${f0(pct(pos1, 0.8))} m) avec la direction de l'œil ; ${f0(med(posD))} m (${f0(pct(posD, 0.8))} m) avec celle de la porte ; ${f0(med(posT))} m (${f0(pct(posT, 0.8))} m) avec un tag en plus`);
  }

  /* ---------- une, deux ou trois balises, versées dans l'estimation unique de l'appli ---------- */
  for (const ecartM of RAPIDE ? [] : [150, 250, 400]) {
    const e1: number[] = [], e2: number[] = [], e3: number[] = [], a3: number[] = [], o2: number[] = [], o3: number[] = [];   // o2, o3 : avec une lunette, l'œil seul sur les mêmes vols
    for (let i = 0; i < Math.min(N, 200); i++) {
      const a = faits[i], capNid = a.capNid, nid = [DIST * Math.sin(capNid), DIST * Math.cos(capNid)];
      const pos = [[0, 0], [ecartM * Math.sin(capNid + Math.PI / 2), ecartM * Math.cos(capNid + Math.PI / 2)], [ecartM * Math.sin(capNid - Math.PI / 3), ecartM * Math.cos(capNid - Math.PI / 3)]];
      const vues = pos.map((b, k) => {
        if (k === 0) return a;
        return appat(1000000 * k + i, Math.hypot(nid[0] - b[0], nid[1] - b[1]), nDep, nArr, nFrelons, Math.atan2(nid[0] - b[0], nid[1] - b[1]));
      });
      if (vues.some((v) => !v.mes[0].corr)) continue;
      const lignes = vues.map((v, k) => versLigne(ll(pos[k]).lat, ll(pos[k]).lon, (v.lun?.dir ?? v.mes[0].corr) as DirectionNid));   // avec une lunette : sa direction
      // avec une porte de vitesse à la première balise, son anneau est celui des vitesses mesurées
      const anneaux = vues.map((v, k) => (k === 0 && v.porte ? versAnneau(ll(pos[k]).lat, ll(pos[k]).lon, v.porte.r, v.porte.sig) : versAnneau(ll(pos[k]).lat, ll(pos[k]).lon, v.rChrono, v.sigChrono)));
      const n = ll(nid), err = (k: number) => { const r = estFuse(lignes.slice(0, k), [], anneaux.slice(0, k)); return r.ok ? distM(r.lat, r.lon, n.lat, n.lon) : NaN; };
      const [x1, x2, x3] = [err(1), err(2), err(3)];
      if (Number.isFinite(x1)) e1.push(x1); if (Number.isFinite(x2)) e2.push(x2); if (Number.isFinite(x3)) e3.push(x3);
      if (LUNETTE) {
        const lo = vues.map((v, k) => versLigne(ll(pos[k]).lat, ll(pos[k]).lon, v.mes[0].corr as DirectionNid));
        for (const [k, o] of [[2, o2], [3, o3]] as [number, number[]][]) { const r = estFuse(lo.slice(0, k), [], anneaux.slice(0, k)); if (r.ok) o.push(distM(r.lat, r.lon, n.lat, n.lon)); }
      }
      const sansOeil = estFuse([], [], anneaux);                                    // trois balises sans œil : les anneaux du chrono seuls
      if (sansOeil.ok) a3.push(distM(sansOeil.lat, sansOeil.lon, n.lat, n.lon));
    }
    if (ecartM === 150) console.log(`estimation unique de l'appli, ${OEILS[0].nom}${HYP.porteM > 0 ? ', porte de vitesse à la première balise' : ''}${LUNETTE ? `, ${LUNETTE.nom} sur chaque balise` : ''} : une balise, nid à ${f0(med(e1))} m du vrai (8 sur 10 sous ${f0(pct(e1, 0.8))} m)`);
    console.log(`        balises écartées de ${ecartM} m : deux, ${f0(med(e2))} m (8 sur 10 sous ${f0(pct(e2, 0.8))} m) ; trois, ${f0(med(e3))} m (8 sur 10 sous ${f0(pct(e3, 0.8))} m)` +
      (HYP.porteM > 0 ? '' : ` ; trois sans œil (chrono seul), ${f0(med(a3))} m (8 sur 10 sous ${f0(pct(a3, 0.8))} m)`) +
      (LUNETTE ? ` ; avec l'œil seul sur les mêmes vols : deux, ${f0(med(o2))} m (${f0(pct(o2, 0.8))} m) ; trois, ${f0(med(o3))} m (${f0(pct(o3, 0.8))} m)` : ''));
  }
}
console.log('\nhypothèses : ' + JSON.stringify(HYP));
