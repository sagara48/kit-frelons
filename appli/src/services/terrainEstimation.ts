/** Indication du terrain pour le nid estimé (voiture, portatif) : « plutôt dans les arbres à 35 m au nord-est ».
 *  La carte (OpenStreetMap) est demandée une fois par secteur (450 m autour), au plus une fois par minute ; sans
 *  réseau, pas d'indication. L'estimation elle-même n'est pas modifiée (calc/apriori.ts, affinerParTerrain). */
import { useEffect, useMemo, useState } from 'react';
import { affinerParTerrain, ARBRE, BATI, type Forme, type IndicationTerrain } from '../calc/apriori';
import { distM, pointCardinal } from '../calc/geo';
import { terrainAutour } from './terrainOsm';

const RAYON = 300; // demandé à la carte : 1,5 fois ce rayon
let secteur: { lat: number; lon: number; formes: Forme[] } | null = null;
let enCours = false, dernierEssai = 0;
const KY = 111320;

export type IndicationNid = IndicationTerrain & { lat: number; lon: number; texte: string };
function calculer(f: { lat: number; lon: number; errM: number }): IndicationNid | null {
  if (!secteur) return null;
  const kx = KY * Math.cos((secteur.lat * Math.PI) / 180);
  const r = affinerParTerrain({ x: (f.lon - secteur.lon) * kx, y: (f.lat - secteur.lat) * KY, errM: f.errM }, secteur.formes);
  if (!r) return null;
  const quoi = r.classe === ARBRE ? 'dans les arbres' : r.classe === BATI ? 'sur le bâtiment' : 'ici';
  return { ...r, lat: secteur.lat + r.y / KY, lon: secteur.lon + r.x / kx, texte: `D'après la carte : plutôt ${quoi} à ${r.deplaceM} m au ${pointCardinal(r.capDeg)} de ce point.` };
}
/** Indication pour une estimation (± 20 à 200 m) ; null tant que la carte n'a pas répondu ou s'il n'y a rien à dire. */
export function useIndicationTerrain(f: { lat: number; lon: number; errM: number } | null): IndicationNid | null {
  const [tic, setTic] = useState(0);
  const cle = f ? `${f.lat.toFixed(4)},${f.lon.toFixed(4)},${Math.round(f.errM / 10)}` : '';
  useEffect(() => {
    if (!f || f.errM < 20 || f.errM > 200) return;
    const dedans = secteur && distM(secteur.lat, secteur.lon, f.lat, f.lon) + 2 * f.errM <= RAYON * 1.4;
    if (dedans || enCours || Date.now() - dernierEssai < 60000) return;
    enCours = true; dernierEssai = Date.now();
    const { lat, lon } = f;
    terrainAutour(lat, lon, RAYON).then((formes) => { secteur = { lat, lon, formes }; setTic((n) => n + 1); }).catch(() => {}).finally(() => { enCours = false; });
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [cle]);
  // recalcul seulement quand l'estimation bouge (de 10 m environ) ou que la carte vient de répondre
  // eslint-disable-next-line react-hooks/exhaustive-deps
  return useMemo(() => (!f || f.errM < 20 || f.errM > 200 || !secteur || distM(secteur.lat, secteur.lon, f.lat, f.lon) + 2 * f.errM > RAYON * 1.5 ? null : calculer(f)), [cle, tic]);
}
