/**
 * Recherche du nid par le drone, guidée par les mesures de la nacelle (étape 1 : calcul seul, sans commande du drone).
 *
 * Carte de probabilité du nid : grille de positions (x, y tous les 5 m), de hauteurs du nid (0 à 30 m) et de niveaux
 * à 1 m du tag (P0, inconnu). Chaque trame de la nacelle (position et hauteur du drone, niveau du tag ou « pas
 * entendu ») met la carte à jour. Modèle : niveau = P0 − 22·log10(d3D) ± 6 dB, avec deux réalités du terrain :
 * - le frelon porteur du tag n'est pas toujours au nid (il chasse) : un « pas entendu » ne dit pas que le nid est loin,
 *   et un niveau peut venir d'ailleurs (part de mesures aberrantes) ;
 * - au-dessus des arbres, la propagation est proche de l'espace libre (exposant tenu à 2,2, comme calc/vol.ts) ;
 * - le frelon peut chasser longtemps au même endroit (devant un rucher, là où il a été marqué) et y être entendu. Les
 *   niveaux seuls ne distinguent pas un nid d'un lieu de chasse ; mais on sait où le frelon a été marqué : ces lieux
 *   connus sont des sources possibles des trames (avec un poids appris), et le nid n'y est pas (30 m). Un niveau qui
 *   vient du rucher ne tire plus le nid vers lui. Un lieu de chasse inconnu reste traité en mesures aberrantes, et la
 *   vérification finale (croix autour du nid annoncé) écarte un faux nid ;
 * - le tag dit s'il est dans le noir (octet d'état, bit « au nid », calc/activite.ts) : une trame « au nid » vient du
 *   nid presque à coup sûr (poids fort, presque pas d'aberrantes) ; une trame « dehors » vient d'ailleurs et ne dit
 *   rien de la position du nid (ignorée). Sans cet octet (tag ancien, état inconnu), tout ce qui précède s'applique.
 *
 * Point suivant : parmi des points autour du drone et vers les endroits probables, celui qui apprend le plus
 * (écart attendu des niveaux prévus par les hypothèses encore possibles, rapporté au bruit) pour le moins de temps
 * de trajet. Fin quand le nid tient dans un cercle de `rayonFinM` (95 %).
 * Sans dépendance au téléphone (testé par scripts/sim_recherche.ts).
 */

export type XY = { x: number; y: number };
export type ReglagesRecherche = {
  pasM: number; rayonM: number; hauteursNid: number[]; p0: number[];
  sigmaDb: number; seuilDb: number; exposant: number;
  pAbsent: number; pAberrant: number;
  /** poids de chaque trame (< 1) : les trames successives ne sont pas indépendantes (évanouissements, frelon parti
   *  chasser pendant des minutes) et le modèle est approché ; sans ce poids, la carte devient trop sûre d'elle */
  confiance: number;
  /** trames « au nid » (octet d'état du tag) : poids et part d'aberrantes (feuillage sombre pris pour le nid) */
  confianceNid: number; pAberrantNid: number;
  /** part des trames entendues qui viennent d'un lieu de chasse connu quand le frelon y chasse ; a priori « il ne
   *  chasse à aucun des lieux connus » ; hauteur de chasse (devant les ruches) */
  partChasse: number; pSansLieu: number; hauteurChasse: number;
  hauteurVolM: number; hauteursVol: number[]; vitesse: number; arretS: number; rayonFinM: number;
  /** vérification finale : bras de la croix (mini, et facteur de la hauteur au-dessus du nid), trames par point, marge */
  brasMinM: number; brasFacteur: number; tramesParPoint: number; margeCentreDb: number;
};
export const RECHERCHE_DEFAUT: ReglagesRecherche = {
  pasM: 5, rayonM: 180, hauteursNid: [0, 5, 10, 15, 20, 25, 30], p0: [-64, -60, -56, -52, -48, -44, -40],
  sigmaDb: 6, seuilDb: -100, exposant: 2.2,
  pAbsent: 0.4, pAberrant: 0.2, confiance: 0.35, confianceNid: 0.6, pAberrantNid: 0.08,
  partChasse: 0.4, pSansLieu: 0.5, hauteurChasse: 1.5,
  hauteurVolM: 40, hauteursVol: [30, 45], vitesse: 5, arretS: 4, rayonFinM: 10,
  brasMinM: 25, brasFacteur: 1.3, tramesParPoint: 6, margeCentreDb: 0.5,
};

/** Le soir (ou à l'aube) : le frelon est rentré et ne bouge plus. Toutes les trames viennent du nid : presque pas
 *  d'absence, pas de lieu de chasse, moins d'aberrantes, chaque trame compte davantage. */
export const RECHERCHE_SOIR: ReglagesRecherche = { ...RECHERCHE_DEFAUT, pAbsent: 0.1, pAberrant: 0.1, partChasse: 0, confiance: 0.5 };

export type Carte = {
  r: ReglagesRecherche; n: number; lp: Float64Array; // log-probabilité de chaque hypothèse (x, y, z, P0)
  nMesures: number; nEntendu: number; nAuNid: number;
  /** trames entendues (position, hauteur, niveau), 3 000 dernières : vérification au-dessus du nid annoncé */
  entendues: { x: number; y: number; h: number; r: number }[];
  /** lieux de chasse connus (où le frelon a été marqué) : position et probabilité, et « aucun de ces lieux » */
  chasses: { xy: XY; p: number }[]; sansLieu: number;
  /** maximum de lp à la dernière mise à jour (normalisation sans repasser sur toute la carte) */
  lmax: number;
};
/** indices : ((iy * n + ix) * nz + iz) * np + ip */
const dims = (c: Carte) => ({ n: c.n, nz: c.r.hauteursNid.length, np: c.r.p0.length });
export const xyDe = (c: Carte, i: number): XY => ({ x: -c.r.rayonM + (i % c.n) * c.r.pasM, y: -c.r.rayonM + Math.floor(i / c.n) * c.r.pasM });

/** Carte de départ : estimation venue de la voiture (centre, incertitude en m), en coordonnées locales autour du centre.
 *  `chassesConnues` : lieux où le frelon chasse (rucher, appât où il a été marqué), plus probables comme lieu de chasse
 *  et exclus comme nid (30 m). */
export function carteInitiale(errM: number, r: ReglagesRecherche = RECHERCHE_DEFAUT, chassesConnues: XY[] = []): Carte {
  const rayon = Math.min(250, Math.max(80, Math.ceil((3 * errM) / r.pasM) * r.pasM));
  const rr = { ...r, rayonM: rayon };
  const n = Math.round((2 * rayon) / r.pasM) + 1, nz = r.hauteursNid.length, np = r.p0.length;
  const lp = new Float64Array(n * n * nz * np);
  const s = Math.max(15, errM);
  for (let iy = 0; iy < n; iy++) for (let ix = 0; ix < n; ix++) {
    const x = -rayon + ix * r.pasM, y = -rayon + iy * r.pasM, d2 = x * x + y * y;
    const exclu = chassesConnues.some((q) => Math.hypot(x - q.x, y - q.y) < 30);
    const v = d2 > rayon * rayon || exclu ? -Infinity : -d2 / (2 * s * s);
    for (let k = 0; k < nz * np; k++) lp[(iy * n + ix) * nz * np + k] = v;
  }
  const sansLieu = chassesConnues.length ? r.pSansLieu : 1;
  const chasses = chassesConnues.map((xy) => ({ xy, p: (1 - sansLieu) / chassesConnues.length }));
  return { r: rr, n, lp, nMesures: 0, nEntendu: 0, nAuNid: 0, entendues: [], chasses, sansLieu, lmax: 0 };
}

/** A priori du terrain (calc/apriori.ts) : pèse chaque case selon ce que la carte y montre (arbres, bâtiment, eau, nu) et
 *  la hauteur supposée du nid. Peut s'appliquer après le début du vol (la réponse de la carte arrive quand elle peut) :
 *  c'est un produit, l'ordre ne compte pas. Renvoie false si la trame ne correspond pas à la carte. */
export function appliquerApriori(c: Carte, classes: Uint8Array, poids: (classe: number, hauteurNidM: number) => number): boolean {
  const { n, nz, np } = dims(c);
  if (classes.length !== n * n) return false;
  let m = -Infinity;
  for (let k = 0; k < n * n; k++) for (let iz = 0; iz < nz; iz++) {
    const w = poids(classes[k], c.r.hauteursNid[iz]);
    for (let ip = 0; ip < np; ip++) { const j = (k * nz + iz) * np + ip; c.lp[j] += w; if (c.lp[j] > m) m = c.lp[j]; }
  }
  c.lmax = m;
  return true;
}

const LN_SQRT2PI = 0.5 * Math.log(2 * Math.PI);
/** Φ, fonction de répartition de la loi normale (approximation d'Abramowitz-Stegun, 1e-7) */
function phi(z: number) {
  const t = 1 / (1 + 0.2316419 * Math.abs(z)), d = 0.3989423 * Math.exp((-z * z) / 2);
  const p = d * t * (0.3193815 + t * (-0.3565638 + t * (1.781478 + t * (-1.821256 + t * 1.330274))));
  return z > 0 ? 1 - p : p;
}

/** Une trame de la nacelle : drone en (x, y) local, hauteur h au-dessus du décollage ; rssi null = tag pas entendu.
 *  auNid : bit « dans le noir » de l'octet d'état du tag (true / false), null si inconnu (tag ancien, pas entendu). */
export function mesurer(c: Carte, drone: XY, h: number, rssi: number | null, auNid: boolean | null = null) {
  const { n, nz, np } = dims(c), r = c.r, lp = c.lp, a = 10 * r.exposant;
  if (rssi !== null && auNid === false) { c.nMesures++; c.nEntendu++; return; } // frelon dehors : ne situe pas le nid
  const nid = rssi !== null && auNid === true;
  const U = 1 / 60; // niveau aberrant : n'importe où sur 60 dB
  const dens = (e: number) => Math.exp(-0.5 * e * e - LN_SQRT2PI) / r.sigmaDb;
  // ce que les lieux de chasse connus expliqueraient de ce niveau, pour chaque puissance de tag (« aucun » : aberrant)
  const H = new Float64Array(np);
  const Lc = c.chasses.map((q) => a * Math.log10(Math.max(1, Math.hypot(q.xy.x - drone.x, q.xy.y - drone.y, h - r.hauteurChasse))));
  if (rssi !== null) for (let ip = 0; ip < np; ip++) {
    H[ip] = c.sansLieu * U;
    c.chasses.forEach((q, k) => { H[ip] += q.p * dens((rssi - (r.p0[ip] - Lc[k])) / r.sigmaDb); });
  }
  // sans lieu de chasse connu, rien à expliquer par eux : un poids ici ne ferait que diluer le signal du nid
  const wc = c.chasses.length && !nid ? r.partChasse : 0, k1 = (1 - r.pAberrant) * (1 - r.pAbsent);
  let nn = 0, sw = 0, sp = 0, nmax = -Infinity; // niveau prévu par la carte du nid (pour le lieu de chasse), puissance moyenne
  for (let iy = 0; iy < n; iy++) {
    const dy = -r.rayonM + iy * r.pasM - drone.y;
    for (let ix = 0; ix < n; ix++) {
      const base = (iy * n + ix) * nz * np;
      if (lp[base] === -Infinity) continue;
      const dx = -r.rayonM + ix * r.pasM - drone.x, d2 = dx * dx + dy * dy;
      for (let iz = 0; iz < nz; iz++) {
        const dz = h - r.hauteursNid[iz];
        const L = a * Math.log10(Math.max(1, Math.sqrt(d2 + dz * dz)));
        for (let ip = 0; ip < np; ip++) {
          const j = base + iz * np + ip, pred = r.p0[ip] - L;
          let v: number;
          if (rssi === null) v = Math.log(r.pAbsent + (1 - r.pAbsent) * phi((r.seuilDb - pred) / r.sigmaDb));
          else {
            const g = dens((rssi - pred) / r.sigmaDb), w = Math.exp(lp[j] - c.lmax);
            nn += w * g; sw += w; sp += w * r.p0[ip];
            v = nid ? Math.log((1 - r.pAberrantNid) * g + r.pAberrantNid * U + 1e-12)
              : Math.log(k1 * ((1 - wc) * g + wc * H[ip]) + r.pAberrant * U + 1e-12);
          }
          lp[j] += (nid ? r.confianceNid : r.confiance) * v;
          if (lp[j] > nmax) nmax = lp[j];
        }
      }
    }
  }
  c.lmax = nmax;
  if (rssi !== null && !nid && sw > 0 && c.chasses.length) {
    // poids des lieux de chasse : chacun explique la trame avec la puissance moyenne du tag, le reste vient du nid
    nn /= sw; const p0 = sp / sw;
    let t = 0;
    c.chasses.forEach((q, k) => { q.p *= Math.pow(k1 * ((1 - wc) * nn + wc * dens((rssi - (p0 - Lc[k])) / r.sigmaDb)) + r.pAberrant * U, r.confiance); t += q.p; });
    c.sansLieu *= Math.pow(k1 * ((1 - wc) * nn + wc * U) + r.pAberrant * U, r.confiance); t += c.sansLieu;
    c.chasses.forEach((q) => { q.p /= t; }); c.sansLieu /= t;
  }
  c.nMesures++;
  if (nid) c.nAuNid++;
  if (rssi !== null) { c.nEntendu++; c.entendues.push({ x: drone.x, y: drone.y, h, r: rssi }); if (c.entendues.length > 3000) c.entendues.shift(); }
}

export type Etat = { centre: XY; map: XY; rayon95: number; hauteurNid: number; p0: number; poids: Float64Array };
/** Probabilités normalisées par case (x, y), meilleure case, centre, rayon contenant 95 % autour du centre. */
export function etat(c: Carte): Etat {
  const { n, nz, np } = dims(c), k = nz * np, lp = c.lp;
  let m = -Infinity; for (let i = 0; i < lp.length; i++) if (lp[i] > m) m = lp[i];
  const w = new Float64Array(n * n); let s = 0, sx = 0, sy = 0, best = 0, bi = 0;
  const wz = new Float64Array(nz), wp = new Float64Array(np);
  for (let i = 0; i < n * n; i++) {
    let t = 0;
    for (let j = 0; j < k; j++) { const v = Math.exp(lp[i * k + j] - m); t += v; wz[Math.floor(j / np)] += v; wp[j % np] += v; }
    w[i] = t; s += t;
    const p = xyDe(c, i); sx += t * p.x; sy += t * p.y;
    if (t > best) { best = t; bi = i; }
  }
  for (let i = 0; i < w.length; i++) w[i] /= s;
  const centre = { x: sx / s, y: sy / s };
  // rayon 95 % : cases triées par distance au centre
  const d = Array.from({ length: n * n }, (_, i) => { const p = xyDe(c, i); return [Math.hypot(p.x - centre.x, p.y - centre.y), w[i]] as const; })
    .filter(([, v]) => v > 0).sort((u, v) => u[0] - v[0]);
  let cum = 0, r95 = c.r.rayonM; for (const [dd, v] of d) { cum += v; if (cum >= 0.95) { r95 = dd; break; } }
  const iz = wz.indexOf(Math.max(...wz)), ip = wp.indexOf(Math.max(...wp));
  return { centre, map: xyDe(c, bi), rayon95: Math.max(c.r.pasM / 2, r95), hauteurNid: c.r.hauteursNid[iz], p0: c.r.p0[ip], poids: w };
}

/** tirage de `k` hypothèses complètes (x, y, z, P0) selon la carte (graine fixe : calcul reproductible) */
function tirer(c: Carte, k: number, graine = 1): { x: number; y: number; z: number; p0: number }[] {
  const { n, nz, np } = dims(c), lp = c.lp;
  let m = -Infinity; for (let i = 0; i < lp.length; i++) if (lp[i] > m) m = lp[i];
  const cum = new Float64Array(lp.length); let s = 0;
  for (let i = 0; i < lp.length; i++) { s += Math.exp(lp[i] - m); cum[i] = s; }
  let g = graine; const alea = () => { g = (g * 1103515245 + 12345) % 2147483648; return g / 2147483648; };
  const out: { x: number; y: number; z: number; p0: number }[] = [];
  for (let t = 0; t < k; t++) {
    const u = alea() * s; let lo = 0, hi = lp.length - 1;
    while (lo < hi) { const mid = (lo + hi) >> 1; if (cum[mid] < u) lo = mid + 1; else hi = mid; }
    const ip = lo % np, iz = Math.floor(lo / np) % nz, ixy = Math.floor(lo / (np * nz));
    out.push({ ...xyDe(c, ixy), z: c.r.hauteursNid[iz], p0: c.r.p0[ip] });
  }
  void n;
  return out;
}

export type Proposition = { cible: XY; h: number; gain: number; tempsS: number; fini: boolean; etat: Etat };
/** Prochain point à rejoindre depuis la position du drone (x, y local, hauteur h). */
export function prochainPoint(c: Carte, drone: XY, h: number): Proposition {
  const e = etat(c), r = c.r;
  if (e.rayon95 <= r.rayonFinM && (c.nEntendu >= 15 || c.nAuNid >= 8)) {
    // vérification : il faut être passé tout près du nid annoncé et y avoir entendu le tag au niveau attendu (un frelon
    // entendu ailleurs pendant qu'il chasse, ou le doute entre hauteur du nid et puissance du tag, peuvent faire croire
    // à un nid sûr au mauvais endroit)
    const hv = Math.max(r.hauteursVol[0], e.hauteurNid + 10);
    // bras de la croix : assez loin pour que le niveau baisse nettement même au-dessus d'un nid bas (2 m sous 30 m de vol)
    const db = Math.max(r.brasMinM, Math.round(r.brasFacteur * (hv - e.hauteurNid)));
    const attendu = (m: { x: number; y: number; h: number }) => e.p0 - 10 * r.exposant * Math.log10(Math.max(1, Math.hypot(m.x - e.map.x, m.y - e.map.y, m.h - e.hauteurNid)));
    // trames prises plus près d'un lieu de chasse connu que du nid annoncé : elles ne disent rien du nid
    const duNid = (m: { x: number; y: number; h: number }) => c.chasses.every((q) => Math.hypot(m.x - q.xy.x, m.y - q.xy.y) > Math.hypot(m.x - e.map.x, m.y - e.map.y) + 10);
    const entendues = c.entendues.filter(duNid);
    const pres = entendues.filter((m) => Math.hypot(m.x - e.map.x, m.y - e.map.y) < 15);
    const bons = pres.filter((m) => m.r >= attendu(m) - 6).length;
    // puis une croix de 4 points autour : le niveau moyen doit culminer au centre (moyennes et non maxima : le drone
    // reste plus longtemps au nid annoncé, ses maxima y seraient forcément plus forts)
    if (pres.length >= r.tramesParPoint) {
      const moy = (l: { r: number }[]) => l.reduce((t, m) => t + m.r, 0) / l.length;
      const bras = [[0, db], [db, 0], [0, -db], [-db, 0]].map(([dx, dy]) => ({ x: e.map.x + dx, y: e.map.y + dy }));
      for (const p of bras) {
        const l = entendues.filter((m) => Math.hypot(m.x - p.x, m.y - p.y) < 8 && Math.abs(m.h - hv) < 5);
        if (l.length < r.tramesParPoint && Math.hypot(p.x, p.y) <= r.rayonM)
          return { cible: p, h: hv, gain: 0, tempsS: Math.hypot(p.x - drone.x, p.y - drone.y) / r.vitesse + r.arretS, fini: false, etat: e };
      }
      const ici = pres.filter((m) => Math.abs(m.h - hv) < 5);
      const centre = ici.length ? moy(ici) : -200;
      const moyBras = bras.map((p) => { const l = entendues.filter((m) => Math.hypot(m.x - p.x, m.y - p.y) < 8 && Math.abs(m.h - hv) < 5); return l.length ? moy(l) : -200; });
      const max = Math.max(...moyBras);
      if (bons >= 3 && ici.length >= r.tramesParPoint && centre >= max - r.margeCentreDb) return { cible: e.map, h: hv, gain: 0, tempsS: 0, fini: true, etat: e };
      if (centre < max - r.margeCentreDb) {
        // plus fort sur un bras : y retourner écouter (la carte se recale avec ces mesures)
        const p = bras[moyBras.indexOf(max)];
        return { cible: p, h: hv, gain: 0, tempsS: Math.hypot(p.x - drone.x, p.y - drone.y) / r.vitesse + r.arretS, fini: false, etat: e };
      }
    }
    return { cible: e.map, h: hv, gain: 0, tempsS: Math.hypot(e.map.x - drone.x, e.map.y - drone.y) / r.vitesse + r.arretS, fini: false, etat: e };
  }
  const hyp = tirer(c, 120, c.nMesures + 1), a = 10 * r.exposant;
  const cand: XY[] = [e.map, e.centre];
  for (const dist of [15, 30, 60, 100]) for (let k = 0; k < 12; k++) {
    const t = (k * Math.PI) / 6; cand.push({ x: drone.x + dist * Math.sin(t), y: drone.y + dist * Math.cos(t) });
  }
  for (const p of hyp.slice(0, 15)) cand.push({ x: p.x, y: p.y });
  let best: Proposition | null = null;
  for (const p of cand) {
    if (Math.hypot(p.x, p.y) > r.rayonM) continue;               // reste dans la zone de recherche
    for (const hv of r.hauteursVol) {
      // niveaux prévus au point par chaque hypothèse (« pas entendu » ramené au seuil) : leur dispersion = ce qu'on apprendrait
      let s = 0, s2 = 0;
      for (const q of hyp) {
        const pr = Math.max(r.seuilDb, q.p0 - a * Math.log10(Math.max(1, Math.hypot(p.x - q.x, p.y - q.y, hv - q.z))));
        s += pr; s2 += pr * pr;
      }
      const v = Math.max(0, s2 / hyp.length - (s / hyp.length) ** 2);
      const gain = 0.5 * Math.log(1 + v / (r.sigmaDb * r.sigmaDb));
      const t = Math.hypot(p.x - drone.x, p.y - drone.y) / r.vitesse + Math.abs(hv - h) / 3 + r.arretS;
      const score = gain / t;
      if (!best || score > best.gain / best.tempsS) best = { cible: p, h: hv, gain, tempsS: t, fini: false, etat: e };
    }
  }
  return best ?? { cible: e.map, h: r.hauteurVolM, gain: 0, tempsS: 0, fini: false, etat: e };
}
