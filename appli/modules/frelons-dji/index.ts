/** Lecture du drone DJI par le kit DJI Mobile SDK v4 (module Android de l'appli). Absent (web, simulateur,
 *  compilation sans le module) : `dji` vaut null et l'écran de guidage le dit. Seules commandes : décollage,
 *  atterrissage, retour au départ et leur annulation ; photo du nid (caméra vers le bas). */
import { requireOptionalNativeModule, requireNativeView } from 'expo';
import type { ViewProps } from 'react-native';
import type React from 'react';

export type EtatDji = { etat: 'arrete' | 'enregistrement' | 'attente' | 'connecte' | 'erreur'; message: string; modele: string };
export type TelemetrieDji = {
  t: number; lat: number; lon: number; h: number; cap: number; /** inclinaison de la caméra (°, négatif vers le bas) ; absent des anciennes compilations */ tangage?: number; vn: number; ve: number; vz: number;
  sats: number; gps: string; vol: boolean; moteurs: boolean; mode: string; retour: boolean; maisonOk: boolean; batt: number; maisonLat: number; maisonLon: number;
};
type ModuleDji = {
  etat(): EtatDji;
  demarrer(): void;
  /** fonctions du drone lui-même ; la promesse est rejetée avec le message de DJI en cas de refus */
  decoller(): Promise<void>;
  atterrir(): Promise<void>;
  retourDepart(): Promise<void>;
  annuler(): Promise<void>;
  /** caméra vers le bas, image de la vidéo écrite dans `chemin` (téléphone), photo sur la carte du drone */
  photoNid(chemin: string): Promise<{ fichier: string | null; carte: boolean; erreur: string | null }>;
  addListener(ev: 'etat', f: (e: EtatDji) => void): { remove(): void };
  addListener(ev: 'telemetrie', f: (t: TelemetrieDji) => void): { remove(): void };
};

export const dji = requireOptionalNativeModule<ModuleDji>('FrelonsDji');
/** Vidéo du drone (null si le module n'est pas dans l'appli). */
export const VideoDji: React.ComponentType<ViewProps> | null = dji ? requireNativeView<ViewProps>('FrelonsDji') : null;
