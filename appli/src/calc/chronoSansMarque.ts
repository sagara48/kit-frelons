/**
 * Chrono sans marque (docs/ETUDE_CHRONO_SANS_MARQUE.md) : distance d'un nid d'après les départs et les retours suivis
 * sur son couloir, sans savoir quel frelon est lequel.
 * - Chaque couple (un départ, un retour plus tard) donne une distance : d = (durée − séjour au nid) / (1/vAller + 1/vRetour).
 *   Les vrais couples donnent tous la distance du nid, quels que soient le frelon et sa vitesse ; les faux s'éparpillent.
 * - À chaque distance essayée, on apparie départs et retours un pour un (chacun ne sert qu'une fois) et on note l'accord.
 * - La part du hasard se mesure sur les mêmes vols : on déplace chaque retour de quelques minutes au hasard (plus aucun
 *   couple n'est vrai) et on refait le calcul, plusieurs fois. Sans accord nettement au-dessus du plus haut accord
 *   obtenu ainsi, pas de réponse.
 * - Un frelon régulier donne aussi un accord au double trajet (départ, puis son deuxième retour) : entre deux accords
 *   comparables, la plus petite distance est la bonne.
 * - Empreinte (facultative) : la caméra d'appât relie le retour d'un frelon à son départ suivant. Si la vitesse d'un
 *   frelon se répète d'un trajet à l'autre, un départ et un retour du même frelon se ressemblent, et les couples qui
 *   ne se ressemblent pas peuvent être écartés (réglage `empreinte`). À n'employer que si cette répétition est
 *   constatée : chaque réponse donne la part des couples retenus qui se ressemblent (`ressemblance`).
 * Module pur et déterministe (le hasard vient d'un générateur à graine fixe) : même entrée, même sortie. Testé.
 */

/** Un vol suivi sur le couloir : heure du passage à l'appât (s), vitesse mesurée (m/s), empreinte facultative
 *  (grandeurs divisées par leur erreur de mesure ; null quand elle manque). */
export type Passage = { t: number; v: number; e?: (number | null)[] };

export type ReglagesSansMarque = {
  sejourS: number;        // séjour au nid supposé, ou mesuré par un frelon tagué (le tag distingue le noir du nid)
  sigSejourS: number;     // dispersion du séjour d'un trajet à l'autre
  erreurVitesse: number;  // écart relatif entre la vitesse mesurée près de l'appât et la vitesse en route
  maxM: number;           // plus grande distance cherchée
  seuil: number;          // l'accord doit valoir tant de fois le plus haut accord du hasard
  seuilSur: number;       // au-delà : réponse « sûre »
  fondamentale: number;   // un accord à plus petite distance l'emporte s'il vaut cette part du meilleur
  gigueS: number;         // déplacement maximal des retours pour mesurer le hasard
  tirages: number;        // nombre de mesures du hasard
  couplesMin: number;     // couples accordés exigés
  empreinte: boolean;     // écarter les couples dont les empreintes ne se ressemblent pas
};
export const SANS_MARQUE: ReglagesSansMarque = {
  sejourS: 50, sigSejourS: 17, erreurVitesse: 0.06, maxM: 2000, seuil: 1.4, seuilSur: 1.8, fondamentale: 0.7, gigueS: 240, tirages: 16, couplesMin: 3, empreinte: false,
};

export type DistanceSansMarque = {
  distM: number;          // distance du nid
  sigM: number;           // précision (écart-type) si le séjour au nid supposé est le bon
  mParS: number;          // mètres d'erreur par seconde d'erreur sur le séjour au nid supposé
  couples: number;        // couples départ-retour accordés sur cette distance
  rapport: number;        // accord / plus haut accord du hasard
  sure: boolean;
  /** Part des couples retenus dont les empreintes se ressemblent (null : moins de 5 couples en portent). Proche de 1 :
   *  l'empreinte se répète d'un trajet à l'autre et peut servir (réglage `empreinte`). Bien en dessous : ne pas s'en servir. */
  ressemblance: number | null;
};

type Couples = { n: number; d: Float64Array; k: Float64Array; q: Float64Array; i: Int32Array; j: Int32Array; p: Float64Array; kMax: number; qMax: number };

/** Tous les couples (départ, retour plus tard) dont la distance tombe entre 20 m et maxM, rangés par distance. */
function couplesDe(departs: Passage[], arrivees: Passage[], tArr: Float64Array, r: ReglagesSansMarque): Couples {
  const L: { d: number; k: number; q: number; i: number; j: number; p: number }[] = [];
  for (let i = 0; i < departs.length; i++) {
    const D = departs[i];
    for (let j = 0; j < arrivees.length; j++) {
      const A = arrivees[j], duree = tArr[j] - D.t;
      if (duree <= 20) continue;
      const k = 1 / (1 / D.v + 1 / A.v), d = (duree - r.sejourS) * k;
      if (!(d > 20 && d < r.maxM * 1.3)) continue;
      // empreinte : le départ et le retour se ressemblent-ils, grandeur par grandeur ? (écart de deux mesures :
      // écart-type √2 ; on admet jusqu'à 3,5, soit 2,5 écarts-types). p : 1 oui, 0 non, −1 pas d'empreinte commune.
      let p = -1;
      if (D.e && A.e) for (let c = 0; c < Math.min(D.e.length, A.e.length); c++) {
        const a = D.e[c], b = A.e[c];
        if (a == null || b == null) continue;
        if (Math.abs(a - b) > 3.5) { p = 0; break; }
        p = 1;
      }
      if (r.empreinte && p === 0) continue;
      L.push({ d, k, q: Math.sqrt(1 / (D.v * D.v) + 1 / (A.v * A.v)), i, j, p });
    }
  }
  L.sort((a, b) => a.d - b.d);
  const n = L.length, C: Couples = { n, d: new Float64Array(n), k: new Float64Array(n), q: new Float64Array(n), i: new Int32Array(n), j: new Int32Array(n), p: new Float64Array(n), kMax: 0, qMax: 0 };
  L.forEach((c, x) => { C.d[x] = c.d; C.k[x] = c.k; C.q[x] = c.q; C.i[x] = c.i; C.j[x] = c.j; C.p[x] = c.p; if (c.k > C.kMax) C.kMax = c.k; if (c.q > C.qMax) C.qMax = c.q; });
  return C;
}

/** Appariement un pour un des couples qui s'accordent sur la distance x (les meilleurs d'abord).
 *  Rend l'accord (somme des notes des couples retenus) et, si demandé, la liste de ces couples. */
function apparier(C: Couples, x: number, nd: number, na: number, r: ReglagesSansMarque, retenus?: number[]): number {
  // largeur de l'accord pour un couple : son séjour au nid (en secondes) et ses deux vitesses, ramenés en mètres
  const large = (c: number) => C.k[c] * Math.hypot(r.sigSejourS, r.erreurVitesse * x * C.q[c]);
  const portee = 3 * C.kMax * Math.hypot(r.sigSejourS, r.erreurVitesse * x * C.qMax);
  let lo = 0, hi = C.n;
  while (lo < hi) { const m = (lo + hi) >> 1; if (C.d[m] < x - portee) lo = m + 1; else hi = m; }
  const cand: [number, number][] = [];
  for (let c = lo; c < C.n && C.d[c] <= x + portee; c++) {
    const u = (C.d[c] - x) / large(c);
    if (u > -3 && u < 3) { const note = Math.exp(-0.5 * u * u); if (note > 0.05) cand.push([note, c]); }
  }
  cand.sort((a, b) => b[0] - a[0]);
  const prisD = new Uint8Array(nd), prisA = new Uint8Array(na);
  let accord = 0;
  for (const [note, c] of cand) {
    if (prisD[C.i[c]] || prisA[C.j[c]]) continue;
    prisD[C.i[c]] = 1; prisA[C.j[c]] = 1; accord += note;
    if (retenus && note > 0.3) retenus.push(c);
  }
  return accord;
}

const mediane = (v: number[]) => { const s = [...v].sort((a, b) => a - b); return s.length ? (s.length % 2 ? s[(s.length - 1) / 2] : (s[s.length / 2 - 1] + s[s.length / 2]) / 2) : NaN; };

/** Distance d'un nid d'après les départs et les retours d'un couloir, sans marque. null : pas de réponse (trop peu de
 *  vols, ou accord qui ne dépasse pas assez le hasard). */
export function distanceSansMarque(departs: Passage[], arrivees: Passage[], reglages: Partial<ReglagesSansMarque> = {}): DistanceSansMarque | null {
  const r = { ...SANS_MARQUE, ...reglages };
  const nd = departs.length, na = arrivees.length;
  if (nd < r.couplesMin || na < r.couplesMin) return null;
  const grille: number[] = [];
  for (let x = 30; x <= r.maxM; x += Math.max(4, 0.02 * x)) grille.push(x);
  const vraiT = Float64Array.from(arrivees, (a) => a.t);
  const C = couplesDe(departs, arrivees, vraiT, r);
  if (C.n < r.couplesMin) return null;
  const vrai = grille.map((x) => apparier(C, x, nd, na, r));
  // le hasard : mêmes vols, retours déplacés chacun de ± gigueS (générateur à graine fixe)
  let g = 0x2f6e2b1;
  const alea = () => { g = (g + 0x6d2b79f5) >>> 0; let t = g; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
  const tirages: number[][] = [];
  for (let s = 0; s < r.tirages; s++) {
    // jamais moins d'un tiers du déplacement maximal : un retour à peine déplacé garderait son vrai départ
    const t = Float64Array.from(vraiT, (x) => { const u = 2 * alea() - 1; return x + r.gigueS * (u < 0 ? -1 : 1) * (1 / 3 + (2 / 3) * Math.abs(u)); });
    const Cs = couplesDe(departs, arrivees, t, r);
    tirages.push(grille.map((x) => apparier(Cs, x, nd, na, r)));
  }
  const hasard = grille.map((_, k) => tirages.reduce((a, t) => a + t[k], 0) / r.tirages);
  // accord au-dessus du hasard, rapporté à sa dispersion (une somme de n notes varie comme √n) : sans cela les grandes
  // distances, où les couples de hasard sont les plus nombreux, donneraient les plus hauts sommets
  const net = (accord: number, fond: number) => (accord - fond) / Math.sqrt(fond + 1);
  // plus haut accord du hasard : chaque tirage contre la moyenne des autres, partout sur la grille
  let plafond = 0;
  for (let s = 0; s < r.tirages; s++) for (let k = 0; k < grille.length; k++) {
    const z = net(tirages[s][k], (hasard[k] * r.tirages - tirages[s][k]) / (r.tirages - 1));
    if (z > plafond) plafond = z;
  }
  const exces = vrai.map((v, k) => net(v, hasard[k]));
  let kMax = 0;
  for (let k = 1; k < grille.length; k++) if (exces[k] > exces[kMax]) kMax = k;
  if (!(exces[kMax] > 0)) return null;
  // double trajet : la plus petite distance dont l'accord est un sommet et vaut une bonne part du meilleur
  let k0 = kMax;
  for (let k = 1; k < kMax; k++) {
    if (exces[k] >= r.fondamentale * exces[kMax] && exces[k] >= exces[k - 1] && exces[k] >= exces[k + 1]) { k0 = k; break; }
  }
  const rapport = exces[k0] / Math.max(plafond, 0.5);
  if (rapport < r.seuil) return null;
  const retenus: number[] = [];
  apparier(C, grille[k0], nd, na, r, retenus);
  if (retenus.length < r.couplesMin) return null;
  const ds = retenus.map((c) => C.d[c]), distM = mediane(ds), connus = retenus.filter((c) => C.p[c] >= 0);
  const ecart = 1.4826 * mediane(ds.map((d) => Math.abs(d - distM))), mParS = mediane(retenus.map((c) => C.k[c]));
  return {
    // dispersion des couples, doublée (les couples retenus sont les mieux accordés), et 5 s de séjour au nid : ce qui
    // est propre à chaque frelon ne se moyenne pas d'un couple à l'autre. Étalonné sur les frelons simulés.
    distM, sigM: Math.hypot((2 * ecart) / Math.sqrt(retenus.length), 5 * mParS), mParS,
    couples: retenus.length, rapport, sure: rapport >= r.seuilSur && retenus.length >= 6,
    ressemblance: connus.length >= 5 ? connus.filter((c) => C.p[c] === 1).length / connus.length : null,
  };
}

/** La caméra d'appât seule (pas de barre, donc ni vitesse ni couloir) : mêmes calculs avec des vitesses supposées.
 *  La distance n'est alors connue qu'à la dispersion des vitesses près (un tiers environ). */
export function distanceAppatSeul(departsS: number[], arriveesS: number[], vAller = 4.06, vRetour = 6.66, reglages: Partial<ReglagesSansMarque> = {}): DistanceSansMarque | null {
  return distanceSansMarque(departsS.map((t) => ({ t, v: vAller })), arriveesS.map((t) => ({ t, v: vRetour })), { erreurVitesse: 0.33, ...reglages });
}
