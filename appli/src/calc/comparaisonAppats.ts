/**
 * Deux appâts côte à côte, lequel attire le plus ? (docs/ETUDE_APPAT_SEMAINE.md)
 * La caméra d'appât compte les visites sur chacun, jour après jour ; les deux coupelles échangent leurs places chaque
 * jour, pour que la place ne compte pas. Les visites d'une journée ne sont pas indépendantes (ce sont quelques frelons
 * fidèles qui reviennent) : on raisonne donc sur les journées, pas sur les visites.
 * - Chaque journée donne le logarithme du rapport des visites (A sur B).
 * - Moyenne des journées « A à gauche » et moyenne des journées « A à droite », puis moyenne des deux : l'effet de la
 *   place s'annule.
 * - Intervalle à 95 % d'après la dispersion d'une journée à l'autre (loi de Student). Verdict seulement s'il exclut
 *   l'égalité.
 * Module pur. Testé.
 */

export type JourAppats = { a: number; b: number; aGauche: boolean };   // visites comptées ce jour-là sur A et sur B
export type ComparaisonAppats = {
  rapport: number;        // visites sur A / visites sur B, effet de la place retiré
  bas: number; haut: number;   // intervalle à 95 %
  place: number;          // visites à gauche / visites à droite, à appât égal
  jours: number;
  dispersion: number;     // écart-type du logarithme du rapport d'une journée à l'autre
  verdict: 'A' | 'B' | 'indécis';
};

// quantiles de Student à 97,5 % et à 80 % pour 1 à 30 degrés de liberté, puis loi normale
const T975 = [12.706, 4.303, 3.182, 2.776, 2.571, 2.447, 2.365, 2.306, 2.262, 2.228, 2.201, 2.179, 2.16, 2.145, 2.131, 2.12, 2.11, 2.101, 2.093, 2.086, 2.08, 2.074, 2.069, 2.064, 2.06, 2.056, 2.052, 2.048, 2.045, 2.042];
const T80 = [1.376, 1.061, 0.978, 0.941, 0.92, 0.906, 0.896, 0.889, 0.883, 0.879, 0.876, 0.873, 0.87, 0.868, 0.866, 0.865, 0.863, 0.862, 0.861, 0.86, 0.859, 0.858, 0.858, 0.857, 0.856, 0.856, 0.855, 0.855, 0.854, 0.854];
const t975 = (ddl: number) => (ddl < 1 ? Infinity : ddl <= 30 ? T975[ddl - 1] : 1.96);
const t80 = (ddl: number) => (ddl < 1 ? Infinity : ddl <= 30 ? T80[ddl - 1] : 0.842);

/** null : moins de 4 journées utilisables (au moins 5 visites en tout), ou pas au moins 2 journées de chaque côté. */
export function comparerAppats(jours: JourAppats[]): ComparaisonAppats | null {
  const y = jours.filter((j) => j.a + j.b >= 5).map((j) => ({ g: j.aGauche, v: Math.log((j.a + 0.5) / (j.b + 0.5)) }));
  const G = y.filter((x) => x.g).map((x) => x.v), D = y.filter((x) => !x.g).map((x) => x.v);
  if (G.length < 2 || D.length < 2) return null;
  const moy = (v: number[]) => v.reduce((a, b) => a + b, 0) / v.length;
  const mg = moy(G), md = moy(D), ddl = G.length + D.length - 2;
  // dispersion commune d'une journée à l'autre, autour de la moyenne de son côté
  const s2 = (G.reduce((a, v) => a + (v - mg) ** 2, 0) + D.reduce((a, v) => a + (v - md) ** 2, 0)) / ddl;
  const centre = (mg + md) / 2, es = Math.sqrt(s2 * (1 / G.length + 1 / D.length)) / 2, demi = t975(ddl) * es;
  const bas = Math.exp(centre - demi), haut = Math.exp(centre + demi);
  return {
    rapport: Math.exp(centre), bas, haut, place: Math.exp((mg - md) / 2), jours: G.length + D.length, dispersion: Math.sqrt(s2),
    verdict: bas > 1 ? 'A' : haut < 1 ? 'B' : 'indécis',
  };
}

/** Nombre de journées (pair, places échangées chaque jour) pour voir, 8 fois sur 10, qu'un appât attire `rapport` fois
 *  plus que l'autre, si le rapport d'une journée varie de `dispersion` (écart-type de son logarithme). */
export function joursNecessaires(rapport: number, dispersion: number): number {
  const effet = Math.abs(Math.log(rapport));
  if (!(effet > 0)) return Infinity;
  for (let n = 4; n <= 200; n += 2) if (((t975(n - 2) + t80(n - 2)) * dispersion) / effet <= Math.sqrt(n)) return n;
  return Infinity;
}
