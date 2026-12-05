/**
 * Frelon posé ou en vol, d'après la stabilité du signal : un tag immobile donne un niveau stable d'une seconde à
 * l'autre, un tag en vol un niveau qui saute. N'a de sens que si le récepteur ne bouge pas (voiture à l'arrêt).
 * Seuils posés à l'estime, à régler sur une sortie enregistrée : l'indication est donnée comme telle.
 * Sans dépendance au téléphone (testé).
 */
export type Niveaux = { t: number; niv: number }[];
/** Garde les niveaux des 20 dernières secondes (12 au plus) ; repart de zéro si le récepteur bouge ou après 5 s de silence. */
export function noterNiveau(h: Niveaux | undefined, t: number, niv: number, recepteurImmobile: boolean): Niveaux {
  if (!recepteurImmobile || niv <= -127) return [];
  const g = (h ?? []).filter((x) => t - x.t <= 20000);
  if (g.length && t - g[g.length - 1].t > 5000) return [{ t, niv }];
  return [...g, { t, niv }].slice(-12);
}
export const POSE_SOUS_DB = 1.2, VOL_DESSUS_DB = 3;
/** « pose » : écart médian entre niveaux successifs sous 1,2 dB ; « vol » : au-dessus de 3 dB ; null : pas assez de
 *  mesures (8), signal trop faible pour juger (sous −95 dBm), ou entre les deux. */
export function mouvement(h: Niveaux | undefined, t: number): 'pose' | 'vol' | null {
  const g = (h ?? []).filter((x) => t - x.t <= 20000);
  if (g.length < 8) return null;
  const d: number[] = []; let mx = -200;
  for (let i = 1; i < g.length; i++) { d.push(Math.abs(g[i].niv - g[i - 1].niv)); mx = Math.max(mx, g[i].niv); }
  if (mx < -95) return null;
  d.sort((a, b) => a - b);
  const med = d.length % 2 ? d[d.length >> 1] : (d[d.length / 2 - 1] + d[d.length / 2]) / 2;
  return med < POSE_SOUS_DB ? 'pose' : med > VOL_DESSUS_DB ? 'vol' : null;
}
