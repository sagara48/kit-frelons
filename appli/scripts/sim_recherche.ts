/**
 * Simulation de la recherche du nid par le drone (calc/recherche.ts) contre un quadrillage classique.
 *   npx tsx scripts/sim_recherche.ts [nombre de cas]
 * Chaque cas : nid tiré autour de l'estimation de la voiture (± 50 m), hauteur du nid 2 à 25 m, niveau à 1 m et
 * exposant réels différents du modèle, bruit 6 dB, frelon porteur au nid 60 % du temps (sinon pas entendu, ou entendu
 * ailleurs), trames de la nacelle 2 fois par seconde, drone à 5 m/s, 15 min de batterie au plus pour chercher.
 * Mesure : temps jusqu'au nid annoncé (survolé et vérifié pour la recherche guidée, fin du quadrillage sinon), et écart
 * réel entre le nid annoncé et le vrai.
 */
import { carteInitiale, etat, mesurer, prochainPoint, type XY } from '../src/calc/recherche';

let g = 12345;
const alea = () => { g = (g * 1103515245 + 12345) % 2147483648; return g / 2147483648; };
const gauss = () => Math.sqrt(-2 * Math.log(alea() + 1e-12)) * Math.cos(2 * Math.PI * alea());

type Cas = { nid: XY; z: number; p0: number; n: number; depart: XY };
function tirerCas(): Cas {
  return {
    nid: { x: 50 * gauss() / 1.4, y: 50 * gauss() / 1.4 }, z: 2 + 23 * alea(), p0: -52 + 5 * gauss(), n: 2.0 + 0.6 * alea(),
    depart: { x: -150 + 60 * alea(), y: -100 + 60 * alea() },
  };
}
/** frelon au nid ou à la chasse (périodes de 30 à 120 s) */
function presence() {
  let au = alea() < 0.6, reste = 30 + 90 * alea(), ailleurs = { x: 0, y: 0 };
  return (dt: number, nid: XY) => {
    reste -= dt;
    if (reste <= 0) { au = alea() < 0.6; reste = 30 + 90 * alea(); const t = 2 * Math.PI * alea(); ailleurs = { x: nid.x + 300 * Math.sin(t), y: nid.y + 300 * Math.cos(t) }; }
    return au ? null : ailleurs;
  };
}
function trame(cas: Cas, ou: XY | null, d: XY, h: number): number | null {
  const src = ou ?? cas.nid, z = ou ? 2 : cas.z;
  const dist = Math.max(1, Math.hypot(d.x - src.x, d.y - src.y, h - z));
  const r = cas.p0 - 10 * cas.n * Math.log10(dist) + 6 * gauss();
  if (ou && alea() < 0.7) return null;                           // à la chasse : le plus souvent pas entendu
  return r < -100 ? null : Math.round(r);
}

type Resultat = { tempsS: number | null; ecart: number; annonce: number; mesures: number };
const DT = 0.5, BATTERIE_S = 15 * 60;

function voler(cas: Cas, plan: (pos: XY, h: number, c: ReturnType<typeof carteInitiale>) => { cible: XY; h: number; fini?: boolean } | null): Resultat {
  const c = carteInitiale(50);
  const ou = presence();
  let pos = { ...cas.depart }, h = 0, t = 0, cible: { cible: XY; h: number; fini?: boolean } | null = null, atteint: number | null = null;
  while (t < BATTERIE_S) {
    if (!cible || (Math.hypot(cible.cible.x - pos.x, cible.cible.y - pos.y) < 2 && Math.abs(cible.h - h) < 1)) {
      if (cible?.fini) { atteint = t; break; }
      cible = plan(pos, h, c);
      if (!cible) break;
    }
    // déplacement (5 m/s à plat, 3 m/s en hauteur)
    const dx = cible.cible.x - pos.x, dy = cible.cible.y - pos.y, d = Math.hypot(dx, dy), pasH = 3 * DT;
    if (Math.abs(cible.h - h) > 0.5) h += Math.sign(cible.h - h) * Math.min(pasH, Math.abs(cible.h - h));
    else if (d > 0) { const s = Math.min(d, 5 * DT); pos = { x: pos.x + (dx / d) * s, y: pos.y + (dy / d) * s }; }
    t += DT;
    if (h > 10) mesurer(c, pos, h, trame(cas, ou(DT, cas.nid), pos, h));
  }
  const e = etat(c);
  if (process.env.DEBUG) { const top = [...c.entendues].sort((a, b) => b.r - a.r).slice(0, 8); console.log('  vrai', cas.nid, 'z', cas.z.toFixed(0), 'p0', cas.p0.toFixed(0), 'n', cas.n.toFixed(2), '| annonce', e.map, 'z', e.hauteurNid, 'p0', e.p0, '| plus forts', top.map((m) => `${m.x.toFixed(0)},${m.y.toFixed(0)},${m.h.toFixed(0)}:${m.r}`).join(' ')); }
  return { tempsS: atteint, ecart: Math.hypot(e.map.x - cas.nid.x, e.map.y - cas.nid.y), annonce: e.rayon95, mesures: c.nMesures };
}

/** recherche guidée : point suivant recalculé à chaque arrivée */
const guidee = (cas: Cas) => voler(cas, (pos, h, c) => {
  if (h < 30) return { cible: pos, h: 40 };
  const p = prochainPoint(c, pos, h);
  return { cible: p.cible, h: p.h, fini: p.fini };
});
/** quadrillage classique : allers-retours espacés de 50 m sur le cercle de 150 m, à 40 m, puis vers le nid estimé */
const quadrillage = (cas: Cas) => {
  const pts: XY[] = []; let k = 0;
  for (let y = -125; y <= 150; y += 50, k++) { const dx = Math.sqrt(Math.max(0, 150 * 150 - y * y)); const a = { x: -dx, y }, b = { x: dx, y }; pts.push(...(k % 2 ? [b, a] : [a, b])); }
  let i = 0;
  return voler(cas, (pos, h, c) => {
    if (h < 30) return { cible: pos, h: 40 };
    if (i < pts.length) return { cible: pts[i++], h: 40 };
    if (i++ === pts.length) return { cible: etat(c).map, h: 40, fini: true };
    return null;
  });
};

const N = Number(process.argv[2] ?? 12);
const res = { guidee: [] as Resultat[], quadrillage: [] as Resultat[] };
for (let i = 0; i < N; i++) {
  const cas = tirerCas(), g0 = g;
  const a = guidee(cas); g = g0; const b = quadrillage(cas);
  res.guidee.push(a); res.quadrillage.push(b);
  const f = (r: Resultat) => `${r.tempsS === null ? '  — ' : `${(r.tempsS / 60).toFixed(1)} min`} écart ${r.ecart.toFixed(0).padStart(3)} m (annoncé ${r.annonce.toFixed(0)})`;
  console.log(`cas ${String(i + 1).padStart(2)} nid à ${Math.hypot(cas.nid.x, cas.nid.y).toFixed(0)} m de l'estimation, ${cas.z.toFixed(0)} m de haut : guidée ${f(a)} | quadrillage ${f(b)}`);
}
const med = (v: number[]) => { const s = [...v].sort((x, y) => x - y); return s.length ? s[Math.floor(s.length / 2)] : NaN; };
for (const [nom, r] of Object.entries(res)) {
  const ok = r.filter((x) => x.tempsS !== null);
  console.log(`${nom.padEnd(12)} : terminé dans ${ok.length}/${r.length} cas, à moins de 15 m du vrai nid dans ${r.filter((x) => x.ecart <= 15).length}, temps médian ${(med(ok.map((x) => x.tempsS!)) / 60).toFixed(1)} min, écart réel médian ${med(r.map((x) => x.ecart)).toFixed(0)} m, pire ${Math.max(...r.map((x) => x.ecart)).toFixed(0)} m`);
}
