/**
 * Guidage de la recherche du nid par le drone (étape 2 de docs/DRONE_AUTONOME.md) : l'appli ne pilote pas, elle dit où
 * aller. Entrées : trames de la nacelle (niveau du tag suivi, 2 fois/s, via le dos de l'écran) et télémétrie du drone
 * (kit DJI : position, hauteur au-dessus du décollage, cap) ; à défaut de télémétrie récente, le GPS de la nacelle.
 * Calcul : calc/recherche.ts (carte de probabilité, point suivant). Sorties : état pour l'écran de guidage de l'appli,
 * et ligne « G » envoyée au dos de l'écran, qui la relaie à l'écran de la voiture.
 */
import { useSyncExternalStore } from 'react';
import { appliquerApriori, carteInitiale, mesurer, prochainPoint, RECHERCHE_SOIR, type Carte, type Proposition, type XY } from '../calc/recherche';
import { poidsApriori, texteTrame, tramer } from '../calc/apriori';
import { terrainAutour } from './terrainOsm';
import { photographierNid } from './photoDrone';
import { ligneDebut, ligneMesure, lignePropose } from '../calc/rejeu';
import { demarrerEssai, noterEssai } from './essais';
import { distM } from '../calc/geo';
import { dji, type EtatDji, type TelemetrieDji } from '../../modules/frelons-dji';
import { groupesTags, store } from '../store/store';
import { ecouterTrames, envoyerAuDos } from './vols';
import { journaliser } from './journal';

export type EtatGuidage = {
  actif: boolean; tag: number | null; message: string;
  dji: EtatDji; tele: TelemetrieDji | null;
  /** origine du repère local (estimation de départ) */
  lat0: number; lon0: number;
  proposition: (Proposition & { cibleLat: number; cibleLon: number; nidLat: number; nidLon: number; distM: number; capCible: number }) | null;
  trames: number; entendues: number; dernierNiveau: number | null;
};
const djiArrete: EtatDji = { etat: 'arrete', message: '', modele: '' };
let etat: EtatGuidage = { actif: false, tag: null, message: '', dji: djiArrete, tele: null, lat0: 0, lon0: 0, proposition: null, trames: 0, entendues: 0, dernierNiveau: null };
const abonnes = new Set<() => void>();
const publier = (p: Partial<EtatGuidage>) => { etat = { ...etat, ...p }; abonnes.forEach((f) => f()); };
/** dernière télémétrie du drone (lecture directe, hors affichage) */
export const lireTele = () => etat.tele;
export const useGuidage = () => useSyncExternalStore((f) => { abonnes.add(f); return () => { abonnes.delete(f); }; }, () => etat, () => etat);

// ---------- repère local (mètres autour de l'estimation de départ) ----------
const KY = 111320;
const kx = () => KY * Math.cos((etat.lat0 * Math.PI) / 180);
const versXY = (lat: number, lon: number): XY => ({ x: (lon - etat.lon0) * kx(), y: (lat - etat.lat0) * KY });
const versLatLon = (p: XY) => ({ lat: etat.lat0 + p.y / KY, lon: etat.lon0 + p.x / kx() });
const capVers = (la1: number, lo1: number, la2: number, lo2: number) => {
  const y = Math.sin(((lo2 - lo1) * Math.PI) / 180) * Math.cos((la2 * Math.PI) / 180);
  const x = Math.cos((la1 * Math.PI) / 180) * Math.sin((la2 * Math.PI) / 180) - Math.sin((la1 * Math.PI) / 180) * Math.cos((la2 * Math.PI) / 180) * Math.cos(((lo2 - lo1) * Math.PI) / 180);
  return ((Math.atan2(y, x) * 180) / Math.PI + 360) % 360;
};

// ---------- kit DJI : branché une seule fois ----------
let djiBranche = false;
function brancherDji() {
  if (djiBranche || !dji) return;
  djiBranche = true;
  dji.addListener('etat', (e) => { publier({ dji: e }); journaliser('drone', 'etat', `DJI : ${e.message}`); });
  dji.addListener('telemetrie', (t) => publier({ tele: t }));
  publier({ dji: dji.etat() });
  dji.demarrer();
}
/** Décollage, atterrissage, retour au départ, annulation : fonctions du drone lui-même, notées au journal.
 *  Renvoie null, ou le message de refus (drone ou appli). */
export async function commandeDrone(quoi: 'decoller' | 'atterrir' | 'retourDepart' | 'annuler'): Promise<string | null> {
  const nom = { decoller: 'Décollage', atterrir: 'Atterrissage', retourDepart: 'Retour au départ', annuler: 'Annulation' }[quoi];
  if (!dji) return 'Kit DJI absent de cette version de l\'appli.';
  try {
    await dji[quoi]();
    journaliser('drone', 'etat', `${nom} demandé au drone`);
    return null;
  } catch (e) {
    const m = e instanceof Error ? e.message : String(e);
    journaliser('drone', 'erreur', `${nom} : ${m}`);
    return m;
  }
}

/** Démarre le kit DJI (clé, puis attente de la radiocommande) sans lancer le guidage : vidéo et télémétrie. */
export function demarrerDji() { if (!dji) { publier({ message: 'Kit DJI absent de cette version de l\'appli.' }); return; } brancherDji(); }

// ---------- guidage ----------
/** A priori du terrain (calc/apriori.ts). */
const APRIORI_TERRAIN = true;
let carte: Carte | null = null;
let arretTrames: (() => void) | null = null;
let minuterie: ReturnType<typeof setInterval> | null = null;

/** Lieux où le frelon chasse sûrement : là où il a été marqué (fiche du tag) et ruchers à moins de 400 m. */
function lieuxDeChasse(tags: number[]): XY[] {
  const e = store.get(), l: XY[] = [];
  for (const tag of tags) {
    const f = e.fichesTags[tag];
    if (f?.lat == null || f.lon == null) continue;
    const p = versXY(f.lat, f.lon);
    if (!l.some((q) => Math.hypot(q.x - p.x, q.y - p.y) < 30)) l.push(p);
  }
  for (const r of e.ruchers) if (distM(r.lat, r.lon, etat.lat0, etat.lon0) < 400) l.push(versXY(r.lat, r.lon));
  return l;
}

/** Lance le guidage pour un tag, à partir de son nid estimé (voiture, portatif…). Renvoie un message d'erreur ou null. */
/** `soir` : frelon rentré au nid (soleil bas) — toutes les trames viennent du nid (réglages RECHERCHE_SOIR). */
export function demarrerGuidage(tag: number, soir = false): string | null {
  const e0 = store.get(), seul = e0.tags[tag]?.fusion;
  if (!seul?.ok) return `Pas encore d'estimation du nid pour le tag ${tag} : rouler ou marcher d'abord pour en avoir une.`;
  // d'autres frelons marqués rentrent au même nid : départ sur l'estimation commune, et leurs trames « au nid » comptent
  const g = groupesTags(e0).groupes.find((x) => x.tags.includes(tag));
  const fus = g && g.fusion.errM < seul.errM ? g.fusion : seul;
  const amis = g ? g.tags.filter((x) => x !== tag) : [];
  arreterGuidage();
  etat = { ...etat, lat0: fus.lat, lon0: fus.lon };
  const c0 = carte = carteInitiale(Math.max(20, fus.errM), soir ? RECHERCHE_SOIR : undefined, lieuxDeChasse([tag, ...amis]));
  photoFaite = false;
  // boîte noire (calc/rejeu.ts) : tout ce que le calcul reçoit va dans l'enregistrement de la sortie
  demarrerEssai(true);
  noterEssai('V', ligneDebut(tag, fus.lat, fus.lon, Math.max(20, fus.errM), soir, amis, c0.chasses.map((q) => q.xy)));
  const depart = `Recherche ${soir ? 'du soir ' : ''}du nid du tag ${tag}${amis.length ? ` (même nid que ${amis.join(', ')})` : ''} (départ : ± ${Math.round(fus.errM)} m)`;
  publier({ actif: true, tag, proposition: null, trames: 0, entendues: 0, dernierNiveau: null, message: depart });
  // a priori du terrain : arrive quand la carte répond (ou jamais, sans réseau) ; ne s'applique qu'à la carte de ce vol
  if (APRIORI_TERRAIN) terrainAutour(fus.lat, fus.lon, c0.r.rayonM).then((formes) => {
    if (carte !== c0 || !formes.length) return;
    const tr = tramer(formes, c0.r.rayonM, c0.r.pasM);
    if (!appliquerApriori(c0, tr.classes, (cl, hz) => poidsApriori(cl, hz, tr.nArbres > 0))) return;
    publier({ message: `${depart}. ${texteTrame(tr)}` });
    noterEssai('V', `a,${tr.nArbres},${tr.nBatis},${tr.nEaux}`);
    journaliser('drone', 'etat', texteTrame(tr));
  }).catch(() => {});
  journaliser('drone', 'etat', `Guidage du tag ${tag} lancé`);
  brancherDji();
  arretTrames = ecouterTrames((tr) => {
    if (!carte || !etat.actif) return;
    // position et hauteur : télémétrie DJI récente (plus précise), sinon GPS de la nacelle
    const te = etat.tele && Date.now() - etat.tele.t < 1500 && Number.isFinite(etat.tele.lat) ? etat.tele : null;
    if (!te && !tr.fix) return;
    const pos = te ? versXY(te.lat, te.lon) : versXY(tr.lat, tr.lon);
    const h = te ? te.h : null;
    if (h === null || h < 10) return;                          // au sol ou au décollage : rien d'utile
    const niv = tr.tags.find(([id]) => id === tag)?.[1] ?? null;
    const nid = niv === null ? null : tr.auNid?.[tag] ?? null;
    mesurer(carte, pos, h, niv, nid);
    noterEssai('V', ligneMesure(pos, h, niv, nid));
    // frelons du même nid : seules leurs trames « au nid » situent le nid (dehors, ils chassent ailleurs)
    for (const a of amis) { const na = tr.tags.find(([id]) => id === a)?.[1]; if (na != null && tr.auNid?.[a] === true) { mesurer(carte, pos, h, na, true); noterEssai('V', ligneMesure(pos, h, na, true, a)); } }
    publier({ trames: carte.nMesures, entendues: carte.nEntendu, dernierNiveau: niv });
  });
  minuterie = setInterval(calculer, 3000);
  return null;
}

function calculer() {
  if (!carte || !etat.actif || etat.tag === null) return;
  const te = etat.tele && Date.now() - etat.tele.t < 3000 && Number.isFinite(etat.tele.lat) ? etat.tele : null;
  if (!te || carte.nMesures < 5) return;
  const ici = versXY(te.lat, te.lon);
  const p = prochainPoint(carte, ici, te.h);
  const c = versLatLon(p.cible), n = versLatLon(p.etat.map);
  const prop = { ...p, cibleLat: c.lat, cibleLon: c.lon, nidLat: n.lat, nidLon: n.lon, distM: distM(te.lat, te.lon, c.lat, c.lon), capCible: capVers(te.lat, te.lon, c.lat, c.lon) };
  const verif = !p.fini && p.etat.rayon95 <= carte.r.rayonFinM;
  publier({ proposition: prop });
  noterEssai('V', lignePropose(p.cible, p.h, p.etat.rayon95, p.fini, p.etat.map));
  if (p.fini && etat.proposition && !etat.proposition.fini) journaliser('drone', 'etat', `Nid confirmé (tag ${etat.tag}) à ± ${Math.round(p.etat.rayon95)} m`);
  // nid confirmé et drone au-dessus (15 m) : photo du nid, une fois
  if (p.fini && !photoFaite && distM(te.lat, te.lon, n.lat, n.lon) < 15) { photoFaite = true; photoDuNid().catch(() => {}); }
  // relais vers l'écran de la voiture (voir firmware/sol et ecran_voiture/main/drone.c)
  const f = (v: number, k = 6) => v.toFixed(k);
  envoyerAuDos(`G,${etat.tag},${f(c.lat)},${f(c.lon)},${Math.round(p.h)},${Math.round(p.etat.rayon95)},${p.fini ? 2 : verif ? 1 : 0},${f(n.lat)},${f(n.lon)}`).catch(() => {});
}

let photoFaite = false;
/** Photo du nid estimé (bouton, ou d'elle-même à la confirmation) : services/photoDrone.ts. */
export async function photoDuNid(): Promise<string> {
  const tag = etat.tag, p = etat.proposition;
  if (tag === null || !p) return 'Lancer le guidage d\'abord.';
  const r = await photographierNid(tag, { lat: p.nidLat, lon: p.nidLon, errM: p.etat.rayon95 });
  publier({ message: r.message });
  return r.message;
}

export function arreterGuidage() {
  arretTrames?.(); arretTrames = null;
  if (minuterie) clearInterval(minuterie); minuterie = null;
  if (etat.actif) { journaliser('drone', 'etat', 'Guidage arrêté'); noterEssai('V', 'fin'); }
  carte = null;
  publier({ actif: false, proposition: null, message: '' });
}
