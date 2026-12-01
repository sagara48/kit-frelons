/** Verrouillage de l'appli (facultatif, Paramètres → Sécurité) : empreinte, visage ou code du téléphone à l'ouverture
 *  et au retour après quelques minutes en arrière-plan. Le carnet (emplacements des nids, des ruchers) et le compte de
 *  partage restent ainsi protégés si le téléphone est prêté ou perdu déverrouillé. Le suivi en cours continue derrière. */
import { useSyncExternalStore } from 'react';
import { AppState, Platform } from 'react-native';
import * as LocalAuthentication from 'expo-local-authentication';
import { param } from './parametres';

let verrouille = false, fondDepuis = 0, demarre = false;
const abonnes = new Set<() => void>();
const publier = () => abonnes.forEach((f) => f());
export const useVerrouille = () => useSyncExternalStore((f) => { abonnes.add(f); return () => { abonnes.delete(f); }; }, () => verrouille, () => verrouille);

/** Le téléphone sait-il vérifier l'utilisateur (empreinte, visage ou code) ? */
export async function verrouPossible(): Promise<boolean> {
  if (Platform.OS === 'web') return false;
  try { return (await LocalAuthentication.getEnrolledLevelAsync()) !== LocalAuthentication.SecurityLevel.NONE; } catch { return false; }
}

export async function deverrouiller(): Promise<boolean> {
  // aucun moyen de s'identifier sur ce téléphone : on ne peut pas enfermer l'utilisateur dehors
  if (!(await verrouPossible())) { verrouille = false; publier(); return true; }
  try {
    const r = await LocalAuthentication.authenticateAsync({ promptMessage: 'Déverrouiller Frelons', cancelLabel: 'Annuler', disableDeviceFallback: false });
    if (r.success) { verrouille = false; publier(); return true; }
  } catch { /* ignore */ }
  return false;
}

export function demarrerVerrou() {
  if (demarre || Platform.OS === 'web') return;
  demarre = true;
  if (param().verrou) { verrouille = true; publier(); }
  AppState.addEventListener('change', (s) => {
    if (s === 'background') fondDepuis = Date.now();
    else if (s === 'active' && param().verrou && fondDepuis && Date.now() - fondDepuis > param().verrouDelaiMin * 60000) { verrouille = true; publier(); }
  });
}

/** Vérifie l'utilisateur avant de montrer un secret (code du kit). Sans empreinte ni code sur le téléphone : accepté. */
export async function verifierUtilisateur(motif: string): Promise<boolean> {
  if (!(await verrouPossible())) return true;
  try { return (await LocalAuthentication.authenticateAsync({ promptMessage: motif, cancelLabel: 'Annuler', disableDeviceFallback: false })).success; } catch { return false; }
}
