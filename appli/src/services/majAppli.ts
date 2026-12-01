/** Mise à jour de l'appli elle-même : chaque compilation GitHub publie l'APK dans une « Release » du dépôt
 *  (étiquette apk-<numéro>). L'appli compare ce numéro au sien et propose de télécharger la nouvelle version. */
import * as Linking from 'expo-linking';
import { lireValeur, ecrireValeur } from '../db';
import { journaliser } from './journal';
import { param } from './parametres';
import { depotValide, lireRelease, type VersionDispo } from '../calc/securite';
export { depotValide, lireRelease, type VersionDispo };
export const depot = () => param().depot;

/** Numéro de compilation, inscrit par GitHub au moment de la compilation (0 = compilée ailleurs). */
export const BUILD = Number(process.env.EXPO_PUBLIC_BUILD ?? 0) || 0;

export async function derniereVersion(): Promise<VersionDispo | null> {
  if (!depotValide(depot())) throw new Error('Dépôt des mises à jour mal écrit (Paramètres) : « propriétaire/dépôt ».');
  const r = await fetch(`https://api.github.com/repos/${depot()}/releases/latest`, { headers: { Accept: 'application/vnd.github+json' } });
  if (r.status === 404) return null; // pas encore de release
  if (!r.ok) throw new Error(`GitHub : erreur ${r.status}`);
  const v = lireRelease(await r.json(), depot());
  ecrireValeur('majAppli', { verifieMs: Date.now(), dispo: v });
  return v;
}

export const plusRecente = (v: VersionDispo | null) => !!v && v.build > BUILD;

/** Ouvre le téléchargement de l'APK dans le navigateur ; Android propose ensuite de l'installer. */
export const telechargerApk = (v: VersionDispo) => {
  if (!v.url.startsWith(`https://github.com/${depot()}/releases/download/`)) return Promise.resolve(false);
  return Linking.openURL(v.url);
};

/** Au démarrage, au plus deux fois par jour : prévient s'il y a une nouvelle version. */
export async function verifierAuDemarrage(prevenir: (v: VersionDispo) => void) {
  const d = lireValeur<{ verifieMs: number; dispo: VersionDispo | null }>('majAppli');
  if (d && Date.now() - d.verifieMs < param().verifMajH * 3600e3) { if (plusRecente(d.dispo)) prevenir(d.dispo!); return; }
  try { const v = await derniereVersion(); if (plusRecente(v)) prevenir(v!); }
  catch (e) { journaliser('appli', 'etat', `Vérification de mise à jour impossible : ${String((e as Error).message ?? e)}`); }
}
