/** Autonomie des tags : consommation moyenne d'après le rythme du firmware 6 du tag (firmware/tag/src/logique.h) et la
 *  charge de chaque sorte d'événement. Les charges sont celles du calcul (scripts/calc_tag_radio.ts,
 *  docs/ETUDE_RADIO_TAG.md § 1.5), à +8 dBm, en attendant la mesure. Sans dépendance au téléphone (testé). */
export type Conso = {
  capaciteMah: number;  // pile du tag
  veilleUa: number;     // entre deux événements, mesures de lumière et de pile comprises
  trameUc: number;      // une trame, sur un seul canal
  ecouteUc: number;     // une écoute des ordres (fenêtre de 1,5 ms)
  calibrageUc: number;  // un calibrage de l'horloge
};
/** Valeurs calculées (nRF52820 sans convertisseur, +8 dBm), à remplacer par les mesures. */
export const CONSO_ESTIMEE: Conso = { capaciteMah: 1, veilleUa: 1.8, trameUc: 11.9, ecouteUc: 18.9, calibrageUc: 10.6 };

/** Courant moyen (µA) selon le mode, au rythme du firmware 6 :
 *  - jour : 6 trames par seconde (2 cycles, 3 canaux), une écoute toutes les 2 s, un calibrage toutes les 4 s ;
 *  - nuit (au nid depuis une heure) : 3 trames toutes les 15 s, une écoute toutes les 4 s, pas de calibrage ;
 *  - recherche : 11 trames et une écoute par seconde, pas de calibrage. */
export function courantMoyen(c: Conso, mode: 'jour' | 'nuit' | 'recherche'): number {
  if (mode === 'nuit') return c.veilleUa + (3 * c.trameUc) / 15 + c.ecouteUc / 4;
  if (mode === 'recherche') return c.veilleUa + 11 * c.trameUc + c.ecouteUc;
  return c.veilleUa + 6 * c.trameUc + c.ecouteUc / 2 + c.calibrageUc / 4;
}
/** Autonomie en heures, pile pleine, pour une journée type (heures de nuit = tag au nid dans le noir). */
export function autonomieH(c: Conso, heuresNuit = 11): number {
  const i = (courantMoyen(c, 'jour') * (24 - heuresNuit) + courantMoyen(c, 'nuit') * heuresNuit) / 24;
  return (c.capaciteMah * 1000) / i;
}
/** Heures restantes : pile (%) lue il y a `depuisH` heures. */
export const resteH = (c: Conso, pilePct: number, depuisH: number, heuresNuit = 11) => Math.max(0, (autonomieH(c, heuresNuit) * pilePct) / 100 - depuisH);
export const texteDuree = (h: number) => (h < 1 ? `${Math.round(h * 60)} min` : h < 48 ? `${Math.round(h)} h` : `${(h / 24).toFixed(1).replace('.', ',')} j`);
