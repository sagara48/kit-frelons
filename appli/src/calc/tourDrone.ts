/**
 * Direction d'un tag par rotation du drone sur place : le corps du drone masque plus ou moins l'antenne de la nacelle
 * selon le cap ; sur un tour complet, le niveau reçu monte et descend une fois. On ajuste niveau = a + b·cos(cap − φ) :
 * φ est le cap où le tag est le mieux reçu. La direction du tag est φ + décalage, le décalage étant propre au montage
 * de la nacelle (à étalonner une fois avec un tag posé à un endroit connu : étalonnerTour).
 * C'est un pari : rien ne garantit que l'effet soit assez marqué. L'ajustement le dit (amplitude, dispersion) et ne
 * donne une direction que si le tour est complet et l'effet net.
 * Sans dépendance au téléphone (testé).
 */
export type EchTour = { capDeg: number; niv: number };
export type Tour = { capMaxDeg: number; amplitudeDb: number; residuDb: number; n: number; secteurs: number; sigmaDeg: number | null };

const R = Math.PI / 180;
export function ajusterTour(e: EchTour[]): Tour | null {
  if (e.length < 12) return null;
  // moindres carrés sur 1, cos, sin
  let n = 0, sc = 0, ss = 0, scc = 0, sss = 0, scs = 0, sy = 0, syc = 0, sys = 0; const vus = new Set<number>();
  for (const x of e) { const c = Math.cos(x.capDeg * R), s = Math.sin(x.capDeg * R); n++; sc += c; ss += s; scc += c * c; sss += s * s; scs += c * s; sy += x.niv; syc += x.niv * c; sys += x.niv * s; vus.add(Math.floor((((x.capDeg % 360) + 360) % 360) / 30)); }
  const M = [[n, sc, ss], [sc, scc, scs], [ss, scs, sss]], Y = [sy, syc, sys];
  const det3 = (m: number[][]) => m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
  const d = det3(M);
  if (Math.abs(d) < 1e-9) return null;
  const sol = [0, 1, 2].map((k) => det3(M.map((r, i) => r.map((x, j) => (j === k ? Y[i] : x)))) / d), [a, b, c] = sol;
  const amp = Math.hypot(b, c), phi = ((Math.atan2(c, b) / R) % 360 + 360) % 360;
  const res = Math.sqrt(e.reduce((s, x) => s + (x.niv - (a + b * Math.cos(x.capDeg * R) + c * Math.sin(x.capDeg * R))) ** 2, 0) / Math.max(1, n - 3));
  // direction donnée seulement si le tour est complet (10 secteurs de 30° sur 12) et l'effet net (1,5 dB et plus que le bruit ramené au nombre de mesures)
  const sig = vus.size >= 10 && amp >= 1.5 ? Math.max(15, ((res / amp) * Math.sqrt(2 / n)) / R * 3) : null;
  return { capMaxDeg: Math.round(phi), amplitudeDb: Math.round(amp * 10) / 10, residuDb: Math.round(res * 10) / 10, n, secteurs: vus.size, sigmaDeg: sig !== null && sig <= 45 ? Math.round(sig) : null };
}
const norme = (d: number) => ((d % 360) + 360) % 360;
/** Décalage du montage : direction vraie du tag (connue) − cap du meilleur niveau. */
export const etalonnerTour = (t: Tour, vraiDeg: number) => Math.round(norme(vraiDeg - t.capMaxDeg));
/** Direction du tag d'après un tour et le décalage étalonné. */
export const directionTour = (t: Tour, decalageDeg: number) => Math.round(norme(t.capMaxDeg + decalageDeg));
