/**
 * Relèvement radio d'un tag par le lobe de l'antenne (docs/ETUDE_STATION_RADIO.md).
 * Même calcul que le « tour sur place » du portatif (firmware/rx_v2/src/tour.c, firmware 1.9.0) : on cherche la
 * direction pour laquelle le lobe de l'antenne explique le mieux le niveau de chaque trame, reçue à un azimut connu.
 * Ici c'est la station qui le fait : le récepteur donne le niveau de chaque trame (lignes « f », commande « brut 1 »),
 * le plateau donne l'azimut. Deux différences avec le portatif :
 * - les trames viennent de plusieurs passes (plusieurs séjours du frelon au nid, plusieurs tours du soir) ; le niveau
 *   au sommet est libre pour chaque passe, parce que le tag ne se présente jamais deux fois pareil ;
 * - la précision est estimée d'après la courbure de l'ajustement, puis jamais annoncée sous un plancher (reflets).
 * Module pur, sans dépendance. Testé.
 */

/** Lobe d'une antenne : largeur à −3 dB (degrés) et plancher (dB sous le sommet, hors du lobe). */
export type Antenne = { ouvertureDeg: number; plancherDb: number };
/** Antenne directive d'origine du portatif et parabole grillagée de 24 dBi : mêmes valeurs que le firmware. */
export const ANTENNE_DIRECTIVE: Antenne = { ouvertureDeg: 60, plancherDb: 15 };
export const ANTENNE_PARABOLE: Antenne = { ouvertureDeg: 12, plancherDb: 22 };

/** Une trame reçue : azimut de l'antenne à cet instant, niveau (dB), numéro de passe. */
export type TrameAz = { azDeg: number; niveauDb: number; passe?: number };

export const ecartDeg = (a: number, b: number) => ((((a - b) % 360) + 540) % 360) - 180;
/** Gain du lobe à `ecart` degrés de son axe, en dB sous le sommet (0 dans l'axe, jamais sous −plancher). */
export function gainLobe(ecart: number, a: Antenne): number {
  const x = (2 * ecart) / a.ouvertureDeg, q = -3 * x * x;
  return q < -a.plancherDb ? -a.plancherDb : q;
}

/** Écart quadratique entre les trames et le lobe pointé vers `th`, le niveau au sommet étant libre pour chaque passe. */
function residu(trames: TrameAz[], th: number, a: Antenne, passes: number): number {
  const s = new Float64Array(passes), s2 = new Float64Array(passes), n = new Int32Array(passes);
  for (const t of trames) {
    const p = t.passe ?? 0, d = t.niveauDb - gainLobe(ecartDeg(th, t.azDeg), a);
    s[p] += d; s2[p] += d * d; n[p]++;
  }
  let r = 0;
  for (let p = 0; p < passes; p++) if (n[p]) r += s2[p] - (s[p] * s[p]) / n[p];
  return r;
}

export type Relevement = {
  azDeg: number;          // direction du tag
  sigDeg: number;         // précision annoncée (écart-type), jamais sous le plancher
  sigCalculDeg: number;   // précision d'après l'ajustement seul (bruit des trames) : optimiste
  n: number;              // trames utilisées
  passes: number;         // passes qui en ont fourni
  ecartDb: number;        // écart type des trames autour du lobe ajusté
  contrasteDb: number;    // niveau moyen près de la direction trouvée − niveau moyen à plus d'un lobe
  auBord: boolean;        // direction trouvée au bord du secteur balayé : balayer plus large
};

/**
 * Direction du tag d'après les trames. `plancherDeg` : précision en dessous de laquelle on n'annonce jamais (reflets,
 * erreur d'azimut) : 5° par défaut pour l'antenne directive sur un mât fixe, 2° pour la parabole. Supposé : à mesurer
 * avec un tag posé à un endroit connu.
 * null : moins de 4 trames, ou trames toutes au même azimut.
 */
export function ajusterLobe(trames: TrameAz[], a: Antenne = ANTENNE_DIRECTIVE, plancherDeg = Math.max(2, a.ouvertureDeg / 12)): Relevement | null {
  if (trames.length < 4) return null;
  // passes renumérotées de 0 à p − 1
  const num = new Map<number, number>();
  const T = trames.map((t) => { const k = t.passe ?? 0; if (!num.has(k)) num.set(k, num.size); return { azDeg: ((t.azDeg % 360) + 360) % 360, niveauDb: t.niveauDb, passe: num.get(k)! }; });
  const passes = num.size;
  // la direction n'est cherchée qu'à moins d'un demi-lobe d'une trame reçue : loin de toute trame, le lobe ajusté
  // serait à plat sur son plancher et n'importe quelle direction conviendrait
  const pres = (th: number) => T.some((t) => Math.abs(ecartDeg(th, t.azDeg)) <= a.ouvertureDeg / 2);
  let best = Infinity, bth = NaN;
  for (let th = 0; th < 360; th += 2) { if (!pres(th)) continue; const r = residu(T, th, a, passes); if (r < best) { best = r; bth = th; } }
  if (!Number.isFinite(bth)) return null;
  let fin = bth;
  for (let q = -8; q <= 8; q++) { const th = bth + q * 0.25; if (!pres(th)) continue; const r = residu(T, th, a, passes); if (r < best) { best = r; fin = th; } }
  const lib = T.length - passes - 1;
  if (lib < 2) return null;
  // précision : la variance du bruit (écart restant) divisée par la courbure de l'écart autour du minimum
  const d = a.ouvertureDeg / 10, courbure = (residu(T, fin + d, a, passes) + residu(T, fin - d, a, passes) - 2 * best) / (2 * d * d);
  if (!(courbure > 1e-9)) return null;
  const s2 = best / lib, sigCalcul = Math.sqrt(s2 / courbure);
  let sp = 0, np = 0, sl = 0, nl = 0, min = Infinity, max = -Infinity;
  for (const t of T) {
    const e = ecartDeg(t.azDeg, fin), ae = Math.abs(e);
    if (ae <= a.ouvertureDeg / 4) { sp += t.niveauDb; np++; } else if (ae >= a.ouvertureDeg) { sl += t.niveauDb; nl++; }
    if (e < min) min = e; if (e > max) max = e;
  }
  return {
    azDeg: ((fin % 360) + 360) % 360, sigDeg: Math.max(plancherDeg, sigCalcul), sigCalculDeg: sigCalcul, n: T.length, passes,
    ecartDb: Math.sqrt(s2), contrasteDb: np && nl ? sp / np - sl / nl : NaN,
    // au bord : aucune trame d'un côté de la direction trouvée (à un huitième de lobe près)
    auBord: min > -a.ouvertureDeg / 8 || max < a.ouvertureDeg / 8,
  };
}

/** Deux directions indépendantes du même nid (caméras et radio, par exemple) : moyenne pondérée, et désaccord.
 *  `desaccord` : écart en nombre d'écarts-types ; au-delà de 2,5, l'un des deux se trompe (détour du frelon, reflet). */
export function croiserDirections(a: { capDeg: number; sigDeg: number }, b: { capDeg: number; sigDeg: number }): { capDeg: number; sigDeg: number; ecartDeg: number; desaccord: number } {
  const e = ecartDeg(b.capDeg, a.capDeg), wa = 1 / (a.sigDeg * a.sigDeg), wb = 1 / (b.sigDeg * b.sigDeg);
  return { capDeg: (((a.capDeg + (e * wb) / (wa + wb)) % 360) + 360) % 360, sigDeg: Math.sqrt(1 / (wa + wb)), ecartDeg: e, desaccord: Math.abs(e) / Math.hypot(a.sigDeg, b.sigDeg) };
}
