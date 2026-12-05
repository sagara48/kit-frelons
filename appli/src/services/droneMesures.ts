/** Deux mesures faites avec le drone, hors de la recherche guidée :
 *  - visées du nid sur la vidéo (calc/visee.ts) : position et hauteur du nid par deux visées ou plus ;
 *  - tour sur place (calc/tourDrone.ts) : direction d'un tag par rotation du drone, après étalonnage du montage. */
import { useSyncExternalStore } from 'react';
import { croiserVisees, type NidVise, type Visee } from '../calc/visee';
import { ajusterTour, directionTour, etalonnerTour, type EchTour, type Tour } from '../calc/tourDrone';
import { capDeg } from '../calc/geo';
import { ajouterDirectionOeil, store } from '../store/store';
import { majNid, nouveauNid } from './carnet';
import { changerParametres, param } from './parametres';
import { ecouterTrames } from './vols';
import { journaliser } from './journal';
import type { TelemetrieDji } from '../../modules/frelons-dji';

export type EtatMesures = {
  visees: Visee[]; nid: NidVise | null;
  tour: { enCours: boolean; tag: number | null; n: number; res: Tour | null; ou: { lat: number; lon: number } | null };
};
let etat: EtatMesures = { visees: [], nid: null, tour: { enCours: false, tag: null, n: 0, res: null, ou: null } };
const abonnes = new Set<() => void>();
const publier = (p: Partial<EtatMesures>) => { etat = { ...etat, ...p }; abonnes.forEach((f) => f()); };
export const useMesuresDrone = () => useSyncExternalStore((f) => { abonnes.add(f); return () => { abonnes.delete(f); }; }, () => etat, () => etat);

const teleOk = (t: TelemetrieDji | null): t is TelemetrieDji => !!t && Date.now() - t.t < 1500 && Number.isFinite(t.lat) && Number.isFinite(t.cap);

/* ---------- visées du nid ---------- */
/** u, v : endroit touché sur la vidéo (−1 à +1). Message d'erreur, ou null. */
export function viser(tele: TelemetrieDji | null, u: number, v: number): string | null {
  if (!teleOk(tele)) return 'Pas de position du drone (radiocommande branchée ?).';
  if (tele.tangage === undefined || !Number.isFinite(tele.tangage)) return 'Inclinaison de la caméra inconnue.';
  const visees = [...etat.visees, { lat: tele.lat, lon: tele.lon, h: tele.h, capDeg: tele.cap, tangageDeg: tele.tangage, u, v }].slice(-6);
  publier({ visees, nid: croiserVisees(visees) });
  return null;
}
export const effacerVisees = () => publier({ visees: [], nid: null });
/** Range le nid visé dans le carnet (fiche du tag s'il y en a un, sinon nid sans tag). Renvoie le numéro de la fiche. */
export function enregistrerNidVise(tag: number | null): number | null {
  const n = etat.nid;
  if (!n) return null;
  const id = nouveauNid(tag ?? -1, n.lat, n.lon, Math.max(3, Math.round(n.errM)), 'visées du drone');
  majNid(id, { hauteur: `${Math.round(n.hauteurM)} m au-dessus du décollage` });
  journaliser('drone', 'etat', `Nid visé : ${n.lat.toFixed(6)}, ${n.lon.toFixed(6)}, hauteur ${n.hauteurM} m, ± ${n.errM} m`);
  effacerVisees();
  return id;
}

/* ---------- tour sur place ---------- */
let ech: EchTour[] = [], arret: (() => void) | null = null, teleDe: (() => TelemetrieDji | null) | null = null;
/** Commence à noter (cap du drone, niveau du tag) à chaque trame de la nacelle. `tele` : lecture de la télémétrie DJI. */
export function demarrerTour(tag: number, tele: () => TelemetrieDji | null) {
  arreterTour();
  ech = []; teleDe = tele;
  publier({ tour: { enCours: true, tag, n: 0, res: null, ou: null } });
  arret = ecouterTrames((tr) => {
    const t = teleDe?.() ?? null, niv = tr.tags.find(([id]) => id === tag)?.[1];
    if (!teleOk(t) || niv === undefined) return;
    ech.push({ capDeg: t.cap, niv });
    if (ech.length > 600) ech.shift();                       // tour oublié en marche : mémoire bornée
    publier({ tour: { ...etat.tour, n: ech.length, res: ech.length % 5 === 0 ? ajusterTour(ech) : etat.tour.res, ou: { lat: t.lat, lon: t.lon } } });
  });
}
export function arreterTour() {
  arret?.(); arret = null;
  if (etat.tour.enCours) publier({ tour: { ...etat.tour, enCours: false, res: ajusterTour(ech) } });
}
/** Direction du tag d'après le dernier tour (null : pas de tour net, ou montage pas étalonné). */
export function directionDuTour(): number | null {
  const r = etat.tour.res, d = param().tourDroneDecalage;
  return r && r.sigmaDeg !== null && d >= 0 ? directionTour(r, d) : null;
}
/** Étalonnage : le tag est à l'endroit de sa fiche (là où il a été posé). Message. */
export function etalonnerSurFiche(): string {
  const { res, tag, ou } = etat.tour, f = tag !== null ? store.get().fichesTags[tag] : null;
  if (!res || res.sigmaDeg === null || !ou) return 'Faire d\'abord un tour complet et net.';
  if (!f || f.lat == null || f.lon == null) return 'La fiche de ce tag n\'a pas de position : la noter d\'abord (là où le tag est posé).';
  const d = etalonnerTour(res, capDeg(ou.lat, ou.lon, f.lat, f.lon));
  changerParametres({ tourDroneDecalage: d });
  journaliser('drone', 'etat', `Tour du drone étalonné : décalage ${d}°`);
  return `Étalonné : le tag est mieux reçu quand il est à ${d}° du nez du drone (sens des aiguilles).`;
}
/** Ajoute la direction du dernier tour à l'estimation du nid du tag. */
export function ajouterTourALEstimation(): string {
  const { res, tag, ou } = etat.tour, dir = directionDuTour();
  if (!res || tag === null || !ou || dir === null || res.sigmaDeg === null) return 'Pas de direction à ajouter.';
  ajouterDirectionOeil(tag, { lat: ou.lat, lon: ou.lon, deg: dir, t: Date.now(), src: 'tour', sig: res.sigmaDeg, ctr: res.amplitudeDb * 2 });
  return `Direction ${dir}° (± ${res.sigmaDeg}°) ajoutée à l'estimation du tag ${tag}.`;
}
