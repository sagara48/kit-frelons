/**
 * Rejeu d'une sortie en voiture : l'enregistrement de la sortie (services/essais.ts, lignes « heure;T;R,… » du toit)
 * repasse dans le même calcul que l'appli (calc/releves.ts, calc/fusion.ts). Avec la position du vrai nid, on voit à
 * quel moment l'estimation est devenue bonne, et ce que valent vraiment les relèvements selon leur qualité, l'état du
 * tag (au nid / dehors) et le format de la trame — de quoi régler les poids sur des mesures.
 * Sans dépendance au téléphone (testé ; scripts/rejouer_sortie.ts).
 */
import { parseToit, type LigneR } from '../proto/toit';
import { ajouterReleve, marquerEcartees, qSelonEtat, type Ligne } from './releves';
import { fusionner } from './fusion';
import { capDeg, distM } from './geo';

export type ReleveSortie = LigneR & { tMs: number };
/** Lignes R du toit d'un enregistrement de sortie, dans l'ordre. */
export function lireSortie(texte: string): ReleveSortie[] {
  const l: ReleveSortie[] = [];
  for (const brut of texte.split('\n')) {
    const i = brut.indexOf(';'), j = brut.indexOf(';', i + 1);
    if (i < 0 || j < 0 || brut.slice(i + 1, j) !== 'T') continue;
    const p = parseToit(brut.slice(j + 1).trim());
    if (p && p.kind === 'R') l.push({ ...p, tMs: Number(brut.slice(0, i)) });
  }
  return l;
}

const med = (v: number[]) => { const s = [...v].sort((a, b) => a - b), m = s.length >> 1; return !s.length ? NaN : s.length % 2 ? s[m] : (s[m - 1] + s[m]) / 2; };
const ecartAngle = (a: number, b: number) => ((a - b + 540) % 360) - 180;

export type Etape = { tMs: number; releves: number; lat: number; lon: number; errM: number; ecartM: number | null };
export type Classe = { nom: string; n: number; biais: number; medianeAbs: number };
export type RejeuSortie = {
  tag: number; releves: number; avecCap: number; gardes: number;
  /** estimation après chaque nouveau relèvement gardé qui l'a changée */
  etapes: Etape[];
  /** premier instant où l'estimation est restée à moins de 50 m du vrai nid jusqu'à la fin (null : jamais, ou nid inconnu) */
  bonDepuisMs: number | null;
  /** erreur des relèvements (vraie direction du nid connue), entre 40 m et 1,5 km du nid, par classe */
  classes: Classe[];
};

/** Rejoue les relèvements d'un tag. `nid` : position du vrai nid si elle est connue. */
export function rejouerSortie(tous: ReleveSortie[], tag: number, nid?: { lat: number; lon: number }): RejeuSortie {
  const R = tous.filter((r) => r.tag === tag);
  let lignes: Ligne[] = []; const etapes: Etape[] = [];
  const err: { q: number; etat: number; lp: boolean; e: number }[] = [];
  for (const r of R) {
    const q = qSelonEtat(r.q, r.etat), avant = lignes;
    lignes = ajouterReleve(lignes, r.lat, r.lon, r.abs, q, r.tMs);
    if (nid && r.abs >= 0 && r.lat !== 0) {
      const d = distM(r.lat, r.lon, nid.lat, nid.lon);
      if (d >= 40 && d <= 1500) err.push({ q: r.q, etat: r.etat, lp: r.lp, e: ecartAngle(r.abs, capDeg(r.lat, r.lon, nid.lat, nid.lon)) });
    }
    if (lignes === avant) continue;
    marquerEcartees(lignes);
    const f = fusionner({ lignes, oeil: [], portatif: [] });
    if (!f.ok) continue;
    const der = etapes[etapes.length - 1];
    if (der && der.lat === f.lat && der.lon === f.lon && der.errM === f.errM) continue;
    etapes.push({ tMs: r.tMs, releves: lignes.length, lat: f.lat, lon: f.lon, errM: Math.round(f.errM), ecartM: nid ? Math.round(distM(f.lat, f.lon, nid.lat, nid.lon)) : null });
  }
  let bon: number | null = null;
  if (nid) for (let i = etapes.length - 1; i >= 0 && (etapes[i].ecartM as number) <= 50; i--) bon = etapes[i].tMs;
  const classe = (nom: string, f: (x: (typeof err)[number]) => boolean): Classe => {
    const e = err.filter(f).map((x) => x.e), b = med(e);
    return { nom, n: e.length, biais: Math.round(b * 10) / 10, medianeAbs: Math.round(med(e.map((x) => Math.abs(x - b))) * 10) / 10 };
  };
  const classes = !nid ? [] : [
    classe('tous', () => true),
    classe('qualité 40 à 59', (x) => x.q >= 40 && x.q < 60), classe('qualité 60 à 79', (x) => x.q >= 60 && x.q < 80), classe('qualité 80 et plus', (x) => x.q >= 80),
    classe('qualité sous 40 (écartés)', (x) => x.q < 40),
    classe('tag au nid', (x) => (x.etat & 0x80) !== 0), classe('tag dehors', (x) => x.etat !== 0 && (x.etat & 0x80) === 0),
    classe('longue portée', (x) => x.lp), classe('format court', (x) => !x.lp),
  ].filter((c) => c.n > 0);
  return { tag, releves: R.length, avecCap: R.filter((r) => r.abs >= 0).length, gardes: lignes.length, etapes, bonDepuisMs: bon, classes };
}
export const tagsDe = (l: ReleveSortie[]) => [...new Set(l.map((r) => r.tag))].sort((a, b) => a - b);
