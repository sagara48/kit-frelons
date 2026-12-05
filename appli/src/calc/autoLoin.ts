/** Longue portée renforcée automatique : l'ordre « loin » est demandé au tag suivi quand son signal faiblit (il passe
 *  encore, de justesse, en format court : c'est le moment, après il n'entendra plus l'ordre), et « pres » quand il
 *  redevient fort. Deux essais sans effet (tag ancien, ordre qui ne passe pas) : l'appli n'insiste plus pour ce tag.
 *  Sans dépendance au téléphone (testé). */
export const LOIN_SOUS_DBM = -86, LOIN_APRES_MS = 15000, PRES_DESSUS_DBM = -72, PRES_APRES_MS = 60000, LOIN_REESSAI_MS = 5 * 60000;
/** essais : ordres « loin » envoyés sans que le mode s'active (tag d'avant le firmware 4, ou hors de portée des ordres) */
export type SuiviLoin = { faibleDepuis: number; fortDepuis: number; dernierOrdreMs: number; essais: number };
export const suiviLoinVide = (): SuiviLoin => ({ faibleDepuis: 0, fortDepuis: 0, dernierOrdreMs: 0, essais: 0 });
export const LOIN_ESSAIS_MAX = 2;
/** niveau : meilleur niveau reçu (dBm), null si le tag n'a pas été entendu depuis 10 s ; loin : mode déjà actif.
 *  Renvoie l'ordre à envoyer maintenant, ou null. */
export function deciderLoin(s: SuiviLoin, niveau: number | null, loin: boolean, t: number): 'loin' | 'pres' | null {
  if (loin) s.essais = 0;
  if (niveau === null) { s.faibleDepuis = 0; s.fortDepuis = 0; return null; }   // plus entendu : l'ordre ne passerait pas
  if (niveau <= LOIN_SOUS_DBM) { if (!s.faibleDepuis) s.faibleDepuis = t; } else s.faibleDepuis = 0;
  if (niveau >= PRES_DESSUS_DBM) { if (!s.fortDepuis) s.fortDepuis = t; } else s.fortDepuis = 0;
  if (t - s.dernierOrdreMs < LOIN_REESSAI_MS) return null;                       // un ordre à la fois, pas d'insistance
  if (!loin && s.essais < LOIN_ESSAIS_MAX && s.faibleDepuis && t - s.faibleDepuis >= LOIN_APRES_MS) { s.dernierOrdreMs = t; s.essais++; return 'loin'; }
  if (loin && s.fortDepuis && t - s.fortDepuis >= PRES_APRES_MS) { s.dernierOrdreMs = t; return 'pres'; }
  return null;
}
