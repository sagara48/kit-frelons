/** Liens entrants (frelons://…, ouverts par un QR, un widget, une notification ou une page web) : seuls quelques
 *  écrans sont accessibles de l'extérieur, sans paramètre libre ; tout le reste ramène à l'accueil. Aucun lien ne peut
 *  déclencher une action (enregistrement, envoi, micro) sans geste dans l'appli, sauf le micro du widget, qui porte un
 *  jeton propre à ce téléphone. Calcul pur (testé). */
const ECRANS = new Set(['', 'tags', 'nids', 'registre', 'pieges', 'nid-ici', 'pose-tag', 'chrono', 'carte', 'portatif', 'conduite']);

/** Chemin interne autorisé pour un lien reçu, ou '/' s'il ne l'est pas. jeton : jeton du micro de ce téléphone. */
export function filtrerLien(brut: string, jeton: string | null): string {
  let chemin = brut.trim();
  chemin = chemin.replace(/^frelons:\/\//i, '/').replace(/^[a-z][a-z0-9+.-]*:\/\/[^/]*/i, '');
  const [p, q = ''] = chemin.split('?');
  const segs = p.split('/').filter(Boolean);
  if (segs.length === 2 && segs[0] === 'tag' && /^\d{1,3}$/.test(segs[1]) && Number(segs[1]) <= 255) return `/tag/${Number(segs[1])}`;
  if (segs.length > 1 || (segs.length === 1 && !ECRANS.has(segs[0]))) return '/';
  const ecran = segs[0] ?? '';
  if (ecran === 'chrono') {
    const m = new URLSearchParams(q).get('micro');
    return m && jeton && m === jeton ? `/chrono?micro=${encodeURIComponent(jeton)}` : '/chrono';
  }
  return `/${ecran}`;
}

/** Chemin interne d'une notification de l'appli : un simple chemin d'écran, jamais une adresse extérieure. */
export const cheminInterne = (u: unknown): string | null =>
  typeof u === 'string' && /^\/[A-Za-z0-9\-/[\]]*(\?[A-Za-z0-9=&%._-]*)?$/.test(u) && !u.startsWith('//') ? u : null;
