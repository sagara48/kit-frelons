/**
 * Boîte noire d'un vol de recherche et rejeu. Pendant le guidage, l'appli écrit dans l'enregistrement de la sortie
 * (services/essais.ts, source « V ») tout ce que le calcul a reçu : départ, chaque trame (position du drone en mètres
 * autour du départ, hauteur, niveau, état du tag) et chaque proposition. Ce fichier rejoué redonne le même calcul, avec
 * d'autres réglages au besoin ; avec la position du vrai nid, il donne le modèle réel du terrain (affaiblissement,
 * bruit, part des trames entendues) pour régler calc/recherche.ts sur des mesures et non sur des suppositions.
 * Lignes : debut,tag,lat0,lon0,errM,soir,amis(a|b),chasses(x:y|x:y) · m,x,y,h,niveau|-,nid(1|0|-)[,tag ami] ·
 * p,cx,cy,h,rayon95,fini,nx,ny · a,arbres,batis,eaux (a priori du terrain appliqué) · fin.
 * Sans dépendance au téléphone (testé ; scripts/rejouer_vol.ts).
 */
import { carteInitiale, etat, mesurer, RECHERCHE_DEFAUT, RECHERCHE_SOIR, type Etat, type ReglagesRecherche, type XY } from './recherche';

export type MesureVol = { t: number; x: number; y: number; h: number; niv: number | null; nid: boolean | null; ami?: number };
export type PropositionVol = { t: number; cible: XY; h: number; rayon95: number; fini: boolean; nid: XY };
export type VolGuide = { t: number; tag: number; lat0: number; lon0: number; errM: number; soir: boolean; amis: number[]; chasses: XY[];
  mesures: MesureVol[]; propositions: PropositionVol[]; apriori: boolean; termine: boolean };

const f1 = (v: number) => (Math.round(v * 10) / 10).toString();
export const ligneDebut = (tag: number, lat0: number, lon0: number, errM: number, soir: boolean, amis: number[], chasses: XY[]) =>
  `debut,${tag},${lat0.toFixed(7)},${lon0.toFixed(7)},${f1(errM)},${soir ? 1 : 0},${amis.join('|')},${chasses.map((c) => `${f1(c.x)}:${f1(c.y)}`).join('|')}`;
export const ligneMesure = (p: XY, h: number, niv: number | null, nid: boolean | null, ami?: number) =>
  `m,${f1(p.x)},${f1(p.y)},${f1(h)},${niv === null ? '-' : niv},${nid === null ? '-' : nid ? 1 : 0}${ami !== undefined ? `,${ami}` : ''}`;
export const lignePropose = (cible: XY, h: number, rayon95: number, fini: boolean, nid: XY) =>
  `p,${f1(cible.x)},${f1(cible.y)},${f1(h)},${f1(rayon95)},${fini ? 1 : 0},${f1(nid.x)},${f1(nid.y)}`;

/** Lit un enregistrement (« heure_ms;source;ligne ») et en sort les vols guidés qu'il contient. */
export function lireVols(texte: string): VolGuide[] {
  const vols: VolGuide[] = []; let v: VolGuide | null = null;
  for (const brut of texte.split('\n')) {
    const i = brut.indexOf(';'), j = brut.indexOf(';', i + 1);
    if (i < 0 || j < 0 || brut.slice(i + 1, j) !== 'V') continue;
    const t = Number(brut.slice(0, i)), c = brut.slice(j + 1).trim().split(','), n = (k: number) => Number(c[k]);
    if (c[0] === 'debut' && c.length >= 6) {
      v = { t, tag: n(1), lat0: n(2), lon0: n(3), errM: n(4), soir: c[5] === '1', amis: (c[6] ?? '').split('|').filter(Boolean).map(Number),
        chasses: (c[7] ?? '').split('|').filter(Boolean).map((q) => { const [x, y] = q.split(':').map(Number); return { x, y }; }), mesures: [], propositions: [], apriori: false, termine: false };
      if ([v.tag, v.lat0, v.lon0, v.errM].every(Number.isFinite)) vols.push(v); else v = null;
    } else if (!v) continue;
    else if (c[0] === 'm' && c.length >= 6 && [n(1), n(2), n(3)].every(Number.isFinite))
      v.mesures.push({ t, x: n(1), y: n(2), h: n(3), niv: c[4] === '-' ? null : n(4), nid: c[5] === '-' ? null : c[5] === '1', ...(c[6] ? { ami: n(6) } : {}) });
    else if (c[0] === 'p' && c.length >= 8) v.propositions.push({ t, cible: { x: n(1), y: n(2) }, h: n(3), rayon95: n(4), fini: c[5] === '1', nid: { x: n(6), y: n(7) } });
    else if (c[0] === 'a') v.apriori = true;
    else if (c[0] === 'fin') { v.termine = true; v = null; }
  }
  return vols;
}

/** Position (lat, lon) → mètres autour du départ du vol, et retour. */
const KY = 111320;
export const versLocal = (v: VolGuide, lat: number, lon: number): XY => ({ x: (lon - v.lon0) * KY * Math.cos((v.lat0 * Math.PI) / 180), y: (lat - v.lat0) * KY });
export const versLatLon = (v: VolGuide, p: XY) => ({ lat: v.lat0 + p.y / KY, lon: v.lon0 + p.x / (KY * Math.cos((v.lat0 * Math.PI) / 180)) });

/** Φ, fonction de répartition de la loi normale (Abramowitz-Stegun) */
function phi(z: number) {
  const t = 1 / (1 + 0.2316419 * Math.abs(z)), d = 0.3989423 * Math.exp((-z * z) / 2);
  const p = d * t * (0.3193815 + t * (-0.3565638 + t * (1.781478 + t * (-1.821256 + t * 1.330274))));
  return z > 0 ? 1 - p : p;
}

export type Rejeu = { etat: Etat; trames: number; entendues: number; auNid: number; dureeS: number };
/** Refait le calcul sur les trames enregistrées (sans l'a priori du terrain, qui n'est pas enregistré). */
export function rejouer(v: VolGuide, reglages?: Partial<ReglagesRecherche>): Rejeu {
  const c = carteInitiale(Math.max(20, v.errM), { ...(v.soir ? RECHERCHE_SOIR : RECHERCHE_DEFAUT), ...reglages }, v.chasses);
  for (const m of v.mesures) mesurer(c, m, m.h, m.niv, m.nid);
  const m = v.mesures;
  return { etat: etat(c), trames: m.length, entendues: m.filter((x) => x.niv !== null).length, auNid: m.filter((x) => x.nid === true).length, dureeS: m.length ? Math.round((m[m.length - 1].t - m[0].t) / 1000) : 0 };
}

export type ModeleVol = { exposant: number; /** exposants presque aussi vraisemblables (environ 95 %) */ exposantMin: number; exposantMax: number; p1m: number; sigmaDb: number; hauteurNid: number; trames: number; base: 'au nid' | 'toutes'; partEntendue: number; r2: number };
/** Modèle réel du terrain d'après un vol dont le nid est connu : niveau = P1m − 10·n·log10(distance 3D au nid).
 *  Trames « au nid » seules s'il y en a 30 (sinon toutes les entendues, moins sûres : frelon parfois ailleurs).
 *  La hauteur du nid est celle qui explique le mieux les niveaux, ou `hauteurNidM` si elle est connue.
 *  null avec moins de 30 trames ou des distances trop peu variées (rapport 2 au moins).
 *  partEntendue : part des trames du vol où le tag a été entendu (toutes distances). */
export function ajusterModele(v: VolGuide, nid: XY, hauteurNidM?: number): ModeleVol | null {
  const propres = v.mesures.filter((m) => m.ami === undefined), ent = propres.filter((m) => m.niv !== null && m.nid !== false);
  const sures = ent.filter((m) => m.nid === true), base = sures.length >= 30 ? sures : ent;
  if (base.length < 30) return null;
  const partEntendue = Math.round((100 * propres.filter((x) => x.niv !== null).length) / Math.max(1, propres.length)) / 100;
  // au plus 800 trames, prises régulièrement
  const pas = Math.max(1, Math.ceil(base.length / 800)), ech = base.filter((_, i) => i % pas === 0);
  const seuil = RECHERCHE_DEFAUT.seuilDb;
  let best: ModeleVol | null = null, lbest = -Infinity;
  const parN = new Map<number, number>(); // meilleure vraisemblance pour chaque exposant
  for (const z of hauteurNidM !== undefined ? [hauteurNidM] : RECHERCHE_DEFAUT.hauteursNid) {
    const L = ech.map((m) => Math.log10(Math.max(1, Math.hypot(m.x - nid.x, m.y - nid.y, m.h - z)))), R = ech.map((m) => m.niv as number);
    if (Math.max(...L) - Math.min(...L) < Math.log10(2)) continue;
    // Loin du nid, seules les trames plus fortes que la moyenne passent le seuil du récepteur : une droite ajustée
    // telle quelle ferait croire à un affaiblissement trop faible. Vraisemblance d'une loi normale tronquée au seuil
    // (on ne voit que ce qui le dépasse), cherchée sur une grille : exposant, niveau à 1 m, bruit.
    for (let n = 1.6; n <= 4.001; n += 0.1) for (let sg = 2; sg <= 10.001; sg += 0.5) for (let p1 = -80; p1 <= -20; p1 += 1) {
      let l = 0;
      for (let i = 0; i < L.length; i++) {
        const mu = p1 - 10 * n * L[i], e = (R[i] - mu) / sg;
        l += -0.5 * e * e - Math.log(sg) - Math.log(Math.max(1e-6, 1 - phi((seuil - mu) / sg)));
      }
      const kn = Math.round(n * 10);
      if (l > (parN.get(kn) ?? -Infinity)) parN.set(kn, l);
      if (l > lbest) {
        lbest = l;
        best = { exposant: kn / 10, exposantMin: kn / 10, exposantMax: kn / 10, p1m: p1, sigmaDb: sg, hauteurNid: z, trames: L.length, base: base === sures ? 'au nid' : 'toutes', partEntendue, r2: 0 };
      }
    }
  }
  if (best) {
    const proches = [...parN].filter(([, l]) => l >= lbest - 2).map(([k]) => k / 10);
    best.exposantMin = Math.min(...proches); best.exposantMax = Math.max(...proches);
    // part de la dispersion des niveaux expliquée par le modèle retenu (indicatif)
    const z = best.hauteurNid, moy = ech.reduce((a2, m) => a2 + (m.niv as number), 0) / ech.length;
    let sse = 0, sst = 0;
    for (const m of ech) { const mu = best.p1m - 10 * best.exposant * Math.log10(Math.max(1, Math.hypot(m.x - nid.x, m.y - nid.y, m.h - z))); sse += ((m.niv as number) - mu) ** 2; sst += ((m.niv as number) - moy) ** 2; }
    best.r2 = sst > 0 ? Math.round((1 - sse / sst) * 100) / 100 : 0;
  }
  return best;
}
/** Réglages de calc/recherche.ts tirés d'un modèle mesuré (exposant et bruit bornés à des valeurs plausibles). */
/** (à n'appliquer que si la plage d'exposants est étroite : plusieurs vols valent mieux qu'un) */
export const reglagesDe = (m: ModeleVol): Partial<ReglagesRecherche> => ({ exposant: Math.max(1.6, Math.min(4, m.exposant)), sigmaDb: Math.max(3, Math.min(10, m.sigmaDb)) });
