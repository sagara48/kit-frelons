/** Jeton du bouton Micro du widget : seul un lien qui le porte peut ouvrir le Chrono micro allumé (une page web ou un
 *  autre appli ne le connaît pas). Tiré au hasard à la première utilisation, gardé dans le coffre du téléphone. */
import * as Crypto from 'expo-crypto';
import { ecrireSecret, lireSecret } from './coffre';

let j: string | null = null;
export function jetonMicro(): string {
  if (j) return j;
  j = lireSecret<string>('jetonMicro');
  if (!j) {
    try { j = Array.from(Crypto.getRandomBytes(12), (b) => b.toString(16).padStart(2, '0')).join(''); } catch { j = `${Date.now().toString(36)}${Math.random().toString(36).slice(2)}`; }
    ecrireSecret('jetonMicro', j);
  }
  return j;
}
