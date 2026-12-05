/**
 * Position et hauteur d'un nid par deux visées de la caméra du drone (ou plus). À chaque visée on touche le nid sur la
 * vidéo : la position du drone, son cap, l'inclinaison de la caméra et l'endroit touché donnent une demi-droite ;
 * le nid est le point le plus proche de toutes les demi-droites. Sans tag ni radio : sert aussi l'hiver, quand les nids
 * se voient dans les arbres nus.
 * Champ de la caméra du Phantom 4 Pro en vidéo 16:9 (objectif 24 mm équivalent, 84° en diagonale du capteur 3:2) :
 * 73,7° en largeur, 45,7° en hauteur. La caméra suit le cap du drone (pas de lacet propre).
 * La hauteur est comptée depuis le point de décollage, comme celle du drone.
 * Sans dépendance au téléphone (testé).
 */
export const CHAMP_L_DEG = 73.7, CHAMP_H_DEG = 45.7;
/** u, v : endroit touché dans l'image, de −1 (gauche, haut) à +1 (droite, bas). */
export type Visee = { lat: number; lon: number; h: number; capDeg: number; tangageDeg: number; u: number; v: number };
export type NidVise = { lat: number; lon: number; hauteurM: number; errM: number; ecartM: number; angleDeg: number; distM: number };

const R = Math.PI / 180, KY = 111320;
type V3 = [number, number, number]; // est, nord, haut
/** Demi-droite d'une visée, en mètres autour de (lat0, lon0). */
export function demiDroite(s: Visee, lat0: number, lon0: number): { o: V3; d: V3 } {
  const psi = s.capDeg * R, th = s.tangageDeg * R, kx = KY * Math.cos(lat0 * R);
  const av: V3 = [Math.cos(th) * Math.sin(psi), Math.cos(th) * Math.cos(psi), Math.sin(th)];       // axe de la caméra
  const dr: V3 = [Math.cos(psi), -Math.sin(psi), 0];                                               // vers la droite de l'image
  const bas: V3 = [Math.sin(th) * Math.sin(psi), Math.sin(th) * Math.cos(psi), -Math.cos(th)];     // vers le bas de l'image
  const a = Math.tan((CHAMP_L_DEG / 2) * R) * s.u, b = Math.tan((CHAMP_H_DEG / 2) * R) * s.v;
  const d: V3 = [av[0] + a * dr[0] + b * bas[0], av[1] + a * dr[1] + b * bas[1], av[2] + a * dr[2] + b * bas[2]];
  const n = Math.hypot(d[0], d[1], d[2]);
  return { o: [(s.lon - lon0) * kx, (s.lat - lat0) * KY, s.h], d: [d[0] / n, d[1] / n, d[2] / n] };
}

/** Point le plus proche de toutes les demi-droites. null : moins de 2 visées, visées trop parallèles (moins de 8°
 *  entre elles) ou point derrière une caméra. errM : écart entre les visées + 1,5° d'imprécision de visée rapportés à
 *  la distance et à l'angle entre les visées. */
export function croiserVisees(v: Visee[]): NidVise | null {
  if (v.length < 2) return null;
  const lat0 = v[0].lat, lon0 = v[0].lon, L = v.map((s) => demiDroite(s, lat0, lon0));
  let angle = 0;
  for (let i = 0; i < L.length; i++) for (let j = i + 1; j < L.length; j++) {
    const c = Math.abs(L[i].d[0] * L[j].d[0] + L[i].d[1] * L[j].d[1] + L[i].d[2] * L[j].d[2]);
    angle = Math.max(angle, Math.acos(Math.min(1, c)) / R);
  }
  if (angle < 8) return null;
  // Σ (I − d dᵀ) p = Σ (I − d dᵀ) o
  const A = [[0, 0, 0], [0, 0, 0], [0, 0, 0]], B = [0, 0, 0];
  for (const { o, d } of L) for (let i = 0; i < 3; i++) for (let j = 0; j < 3; j++) { const m = (i === j ? 1 : 0) - d[i] * d[j]; A[i][j] += m; B[i] += m * o[j]; }
  const det = A[0][0] * (A[1][1] * A[2][2] - A[1][2] * A[2][1]) - A[0][1] * (A[1][0] * A[2][2] - A[1][2] * A[2][0]) + A[0][2] * (A[1][0] * A[2][1] - A[1][1] * A[2][0]);
  if (Math.abs(det) < 1e-9) return null;
  const col = (k: number) => { const M = A.map((r, i) => r.map((x, j) => (j === k ? B[i] : x))); return (M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) - M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) + M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0])) / det; };
  const p: V3 = [col(0), col(1), col(2)];
  let s2 = 0, dmoy = 0;
  for (const { o, d } of L) {
    const w: V3 = [p[0] - o[0], p[1] - o[1], p[2] - o[2]], t = w[0] * d[0] + w[1] * d[1] + w[2] * d[2];
    if (t <= 0) return null;                                  // derrière la caméra
    s2 += Math.hypot(w[0] - t * d[0], w[1] - t * d[1], w[2] - t * d[2]) ** 2; dmoy += t;
  }
  const ecart = Math.sqrt(s2 / L.length); dmoy /= L.length;
  const err = ecart + (dmoy * 1.5 * R) / Math.sin(Math.min(90, angle) * R);
  return { lat: lat0 + p[1] / KY, lon: lon0 + p[0] / (KY * Math.cos(lat0 * R)), hauteurM: Math.round(p[2] * 10) / 10, errM: Math.round(err * 10) / 10, ecartM: Math.round(ecart * 10) / 10, angleDeg: Math.round(angle), distM: Math.round(dmoy) };
}
