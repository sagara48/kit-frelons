/** Contrôle d'une fiche reçue du serveur avant de l'écrire dans le carnet : un téléphone de l'équipe (ou un compte
 *  volé) ne peut envoyer que des fiches bien formées. Types, bornes, longueurs ; le reste est écarté. Calcul pur (testé). */
const NUM = new Set(['tag', 't', 'lat', 'lon', 'err', 'inter_ms', 'traite_ms', 'verifie_ms', 'ruches', 'pose_ms', 'retire_ms']);
const ETATS = new Set(['estime', 'trouve', 'traite', 'mort']);
const MAX_TEXTE = 20000;

export type FicheBrute = { uid?: unknown; type?: unknown; data?: unknown; maj_ms?: unknown; supprime?: unknown; auteur?: unknown };
export type FicheSure = { uid: string; type: 'nid' | 'rucher' | 'piege'; data: Record<string, string | number | null>; maj_ms: number; supprime: boolean; auteur: string };

export function ficheSure(l: FicheBrute, maintenant: number): FicheSure | null {
  if (typeof l.uid !== 'string' || !/^[\w-]{6,64}$/.test(l.uid)) return null;
  if (l.type !== 'nid' && l.type !== 'rucher' && l.type !== 'piege') return null;
  const maj = Number(l.maj_ms);
  if (!Number.isFinite(maj) || maj < 1.2e12 || maj > maintenant + 86400000) return null; // ni avant 2008, ni dans le futur (pour « gagner » tous les conflits)
  if (!l.data || typeof l.data !== 'object' || Array.isArray(l.data)) return null;
  const data: Record<string, string | number | null> = {};
  for (const [k, v] of Object.entries(l.data as Record<string, unknown>)) {
    if (v === null) { data[k] = null; continue; }
    if (NUM.has(k)) {
      const n = typeof v === 'number' ? v : typeof v === 'string' && v.trim() !== '' ? Number(v) : NaN;
      if (!Number.isFinite(n)) continue;
      data[k] = n;
    } else if (typeof v === 'string') data[k] = v.slice(0, MAX_TEXTE);
    else if (typeof v === 'number' && Number.isFinite(v)) data[k] = v;
  }
  if (!l.supprime) {
    const lat = data.lat, lon = data.lon;
    if (typeof lat !== 'number' || typeof lon !== 'number' || Math.abs(lat) > 90 || Math.abs(lon) > 180) return null;
  }
  if (l.type === 'nid' && typeof data.etat === 'string' && !ETATS.has(data.etat)) data.etat = 'trouve';
  if (typeof data.err === 'number') data.err = Math.max(0, Math.min(100000, data.err));
  return { uid: l.uid, type: l.type, data, maj_ms: maj, supprime: !!l.supprime, auteur: typeof l.auteur === 'string' ? l.auteur.slice(0, 80) : '' };
}
