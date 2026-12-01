/** Contrôles de sécurité sans dépendance au téléphone (testés) : mots de passe, adresse du serveur, dépôt et
 *  publications GitHub des mises à jour. */

/** Mot de passe acceptable : 10 caractères au moins, pas une suite évidente. Renvoie le problème, ou null. */
export function problemeMotDePasse(m: string, email = ''): string | null {
  if (m.length < 10) return 'Mot de passe trop court : 10 caractères au moins (une phrase courte convient : « frelons-du-verger-43 »).';
  const bas = m.toLowerCase();
  if (/^(.)\1+$/.test(m) || /^(0123456789|1234567890|azertyuiop|qwertyuiop|motdepasse|password)/.test(bas)) return 'Mot de passe trop simple.';
  const local = email.split('@')[0]?.toLowerCase();
  if (local && local.length >= 4 && bas.includes(local)) return 'Le mot de passe ne doit pas contenir l\'adresse e-mail.';
  if (/frelons?$/.test(bas) && bas.length < 12) return 'Mot de passe trop simple.';
  return null;
}

/** Serveur utilisable : adresse en https (jamais en clair : le mot de passe et les jetons y passent) et clé publique. */
export const serveurComplet = (s: { url: string; cle: string }) => /^https:\/\/[a-z0-9.-]+(:\d+)?(\/[\w.-]*)*$/i.test(s.url.trim()) && s.cle.trim().length > 20 && !/\s/.test(s.cle.trim());

/** Dépôt GitHub où chercher les versions (Paramètres → Partage et mises à jour) : « propriétaire/dépôt » seulement. */
export const depotValide = (d: string) => /^[A-Za-z0-9-]{1,39}\/[A-Za-z0-9._-]{1,100}$/.test(d) && !d.includes('..');

export type VersionDispo = { build: number; url: string; taille: number; date: string; notes: string; page: string };

/** Lecture de la réponse GitHub (testable). null si elle ne contient pas d'APK. */
export function lireRelease(j: { tag_name?: string; html_url?: string; published_at?: string; body?: string | null; assets?: { name: string; browser_download_url: string; size: number }[] }, dep: string): VersionDispo | null {
  const build = Number(/^apk-(\d+)$/.exec(j.tag_name ?? '')?.[1] ?? NaN);
  // l'APK doit venir du dépôt réglé, téléchargée depuis GitHub en https (pas d'adresse ailleurs glissée dans la réponse)
  const prefixe = `https://github.com/${dep}/releases/download/`;
  const apk = j.assets?.find((a) => /^frelons-\d+\.apk$/.test(a.name) && a.browser_download_url.startsWith(prefixe));
  if (!Number.isFinite(build) || !apk || apk.size < 1e6 || apk.size > 300e6) return null;
  return { build, url: apk.browser_download_url, taille: apk.size, date: j.published_at ?? '', notes: (j.body ?? '').trim(), page: j.html_url ?? '' };
}
