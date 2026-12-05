/**
 * Simulation de la recherche du nid par le drone (calc/recherche.ts) contre un quadrillage classique.
 *   npx tsx scripts/sim_recherche.ts [nombre de cas]
 * Chaque cas : nid tiré autour de l'estimation de la voiture (± 50 m), hauteur du nid 2 à 25 m, niveau à 1 m et
 * exposant réels différents du modèle, bruit 6 dB, frelon porteur au nid 60 % du temps ; le reste du temps, la moitié
 * des périodes à chasser immobile devant un rucher à 120-300 m du nid (entendu de là selon le niveau), l'autre moitié
 * en vadrouille (rarement entendu) ; trames de la nacelle 2 fois par seconde, drone à 5 m/s, 15 min de batterie.
 * Variantes : RUCHER_CONNU=1 donne à la recherche la position du rucher (où le frelon a été marqué) ; SANS_RUCHER=1 :
 * pas de chasse immobile ; SOIR=1 : frelon rentré au nid pour la nuit (réglages du soir : REGLAGES=soir) ; TERRAIN=1 : terrain tiré au sort (bois, bâtiments ; nid dans un bois 75 %, sur un bâtiment 10 %,
 * dans un arbre absent de la carte 15 %) et donné à la recherche comme a priori (SANS_APRIORI=1 : même terrain, pas donné) ; ETAT=1 : le tag envoie son bit « dans le noir » ; NID_BAS=1 : nids à 1-4 m ; REGLAGES='{...}' : réglages de calc/recherche.ts.
 * Mesure : temps jusqu'au nid annoncé (survolé et vérifié pour la recherche guidée, fin du quadrillage sinon), et écart
 * réel entre le nid annoncé et le vrai.
 */
import { appliquerApriori, carteInitiale, etat, mesurer, prochainPoint, RECHERCHE_DEFAUT, RECHERCHE_SOIR, type XY } from '../src/calc/recherche';
import { ARBRE, BATI, poidsApriori, tramer, type Forme } from '../src/calc/apriori';

// réglages modifiables pour les essais : REGLAGES='{"partChasse":0}'
const REGLAGES = process.env.REGLAGES === 'soir' ? RECHERCHE_SOIR : { ...RECHERCHE_DEFAUT, ...JSON.parse(process.env.REGLAGES ?? '{}') };

let g = 12345;
// générateur exact sur 32 bits (mulberry32). L'ancien, « g * 1103515245 » en virgule flottante, perdait des chiffres
// dans le produit et bouclait au bout de 10 466 tirages : les cas n'étaient pas vraiment indépendants.
const melange = (x: number) => { let t = x; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const alea = () => { g = (g + 0x6d2b79f5) >>> 0; return melange(g); };
const gauss = () => Math.sqrt(-2 * Math.log(alea() + 1e-12)) * Math.cos(2 * Math.PI * alea());

type Cas = { nid: XY; z: number; p0: number; n: number; depart: XY; rucher: XY; formes?: Forme[]; ou?: string };
function tirerCas(): Cas {
  return {
    nid: { x: 50 * gauss() / 1.4, y: 50 * gauss() / 1.4 }, z: process.env.NID_BAS ? 1 + 3 * alea() : 2 + 23 * alea(), p0: -52 + 5 * gauss(), n: 2.0 + 0.6 * alea(),
    depart: { x: -150 + 60 * alea(), y: -100 + 60 * alea() }, rucher: { x: 0, y: 0 },
  };
}
function avecRucher(c: Cas): Cas {
  const t = 2 * Math.PI * alea(), d = 120 + 180 * alea();
  return { ...c, rucher: { x: c.nid.x + d * Math.sin(t), y: c.nid.y + d * Math.cos(t) } };
}
/** terrain autour du nid (TERRAIN=1), tiré avec un autre générateur pour garder les mêmes cas que sans terrain */
function avecTerrain(c: Cas, i: number): Cas {
  if (!process.env.TERRAIN) return c;
  let g2 = 777 + i * 7919;
  const a = () => { g2 = (g2 + 0x6d2b79f5) >>> 0; return melange(g2); };
  const rond = (x: number, y: number, r: number): XY[] => Array.from({ length: 17 }, (_, k) => ({ x: x + r * Math.cos((k % 16) * Math.PI / 8), y: y + r * Math.sin((k % 16) * Math.PI / 8) }));
  const carre = (x: number, y: number): XY[] => [{ x: x - 6, y: y - 5 }, { x: x + 6, y: y - 5 }, { x: x + 6, y: y + 5 }, { x: x - 6, y: y + 5 }, { x: x - 6, y: y - 5 }];
  const formes: Forme[] = [];
  for (let k = 0; k < 3; k++) formes.push({ classe: ARBRE, poly: rond(-200 + 400 * a(), -200 + 400 * a(), 25 + 35 * a()), margeM: 5 });
  for (let k = 0; k < 3; k++) formes.push({ classe: BATI, poly: carre(-200 + 400 * a(), -200 + 400 * a()), margeM: 4 });
  const t = a(); let z = c.z, ou = 'arbre hors carte';
  if (t < 0.75) { const r = 25 + 45 * a(), d = 0.8 * r * Math.sqrt(a()), th = 2 * Math.PI * a(); formes.push({ classe: ARBRE, poly: rond(c.nid.x + d * Math.cos(th), c.nid.y + d * Math.sin(th), r), margeM: 5 }); ou = 'bois'; }
  else if (t < 0.85) { formes.push({ classe: BATI, poly: carre(c.nid.x + 3, c.nid.y - 2), margeM: 4 }); z = Math.min(z, 3 + 5 * a()); ou = 'bâtiment'; }
  return { ...c, z, formes, ou };
}
/** frelon au nid, à chasser devant le rucher, ou en vadrouille (périodes de 30 à 120 s) */
type Ou = { lieu: 'nid' } | { lieu: 'rucher' } | { lieu: 'vadrouille'; xy: XY };
function presence(cas: Cas) {
  const pr = process.env.SANS_RUCHER ? 0 : 0.5, auNid = process.env.SOIR ? 1 : 0.6; // SOIR=1 : frelon rentré, il ne bouge plus
  const tire = (): Ou => alea() < auNid ? { lieu: 'nid' } : alea() < pr ? { lieu: 'rucher' } : { lieu: 'vadrouille', xy: cas.nid };
  let ou = tire(), reste = 30 + 90 * alea();
  return (dt: number): Ou => {
    reste -= dt;
    if (reste <= 0) { ou = tire(); reste = 30 + 90 * alea(); }
    if (ou.lieu === 'vadrouille') { const t = 2 * Math.PI * alea(), d = 400 * Math.sqrt(alea()); ou = { lieu: 'vadrouille', xy: { x: cas.nid.x + d * Math.sin(t), y: cas.nid.y + d * Math.cos(t) } }; }
    return ou;
  };
}
/** bit « dans le noir » du tag (ETAT=1) : vrai 85 % du temps au nid (sinon à l'entrée, en plein jour), et 5 % du temps
 *  ailleurs (feuillage sombre) ; l'enveloppe du nid coûte 3 dB */
function etatTag(ou: Ou): boolean | null {
  if (!process.env.ETAT) return null;
  return ou.lieu === 'nid' ? alea() < 0.85 : alea() < 0.05;
}
function trame(cas: Cas, ou: Ou, d: XY, h: number, noir: boolean | null = null): number | null {
  const src = ou.lieu === 'nid' ? cas.nid : ou.lieu === 'rucher' ? cas.rucher : ou.xy, z = ou.lieu === 'nid' ? cas.z : 1.5;
  const dist = Math.max(1, Math.hypot(d.x - src.x, d.y - src.y, h - z));
  const r = cas.p0 - 10 * cas.n * Math.log10(dist) + 6 * gauss() - (noir && ou.lieu === 'nid' ? 3 : 0);
  if (ou.lieu === 'vadrouille' && alea() < 0.9) return null;    // en vol au ras de la végétation : rarement entendu
  return r < -100 ? null : Math.round(r);
}

type Resultat = { tempsS: number | null; ecart: number; annonce: number; mesures: number };
const DT = 0.5, BATTERIE_S = 15 * 60;

function voler(cas: Cas, plan: (pos: XY, h: number, c: ReturnType<typeof carteInitiale>) => { cible: XY; h: number; fini?: boolean } | null): Resultat {
  const c = carteInitiale(50, REGLAGES, process.env.RUCHER_CONNU ? [cas.rucher] : []);
  if (cas.formes && !process.env.SANS_APRIORI) { const tr = tramer(cas.formes, c.r.rayonM, c.r.pasM); appliquerApriori(c, tr.classes, (cl, hz) => poidsApriori(cl, hz, tr.nArbres > 0)); }
  const ou = presence(cas);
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
    if (h > 10) { const o = ou(DT), noir = etatTag(o), niv = trame(cas, o, pos, h, noir); mesurer(c, pos, h, niv, niv === null ? null : noir); }
  }
  const e = etat(c);
  if (process.env.DEBUG && cas.formes) { const tr = tramer(cas.formes, c.r.rayonM, c.r.pasM), cl = (p: XY) => tr.classes[Math.round((p.y + c.r.rayonM) / c.r.pasM) * tr.n + Math.round((p.x + c.r.rayonM) / c.r.pasM)]; console.log('  classe au vrai nid', cl(cas.nid), '| au nid annoncé', cl(e.map), '| rucher', cas.rucher, Math.abs(cas.rucher.x) < c.r.rayonM && Math.abs(cas.rucher.y) < c.r.rayonM ? cl(cas.rucher) : 'hors carte', '| p(vrai)', e.poids[Math.round((cas.nid.y + c.r.rayonM) / c.r.pasM) * tr.n + Math.round((cas.nid.x + c.r.rayonM) / c.r.pasM)].toExponential(1), 'p(annoncé)', Math.max(...e.poids).toExponential(1)); }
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
  if (process.env.TERRAIN) g = 12345 + i * 104729; // cas indépendants du déroulement des vols précédents : comparaison avec / sans a priori sur les mêmes cas
  const cas = avecTerrain(avecRucher(tirerCas()), i), g0 = g;
  const a = guidee(cas); g = g0; const b = quadrillage(cas);
  res.guidee.push(a); res.quadrillage.push(b);
  const f = (r: Resultat) => `${r.tempsS === null ? '  — ' : `${(r.tempsS / 60).toFixed(1)} min`} écart ${r.ecart.toFixed(0).padStart(3)} m (annoncé ${r.annonce.toFixed(0)})`;
  console.log(`cas ${String(i + 1).padStart(2)} nid à ${Math.hypot(cas.nid.x, cas.nid.y).toFixed(0)} m de l'estimation, ${cas.z.toFixed(0)} m de haut, rucher à ${Math.hypot(cas.rucher.x - cas.nid.x, cas.rucher.y - cas.nid.y).toFixed(0)} m${cas.ou ? `, ${cas.ou}` : ''} : guidée ${f(a)} | quadrillage ${f(b)}`);
}
const med = (v: number[]) => { const s = [...v].sort((x, y) => x - y); return s.length ? s[Math.floor(s.length / 2)] : NaN; };
for (const [nom, r] of Object.entries(res)) {
  const ok = r.filter((x) => x.tempsS !== null);
  console.log(`${nom.padEnd(12)} : terminé dans ${ok.length}/${r.length} cas, à moins de 15 m du vrai nid dans ${r.filter((x) => x.ecart <= 15).length}, temps médian ${(med(ok.map((x) => x.tempsS!)) / 60).toFixed(1)} min, écart réel médian ${med(r.map((x) => x.ecart)).toFixed(0)} m, pire ${Math.max(...r.map((x) => x.ecart)).toFixed(0)} m`);
}
