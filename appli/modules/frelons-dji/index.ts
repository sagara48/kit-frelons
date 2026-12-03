/** Lecture du drone DJI par le kit DJI Mobile SDK v4 (module Android de l'appli). Absent (web, simulateur,
 *  compilation sans le module) : `dji` vaut null et l'écran de guidage le dit. Aucune commande de vol. */
import { requireOptionalNativeModule, requireNativeView } from 'expo';
import type { ViewProps } from 'react-native';
import type React from 'react';

export type EtatDji = { etat: 'arrete' | 'enregistrement' | 'attente' | 'connecte' | 'erreur'; message: string; modele: string };
export type TelemetrieDji = {
  t: number; lat: number; lon: number; h: number; cap: number; vn: number; ve: number; vz: number;
  sats: number; gps: string; vol: boolean; moteurs: boolean; mode: string; batt: number; maisonLat: number; maisonLon: number;
};
type ModuleDji = {
  etat(): EtatDji;
  demarrer(): void;
  addListener(ev: 'etat', f: (e: EtatDji) => void): { remove(): void };
  addListener(ev: 'telemetrie', f: (t: TelemetrieDji) => void): { remove(): void };
};

export const dji = requireOptionalNativeModule<ModuleDji>('FrelonsDji');
let vue: React.ComponentType<ViewProps> | null = null;
/** Vidéo du drone (null si le module n'est pas dans l'appli). */
export function VideoDji(): React.ComponentType<ViewProps> | null {
  if (!dji) return null;
  if (!vue) vue = requireNativeView<ViewProps>('FrelonsDji');
  return vue;
}
