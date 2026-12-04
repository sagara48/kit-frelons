/** Photo d'un nid rangée dans sa fiche : la fiche du nid de ce tag la plus proche (150 m), sinon une fiche créée à
 *  l'endroit donné. Sert à la photo du drone (services/photoDrone.ts) et à celle prise à pied avec le portatif. */
import * as ImagePicker from 'expo-image-picker';
import { Directory, File, Paths } from 'expo-file-system';
import { distM } from '../calc/geo';
import { store } from '../store/store';
import { majNid, nouveauNid } from './carnet';

export function dossierPhotos(): Directory {
  const dir = new Directory(Paths.document, 'photos');
  if (!dir.exists) dir.create({ intermediates: true });
  return dir;
}
/** Range une photo déjà dans le dossier des photos. Renvoie ce qui a été fait (phrase courte). */
export function rangerPhotoNid(tag: number, ou: { lat: number; lon: number; errM: number }, uri: string, sources: string): { nidId: number; texte: string } {
  const proche = store.get().nids.filter((n) => n.tag === tag && distM(n.lat, n.lon, ou.lat, ou.lon) < 150)[0];
  const id = proche ? proche.id : nouveauNid(tag, ou.lat, ou.lon, Math.round(ou.errM), sources);
  const photos = store.get().nids.find((n) => n.id === id)?.photos ?? [];
  majNid(id, { photos: [...photos, uri] });
  return { nidId: id, texte: proche ? 'photo rangée dans la fiche du nid' : 'fiche du nid créée avec la photo' };
}
/** Photo prise avec le téléphone (à pied, portatif en main) et rangée dans la fiche du nid du tag. Message d'erreur, ou null. */
export async function photographierNidAPied(tag: number, ou: { lat: number; lon: number; errM: number }): Promise<{ nidId: number; texte: string } | string | null> {
  const perm = await ImagePicker.requestCameraPermissionsAsync();
  if (!perm.granted) return 'Autorisation de l\'appareil photo refusée.';
  const r = await ImagePicker.launchCameraAsync({ quality: 0.6 });
  if (r.canceled || !r.assets[0]) return null;
  try {
    const dest = new File(dossierPhotos(), `pied_tag${tag}_${Date.now()}.jpg`);
    new File(r.assets[0].uri).copySync(dest);
    return rangerPhotoNid(tag, ou, dest.uri, 'portatif');
  } catch (e) { return e instanceof Error ? e.message : String(e); }
}
