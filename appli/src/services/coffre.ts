/** Coffre du téléphone (expo-secure-store : chiffré par le Keystore d'Android, propre à l'appli, jamais sauvegardé ni
 *  copié avec la base) pour les secrets : jetons de session du compte. Sur le web (aperçu), simple mémoire. */
import { Platform } from 'react-native';
import * as SecureStore from 'expo-secure-store';

const memoire = new Map<string, string>();
const OPTIONS: SecureStore.SecureStoreOptions = { keychainAccessible: SecureStore.WHEN_UNLOCKED_THIS_DEVICE_ONLY };

export function lireSecret<T>(cle: string): T | null {
  try {
    const t = Platform.OS === 'web' ? memoire.get(cle) ?? null : SecureStore.getItem(cle, OPTIONS);
    return t ? (JSON.parse(t) as T) : null;
  } catch { return null; }
}
export function ecrireSecret(cle: string, v: unknown) {
  const t = v === null || v === undefined ? null : JSON.stringify(v);
  if (Platform.OS === 'web') { if (t === null) memoire.delete(cle); else memoire.set(cle, t); return; }
  try {
    if (t === null) SecureStore.deleteItemAsync(cle, OPTIONS).catch(() => {});
    else SecureStore.setItem(cle, t, OPTIONS);
  } catch { /* coffre indisponible : rien n'est gardé (on se reconnectera) */ }
}
