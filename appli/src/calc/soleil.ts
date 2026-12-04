/** Hauteur du soleil et heure de son coucher (formules de la NOAA, à la minute près) : sert à proposer la recherche
 *  « du soir » au drone (frelon rentré au nid) et à rappeler l'heure limite de vol. Sans dépendance au téléphone (testé). */
const R = Math.PI / 180;
function jour(tMs: number) {
  const d = tMs / 86400000 - 10957.5;                       // jours depuis le 1er janvier 2000 à 12 h TU
  const g = (357.529 + 0.98560028 * d) * R, q = 280.459 + 0.98564736 * d;
  const L = (q + 1.915 * Math.sin(g) + 0.02 * Math.sin(2 * g)) * R, e = (23.439 - 0.00000036 * d) * R;
  const decl = Math.asin(Math.sin(e) * Math.sin(L));
  const ad = Math.atan2(Math.cos(e) * Math.sin(L), Math.cos(L)) / R;
  const eqMin = 4 * ((((q - ad) % 360) + 540) % 360 - 180);  // équation du temps (min)
  return { decl, eqMin };
}
/** Hauteur du soleil au-dessus de l'horizon (degrés). */
export function hauteurSoleil(lat: number, lon: number, tMs: number): number {
  const { decl, eqMin } = jour(tMs);
  const minTU = (tMs % 86400000) / 60000, h = ((minTU + eqMin + 4 * lon) / 4 - 180) * R; // angle horaire
  return Math.asin(Math.sin(lat * R) * Math.sin(decl) + Math.cos(lat * R) * Math.cos(decl) * Math.cos(h)) / R;
}
/** Coucher du soleil du jour de `tMs` (heure en ms), null sans coucher ce jour-là (régions polaires). */
export function coucherSoleil(lat: number, lon: number, tMs: number): number | null {
  const { decl, eqMin } = jour(tMs);
  const c = (Math.sin(-0.833 * R) - Math.sin(lat * R) * Math.sin(decl)) / (Math.cos(lat * R) * Math.cos(decl));
  if (c < -1 || c > 1) return null;
  const minTU = 720 - 4 * lon - eqMin + (Math.acos(c) / R) * 4;
  // jour civil du lieu : minuit TU du jour où il est midi au lieu
  const minuit = Math.floor((tMs + lon * 240000) / 86400000) * 86400000;
  return minuit + Math.round(minTU) * 60000;
}
/** Soleil bas (moins de 10°) : le frelon marqué est sans doute rentré, ou pas encore sorti. */
export const soleilBas = (lat: number, lon: number, tMs: number) => hauteurSoleil(lat, lon, tMs) < 10;
