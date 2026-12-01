/** Format du fichier de sauvegarde (zip : sauvegarde.json + photos/). Sans dépendance au téléphone, pour les tests. */
import { strFromU8, strToU8, unzipSync, zipSync, type Zippable } from 'fflate';
import type { Sauvegarde } from '../db';

const nomFichier = (uri: string) => uri.split('/').pop() ?? uri;

/** Contenu du zip (testable sans téléphone : les photos sont lues par la fonction donnée). */
export function construireZip(s: Sauvegarde, lirePhoto: (uri: string) => Uint8Array | null): { zip: Uint8Array; photos: number; manquantes: number } {
  const fichiers: Zippable = {};
  let photos = 0, manquantes = 0;
  const nids = s.nids.map((n) => {
    let liste: string[] = [];
    try { liste = JSON.parse(String(n.photos ?? '[]')) as string[]; } catch {}
    const noms: string[] = [];
    for (const uri of liste) {
      const o = lirePhoto(uri);
      if (!o) { manquantes++; continue; }
      const nom = nomFichier(uri);
      fichiers[`photos/${nom}`] = [o, { level: 0 }]; // déjà compressées (JPEG)
      noms.push(nom); photos++;
    }
    return { ...n, photos: JSON.stringify(noms) };
  });
  fichiers['sauvegarde.json'] = strToU8(JSON.stringify({ ...s, nids }));
  return { zip: zipSync(fichiers, { level: 6 }), photos, manquantes };
}

/** Lecture d'un zip de sauvegarde : contenu et photos (nom → octets). Lève une erreur lisible si ce n'en est pas une. */
/** Limites d'une sauvegarde lue : un fichier piégé ne peut ni remplir le téléphone ni écrire hors du dossier des photos. */
export const LIMITES_ZIP = { fichiers: 5000, octets: 800 * 1024 * 1024, json: 50 * 1024 * 1024 };
/** Nom de photo acceptable : un simple nom de fichier image, sans dossier ni « .. ». */
export const nomPhotoSur = (n: string) => /^[\w.-]{1,120}\.(jpe?g|png|webp|heic)$/i.test(n) && !n.startsWith('.');

export function lireZip(octets: Uint8Array): { s: Sauvegarde; photos: Record<string, Uint8Array> } {
  let f: Record<string, Uint8Array>;
  let n = 0, total = 0;
  try {
    f = unzipSync(octets, {
      // refus avant décompression : trop de fichiers, trop gros une fois décompressés, ou nom suspect
      filter: (e) => {
        n++; total += e.originalSize;
        if (n > LIMITES_ZIP.fichiers || total > LIMITES_ZIP.octets) throw new Error('trop gros');
        return e.name === 'sauvegarde.json' || (e.name.startsWith('photos/') && nomPhotoSur(e.name.slice(7)));
      },
    });
  } catch (e) { throw new Error((e as Error).message === 'trop gros' ? 'Sauvegarde trop grosse ou piégée : refusée.' : 'Ce fichier n\'est pas un zip.'); }
  const j = f['sauvegarde.json'];
  if (!j) throw new Error('Ce zip n\'est pas une sauvegarde de l\'Appli Frelons (sauvegarde.json absent).');
  if (j.length > LIMITES_ZIP.json) throw new Error('Sauvegarde trop grosse : refusée.');
  let s: Sauvegarde;
  try { s = JSON.parse(strFromU8(j)) as Sauvegarde; } catch { throw new Error('Sauvegarde illisible.'); }
  if (!s || s.version !== 1 || !Array.isArray(s.nids) || !Array.isArray(s.reglages) || !Array.isArray(s.tags) || !Array.isArray(s.ruchers)) throw new Error('Sauvegarde illisible ou d\'une version inconnue.');
  s.reglages = s.reglages.filter((r) => r && typeof r.cle === 'string' && typeof r.valeur === 'string' && r.cle.length < 100);
  const photos: Record<string, Uint8Array> = {};
  for (const [k, v] of Object.entries(f)) if (k.startsWith('photos/') && nomPhotoSur(k.slice(7))) photos[k.slice(7)] = v;
  return { s, photos };
}
