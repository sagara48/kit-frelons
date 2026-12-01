/** Code du kit (sécurité des appareils, firmwares 1.5.0) : un seul code pour le toit, le portatif et l'écran de la voiture.
 *  Tiré au hasard par l'appli (16 caractères, 80 bits), gardé dans le coffre du téléphone, jamais dans les sauvegardes :
 *  le noter sur papier pour le retrouver (nouveau téléphone, appli réinstallée) et le taper sur l'écran de la voiture. */
import { useSyncExternalStore } from 'react';
import * as Crypto from 'expo-crypto';
import { ecrireSecret, lireSecret } from './coffre';
import { cleDuCode, codeValide, formaterCode, normaliserCode } from '../calc/hmac';

const ALPHABET = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789'; // 32 signes sans 0/O ni 1/I : 5 bits chacun
let code: string | null | undefined;
let cle: Uint8Array | null = null;
const abonnes = new Set<() => void>();

export function codeKit(): string | null {
  if (code === undefined) { code = lireSecret<string>('codeKit'); cle = code ? cleDuCode(code) : null; }
  return code;
}
export function cleKit(): Uint8Array | null { codeKit(); return cle; }
export const useCodeKit = () => useSyncExternalStore((f) => { abonnes.add(f); return () => { abonnes.delete(f); }; }, () => codeKit(), () => codeKit());

export function genererCode(): string {
  const b = Crypto.getRandomBytes(16);
  return formaterCode(Array.from(b, (x) => ALPHABET[x & 31]).join(''));
}
/** Enregistre (ou efface avec null) le code du kit. Renvoie false si le code est mal formé. */
export function definirCode(c: string | null): boolean {
  if (c !== null && !codeValide(c)) return false;
  code = c === null ? null : formaterCode(normaliserCode(c));
  cle = code ? cleDuCode(code) : null;
  ecrireSecret('codeKit', code);
  abonnes.forEach((f) => f());
  return true;
}
