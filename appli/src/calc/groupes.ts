/**
 * Plusieurs frelons marqués, un seul nid : des tags dont les estimations se recouvrent rentrent sans doute au même nid.
 * Leurs mesures sont alors mises en commun (relèvements, tours, anneaux des appâts…) pour UNE estimation plus serrée
 * que celle de chaque tag. À l'inverse, deux estimations nettes et éloignées signalent deux nids distincts.
 * L'estimation propre à chaque tag n'est jamais modifiée : le groupe est une information en plus.
 * Sans dépendance au téléphone (testé).
 */
import { distM } from './geo';
import { fusionner, type Fusion, type Sources } from './fusion';

export type TagSources = { id: number; sources: Sources };
export type Groupe = { tags: number[]; fusion: Fusion; /** meilleure précision d'un tag seul du groupe (m) */ seulM: number };
export type Distincts = { a: number; b: number; distM: number };
export type Regroupement = { groupes: Groupe[]; distincts: Distincts[] };

/** Deux estimations compatibles : écart ≤ 2 fois leur incertitude combinée (+ 20 m de marge). */
const compatibles = (a: Fusion, b: Fusion) => distM(a.lat, a.lon, b.lat, b.lon) <= 2 * Math.hypot(a.errM, b.errM) + 20;
/** Nettement séparées : toutes deux à ± 80 m ou mieux, et écart > 3 fois l'incertitude combinée + 50 m. */
const separees = (a: Fusion, b: Fusion) => a.errM <= 80 && b.errM <= 80 && distM(a.lat, a.lon, b.lat, b.lon) > 3 * Math.hypot(a.errM, b.errM) + 50;

const reunir = (l: Sources[]): Sources => ({
  lignes: l.flatMap((s) => s.lignes), oeil: l.flatMap((s) => s.oeil), portatif: l.flatMap((s) => s.portatif),
  anneaux: l.flatMap((s) => s.anneaux ?? []), capsAppat: l.flatMap((s) => s.capsAppat ?? []),
});

/** Estimation trop vague pour dire quoi que ce soit (m). */
export const GROUPE_ERR_MAX = 250;

export function regrouper(tags: TagSources[]): Regroupement {
  const t = tags.map((x) => ({ ...x, f: fusionner(x.sources) })).filter((x) => x.f.ok && x.f.errM <= GROUPE_ERR_MAX).sort((a, b) => a.f.errM - b.f.errM);
  const gr: { membres: typeof t; f: Fusion }[] = [];
  for (const x of t) {
    // le groupe compatible dont l'estimation commune reste cohérente avec le nouveau venu ET avec chacun de ses membres
    let mis = false;
    for (const g of gr) {
      if (!compatibles(g.f, x.f)) continue;
      const f = fusionner(reunir([...g.membres, x].map((m) => m.sources)));
      if (!f.ok || ![...g.membres, x].every((m) => compatibles(f, m.f))) continue;
      g.membres.push(x); g.f = f; mis = true; break;
    }
    if (!mis) gr.push({ membres: [x], f: x.f });
  }
  const groupes = gr.filter((g) => g.membres.length > 1).map((g) => ({ tags: g.membres.map((m) => m.id).sort((a, b) => a - b), fusion: g.f, seulM: Math.min(...g.membres.map((m) => m.f.errM)) }));
  const distincts: Distincts[] = [];
  for (let i = 0; i < gr.length; i++) for (let j = i + 1; j < gr.length; j++) {
    if (!separees(gr[i].f, gr[j].f)) continue;
    const a = gr[i].membres[0].id, b = gr[j].membres[0].id;
    distincts.push({ a: Math.min(a, b), b: Math.max(a, b), distM: Math.round(distM(gr[i].f.lat, gr[i].f.lon, gr[j].f.lat, gr[j].f.lon)) });
  }
  return { groupes, distincts };
}

/** Phrase pour un tag : son groupe, ou le nid distinct le plus proche ; null s'il n'y a rien à dire. */
export function texteGroupe(r: Regroupement, tag: number): string | null {
  const g = r.groupes.find((x) => x.tags.includes(tag));
  if (g) {
    const autres = g.tags.filter((x) => x !== tag);
    return `Même nid que ${autres.length > 1 ? 'les tags' : 'le tag'} ${autres.join(', ')} : estimation commune à ± ${Math.round(g.fusion.errM)} m.`;
  }
  const d = r.distincts.filter((x) => x.a === tag || x.b === tag).sort((x, y) => x.distM - y.distM)[0];
  return d ? `Autre nid que celui du tag ${d.a === tag ? d.b : d.a} (${d.distM} m d'écart).` : null;
}
