/** Photo du nid par le drone : caméra vers le bas, image de la vidéo gardée sur le téléphone et rangée dans la fiche
 *  du nid (créée au besoin à l'endroit estimé), photo pleine définition sur la carte du drone. */
import { Directory, File, Paths } from 'expo-file-system';
import { dji } from '../../modules/frelons-dji';
import { store } from '../store/store';
import { majNid, nouveauNid } from './carnet';
import { journaliser } from './journal';
import { distM } from '../calc/geo';

export type PhotoNid = { ok: boolean; message: string };
export async function photographierNid(tag: number, nid: { lat: number; lon: number; errM: number }): Promise<PhotoNid> {
  if (!dji) return { ok: false, message: 'Kit DJI absent de cette version de l\'appli.' };
  try {
    const dir = new Directory(Paths.document, 'photos');
    if (!dir.exists) dir.create({ intermediates: true });
    const dest = new File(dir, `drone_tag${tag}_${Date.now()}.jpg`);
    const r = await dji.photoNid(decodeURIComponent(dest.uri.replace(/^file:\/\//, '')));
    let fiche = '';
    if (r.fichier) {
      // fiche du nid de ce tag la plus proche (150 m), sinon nouvelle fiche à l'endroit estimé
      const proche = store.get().nids.filter((n) => n.tag === tag && distM(n.lat, n.lon, nid.lat, nid.lon) < 150)[0];
      const id = proche ? proche.id : nouveauNid(tag, nid.lat, nid.lon, Math.round(nid.errM), 'drone');
      const photos = store.get().nids.find((n) => n.id === id)?.photos ?? [];
      majNid(id, { photos: [...photos, dest.uri] });
      fiche = proche ? 'image rangée dans la fiche du nid' : 'fiche du nid créée avec l\'image';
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
