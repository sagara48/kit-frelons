/**
 * Guidage de la recherche du nid par le drone (étape 2 de docs/DRONE_AUTONOME.md) : l'appli ne pilote pas, elle dit où
 * aller. Entrées : trames de la nacelle (niveau du tag suivi, 2 fois/s, via le dos de l'écran) et télémétrie du drone
 * (kit DJI : position, hauteur au-dessus du décollage, cap) ; à défaut de télémétrie récente, le GPS de la nacelle.
 * Calcul : calc/recherche.ts (carte de probabilité, point suivant). Sorties : état pour l'écran de guidage de l'appli,
 * et ligne « G » envoyée au dos de l'écran, qui la relaie à l'écran de la voiture.
 */
import { useSyncExternalStore } from 'react';
import { carteInitiale, mesurer, prochainPoint, type Carte, type Proposition, type XY } from '../calc/recherche';
import { distM } from '../calc/geo';
import { dji, type EtatDji, type TelemetrieDji } from '../../modules/frelons-dji';
import { store } from '../store/store';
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
let carte: Carte | null = null;
let arretTrames: (() => void) | null = null;
let minuterie: ReturnType<typeof setInterval> | null = null;

/** Lieux où le frelon chasse sûrement : là où il a été marqué (fiche du tag) et ruchers à moins de 400 m. */
function lieuxDeChasse(tag: number): XY[] {
  const e = store.get(), l: XY[] = [];
  const f = e.fichesTags[tag];
  if (f?.lat != null && f.lon != null) l.push(versXY(f.lat, f.lon));
  for (const r of e.ruchers) if (distM(r.lat, r.lon, etat.lat0, etat.lon0) < 400) l.push(versXY(r.lat, r.lon));
  return l;
}

/** Lance le guidage pour un tag, à partir de son nid estimé (voiture, portatif…). Renvoie un message d'erreur ou null. */
export function demarrerGuidage(tag: number): string | null {
  const fus = store.get().tags[tag]?.fusion;
  if (!fus?.ok) return `Pas encore d'estimation du nid pour le tag ${tag} : rouler ou marcher d'abord pour en avoir une.`;
  arreterGuidage();
  etat = { ...etat, lat0: fus.lat, lon0: fus.lon };
  carte = carteInitiale(Math.max(20, fus.errM), undefined, lieuxDeChasse(tag));
  publier({ actif: true, tag, proposition: null, trames: 0, entendues: 0, dernierNiveau: null, message: `Recherche du nid du tag ${tag} (départ : ± ${Math.round(fus.errM)} m)` });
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
    mesurer(carte, pos, h, niv, niv === null ? null : tr.auNid?.[tag] ?? null);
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
  if (p.fini && etat.proposition && !etat.proposition.fini) journaliser('drone', 'etat', `Nid confirmé (tag ${etat.tag}) à ± ${Math.round(p.etat.rayon95)} m`);
  // relais vers l'écran de la voiture (voir firmware/sol et ecran_voiture/main/drone.c)
  const f = (v: number, k = 6) => v.toFixed(k);
  envoyerAuDos(`G,${etat.tag},${f(c.lat)},${f(c.lon)},${Math.round(p.h)},${Math.round(p.etat.rayon95)},${p.fini ? 2 : verif ? 1 : 0},${f(n.lat)},${f(n.lon)}`).catch(() => {});
}

export function arreterGuidage() {
  arretTrames?.(); arretTrames = null;
  if (minuterie) clearInterval(minuterie); minuterie = null;
  if (etat.actif) journaliser('drone', 'etat', 'Guidage arrêté');
  carte = null;
  publier({ actif: false, proposition: null, message: '' });
}
