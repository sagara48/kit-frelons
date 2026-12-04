/** Photo du nid par le drone : caméra vers le bas, image de la vidéo gardée sur le téléphone et rangée dans la fiche
 *  du nid (créée au besoin à l'endroit estimé), photo pleine définition sur la carte du drone. */
import { File } from 'expo-file-system';
import { dji } from '../../modules/frelons-dji';
import { dossierPhotos, rangerPhotoNid } from './photoNid';
import { journaliser } from './journal';

export type PhotoNid = { ok: boolean; message: string };
export async function photographierNid(tag: number, nid: { lat: number; lon: number; errM: number }): Promise<PhotoNid> {
  if (!dji) return { ok: false, message: 'Kit DJI absent de cette version de l\'appli.' };
  try {
    const dest = new File(dossierPhotos(), `drone_tag${tag}_${Date.now()}.jpg`);
    const r = await dji.photoNid(decodeURIComponent(dest.uri.replace(/^file:\/\//, '')));
    let fiche = '';
    if (r.fichier) {
      fiche = rangerPhotoNid(tag, nid, dest.uri, 'drone').texte.replace('photo', 'image');
    }
    const message = [fiche || 'pas d\'image de la vidéo', r.carte ? 'photo sur la carte du drone' : `pas de photo sur la carte du drone${r.erreur ? ` (${r.erreur})` : ''}`].join(' ; ');
    journaliser('drone', r.fichier || r.carte ? 'etat' : 'erreur', `Photo du nid (tag ${tag}) : ${message}`);
    return { ok: !!r.fichier || r.carte, message: `Photo du nid : ${message}.` };
  } catch (e) {
    const m = e instanceof Error ? e.message : String(e);
    journaliser('drone', 'erreur', `Photo du nid : ${m}`);
    return { ok: false, message: m };
  }
}
