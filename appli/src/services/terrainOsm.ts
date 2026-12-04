/** Terrain autour du nid estimé (bois, arbres, haies, bâtiments, plans d'eau) demandé à OpenStreetMap (service Overpass)
 *  pour l'a priori de la recherche au drone (calc/apriori.ts). Réseau nécessaire ; sans réponse, la recherche se fait
 *  sans a priori, comme avant. Seule la position du secteur est envoyée. */
import { formesOsm, type Forme } from '../calc/apriori';

const cache = new Map<string, Forme[]>();
export async function terrainAutour(lat: number, lon: number, rayonM: number): Promise<Forme[]> {
  const cle = `${lat.toFixed(4)},${lon.toFixed(4)},${rayonM}`;
  const c = cache.get(cle);
  if (c) return c;
  const a = `(around:${Math.round(rayonM * 1.5)},${lat.toFixed(5)},${lon.toFixed(5)})`;
  const q = `[out:json][timeout:20];(nwr${a}[natural~"^(wood|scrub|tree|tree_row|water)$"];nwr${a}[landuse~"^(forest|orchard)$"];way${a}[building];way${a}[barrier=hedge];);out geom tags;`;
  const ctl = new AbortController(), fin = setTimeout(() => ctl.abort(), 25000);
  try {
    const r = await fetch('https://overpass-api.de/api/interpreter', { method: 'POST', body: `data=${encodeURIComponent(q)}`, headers: { 'Content-Type': 'application/x-www-form-urlencoded' }, signal: ctl.signal });
    if (!r.ok) throw new Error(`OpenStreetMap ne répond pas (${r.status})`);
    const j = await r.json() as { elements?: unknown[] };
    const f = formesOsm(j.elements ?? [], lat, lon);
    cache.set(cle, f);
    return f;
  } finally { clearTimeout(fin); }
}
