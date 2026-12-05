/**
 * État partagé de l'appli. Toutes les sources (simulation, toit Bluetooth) passent par recevoirLigneToit(),
 * exactement comme l'écran de la voiture traite les lignes reçues.
 */
import { useRef, useSyncExternalStore } from 'react';
import { parseToit, type LigneC, type LigneK, type LigneS } from '../proto/toit';
import { parsePortatif, type PortatifEst, type PortatifEtal, type PortatifSt, type PortatifSw, type PortatifTag, type PortatifTour } from '../proto/portatif';
import type { VersionAppareil } from '../calc/versions';
import { ajouterPas, type Pas } from '../calc/traceAPied';
import { causeAnormale, causeRedemarrage, decoderEtat, dureeTag, noirMaisFroid, noterEtat, sejourAuNid, sejourDuTag, type Activite, type ChronoTag } from '../calc/activite';
import { mouvement, noterNiveau, type Niveaux } from '../calc/stabilite';
import { journaliser } from '../services/journal';
import { ajouterReleve, qSelonEtat, type Ligne } from '../calc/releves';
import { fusionner, sigmaTour, type DirectionOeil, type Fusion, type PointPortatif, type Sources } from '../calc/fusion';
import { regrouper, type Regroupement } from '../calc/groupes';
import type { FicheTag, Nid, Piege, Rucher } from '../db';
import { appatActif, chronoVide, lacher, manuel, messageRetour, presencePortatif, sourcesFusion, tic, tramePortatif, trameToit, type Chrono, type Reglages } from '../calc/appat';

export type TagEtat = {
  id: number;
  r: number[]; // dBm des 5 voies (4 directives + omni), −128 = muette
  rel: number; abs: number; q: number; pile: number;
  dernierMs: number; nReleves: number;
  lignes: Ligne[]; oeil: DirectionOeil[]; portatif: PointPortatif[];
  fusion: Fusion | null;
};
export type PointTrajet = { lat: number; lon: number };
export type Source = 'aucune' | 'simulation' | 'toit';
export type EtatConnexion = 'arrete' | 'recherche' | 'connecte' | 'erreur';

/** Récepteur portatif : connexion séparée de celle du toit (les deux peuvent être connectés ensemble). */
export type PortatifEtat = {
  source: 'aucune' | 'simulation' | 'ble';
  connexion: EtatConnexion;
  message: string;
  st: PortatifSt | null;
  sw: PortatifSw | null;
  autres: Record<number, PortatifTag>;
  recuMs: number; // Date.now() de la dernière ligne reçue
  historique: number[]; // niveau du tag suivi (dBm), 1 par seconde, 120 dernières secondes
  version: VersionAppareil | null; // firmware et protocole annoncés (réponse à « ver »)
  cible?: string | null; // nom du point envoyé au portatif (flèche en mode NAV)
  pasRecus?: number; // points de la carte à pied reçus du portatif après une période sans téléphone
  est?: PortatifEst | null; // nid estimé en marchant
  etal?: PortatifEtal | null; // dernier résultat d'étalonnage
  tour?: (PortatifTour & { sig: number | null; recuMs: number }) | null; // dernier tour sur soi-même (1.4.0)
};
const portatifInitial = (): PortatifEtat => ({ source: 'aucune', connexion: 'arrete', message: '', st: null, sw: null, autres: {}, recuMs: 0, historique: [], version: null });

/** Étalonnage du toit : nombre de trames recueillies (−1 = pas en cours), dernière réponse K, dernier résultat. */
export type ResultatEtalonnage = { fwd: number; beam: number; gains: number[]; errDeg: number; n: number; date: number; diagramme?: boolean; errModele?: number };
export type EtalonnageEtat = { n: number; dernierK: (LigneK & { recuMs: number }) | null; resultat: ResultatEtalonnage | null; posOk: boolean; enCours: boolean };
const etalonnageInitial = (): EtalonnageEtat => ({ n: -1, dernierK: null, resultat: null, posOk: false, enCours: false });

/** Position et boussole du téléphone (expo-location). */
export type Telephone = { lat: number; lon: number; precision: number; recuMs: number } | null;
export type Boussole = { cap: number; precision: number } | null; // precision 0..3 (3 = bonne)
/** Réglages des sons et alertes (écran Alertes), sauvegardés. */
export type ReglagesAlertes = {
  sonSignal: boolean; volume: number; voix: boolean;
  nouveauTag: boolean; tagPerdu: boolean; pileFaible: boolean; retourAppat: boolean; nidLocalise: boolean; approcheNid: boolean; batterie: boolean; rentreSoir: boolean;
};
export const alertesDefaut = (): ReglagesAlertes => ({
  sonSignal: true, volume: 0.7, voix: true, nouveauTag: true, tagPerdu: true, pileFaible: true, retourAppat: true, nidLocalise: true, approcheNid: true, batterie: true, rentreSoir: true,
});

/** Station fixe : le toit sur un trépied au rucher relève les départs de tous les frelons tagués. */
export type Station = { lat: number; lon: number; rucherId: number | null; nom: string; debutMs: number } | null;

export type Etat = {
  station: Station;
  telephone: Telephone;
  boussole: Boussole;
  alertes: ReglagesAlertes;
  bandeau: { texte: string; grave: boolean; ms: number } | null; // dernière alerte affichée en haut des écrans
  nids: Nid[];
  fichesTags: Record<number, FicheTag>;
  ruchers: Rucher[];
  pieges: Piege[];
  etalonnage: EtalonnageEtat;
  arretAutoMin: number; // réglage « auto » envoyé au toit (le toit ne le renvoie pas)
  portatif: PortatifEtat;
  chrono: Chrono; // copie publiée de l'état du chrono à l'appât
  source: Source;
  connexion: EtatConnexion;
  message: string;
  horlogeMs: number; // temps de la source (ms depuis le départ en simulation, Date.now() en direct)
  toit: LigneS | null;
  config: LigneC | null;
  versionToit: VersionAppareil | null; // firmware du chef, protocole, voies (ligne V)
  tags: Record<number, TagEtat>;
  activites: Record<number, Activite>; // au nid / en chasse et sorties de chasse, par tag (toit et portatif)
  pas: Record<number, Pas[]>; // carte du signal à pied (portatif), par tag
  trajet: PointTrajet[];
  tagChoisi: number | null;
  vitesseSim: number;
  evenements: string[];
  reprise: { t: number; toit: boolean; portatif: boolean; nTags: number } | null; // sortie reprise au démarrage après une coupure
};

const initial = (): Etat => ({
  station: null,
  telephone: null, boussole: null, alertes: alertesDefaut(), bandeau: null, nids: [], fichesTags: {}, ruchers: [], pieges: [],
  etalonnage: etalonnageInitial(),
  arretAutoMin: 10,
  portatif: portatifInitial(),
  chrono: chronoVide(),
  source: 'aucune', connexion: 'arrete', message: '', horlogeMs: 0, toit: null, config: null, versionToit: null, tags: {}, activites: {}, pas: {}, trajet: [],
  tagChoisi: null, vitesseSim: 10, evenements: [], reprise: null,
});

/* ---------- reprise après coupure ---------- */
/** Sortie en cours, enregistrée toutes les 10 s pendant une vraie sortie : relevés, directions, trajet, station. */
type SortieSauvee = {
  t: number; tags: Omit<TagEtat, 'fusion'>[]; trajet: PointTrajet[]; tagChoisi: number | null; station: Station; evenements: string[];
  toit: boolean; portatif: boolean;
};
/** Durée pendant laquelle une sortie interrompue est reprise (Paramètres → Sortie, 12 h par défaut). */
const dureeReprise = () => (persistance?.lire<{ repriseH?: number }>('parametres')?.repriseH ?? 12) * 3600e3;
const enSortie = (e: Etat) => e.source === 'toit' || e.portatif.source === 'ble' || !!e.station;
let sortiePrevue: ReturnType<typeof setTimeout> | null = null;
function planifierSortie() {
  if (sortiePrevue || !persistance || !enSortie(etat)) return;
  sortiePrevue = setTimeout(() => {
    sortiePrevue = null;
    const e = etat;
    if (!persistance || !enSortie(e)) return;
    const s: SortieSauvee = {
      t: Date.now(), tags: Object.values(e.tags).map(({ fusion: _f, ...t }) => t), trajet: e.trajet, tagChoisi: e.tagChoisi, station: e.station,
      evenements: e.evenements.slice(0, 20), toit: e.source === 'toit', portatif: e.portatif.source === 'ble',
    };
    persistance.ecrire('sortie', s);
  }, 10000);
}
function sortieRecente(): SortieSauvee | null {
  const s = persistance?.lire<SortieSauvee>('sortie');
  return s && Array.isArray(s.tags) && Date.now() - s.t < dureeReprise() ? s : null;
}
/** Tags d'une sortie enregistrée, avec leur fusion recalculée (le chrono doit être chargé avant). */
function tagsDe(s: SortieSauvee): Record<number, TagEtat> {
  const r: Record<number, TagEtat> = {};
  for (const t of s.tags) { const nt: TagEtat = { ...tagVide(t.id), ...t, fusion: null }; nt.fusion = fus(nt); r[t.id] = nt; }
  return r;
}
/** Termine la sortie : relevés, trajet et directions effacés (les appâts du chrono restent, ils se suppriment à part). */
export function terminerSortie() {
  persistance?.ecrire('sortie', null);
  maj((e) => ({ ...e, tags: {}, trajet: [], tagChoisi: null, reprise: null, evenements: ['Sortie terminée', ...e.evenements].slice(0, 50) }));
}

let etat: Etat = initial();
/** État de travail du chrono (modifié en place par calc/appat), publié en copie dans etat.chrono. */
let chrono: Chrono = chronoVide();
const copieChrono = (): Chrono => ({ ...chrono, reglages: { ...chrono.reglages }, appats: chrono.appats.map((a) => ({ ...a, trajets: [...a.trajets] })) });
/** Estimations venues d'ailleurs, par tag : nid estimé en marchant (portatif), nid du drone en 3D (vols). */
const externes = new Map<number, Record<string, PointPortatif>>();
/** Fusion d'un tag avec toutes ses sources, appâts compris : UNE seule estimation du nid. */
/** Tag tombé (ou frelon mort hors du nid) depuis : les relèvements pris depuis visent le tag, pas le nid. */
const exclusDepuis = new Map<number, number>();
function sourcesDe(t: TagEtat): Sources {
  const ap = sourcesFusion(chrono, t.id);
  const x = exclusDepuis.get(t.id);
  if (x !== undefined) t = { ...t, lignes: t.lignes.filter((l) => l.t < x), oeil: t.oeil.filter((o) => !o.t || o.t < x) };
  return { lignes: t.lignes, oeil: t.oeil, portatif: [...t.portatif, ...Object.values(externes.get(t.id) ?? {})], anneaux: ap.anneaux, capsAppat: ap.lignes };
}
const fus = (t: TagEtat): Fusion => fusionner(sourcesDe(t));
/** Tags qui rentrent au même nid (mesures mises en commun) et nids distincts : calc/groupes.ts. Recalculé seulement
 *  quand les tags ou le chrono changent. */
let dernierGroupes: { fusions: (Fusion | null)[]; chrono: Chrono; r: Regroupement } | null = null;
export function groupesTags(e: Etat): Regroupement {
  // l'objet « tags » change à chaque trame reçue ; les estimations, elles, seulement quand une mesure s'ajoute
  const l = Object.values(e.tags).filter((t) => t.fusion?.ok), fusions = l.map((t) => t.fusion);
  const d = dernierGroupes;
  if (d && d.chrono === e.chrono && d.fusions.length === fusions.length && d.fusions.every((f, i) => f === fusions[i])) return d.r;
  const r = l.length < 2 ? { groupes: [], distincts: [] } : regrouper(l.map((t) => ({ id: t.id, sources: sourcesDe(t) })));
  dernierGroupes = { fusions, chrono: e.chrono, r };
  return r;
}
/** Ajoute (ou retire, p = null) une estimation externe et recalcule la fusion du tag s'il est connu. */
function noterExterne(n: Etat, tag: number, cle: string, p: PointPortatif | null) {
  const r = { ...(externes.get(tag) ?? {}) };
  const avant = r[cle];
  if (p) r[cle] = p; else delete r[cle];
  if (avant && p && avant.lat === p.lat && avant.lon === p.lon && avant.errM === p.errM) return;
  if (!avant && !p) return;
  externes.set(tag, r);
  const t = n.tags[tag] ?? (p ? tagVide(tag) : null);
  if (t) n.tags = { ...n.tags, [tag]: { ...t, fusion: fus(t) } };
}
/** Après un changement du chrono : recalcule les tags concernés et publie. */
let sauvegardePrevue: ReturnType<typeof setTimeout> | null = null;
/** Sauvegarde des appâts réels (pas en simulation), 2 s après le dernier changement. */
function sauverChrono() {
  if (etat.source === 'simulation' || !persistance) return;
  if (sauvegardePrevue) clearTimeout(sauvegardePrevue);
  sauvegardePrevue = setTimeout(() => {
    const p = persistance; if (!p) return;
    p.ecrire('chrono', { reglages: chrono.reglages, prochainId: chrono.prochainId,
      appats: chrono.appats.map((a) => ({ ...a, etat: a.etat === 2 ? 2 : 1, hist: [] })) });
  }, 2000);
}
type Persistance = { lire: <T>(cle: string) => T | null; ecrire: (cle: string, v: unknown) => void };
let persistance: Persistance | null = null;
/** Branche la sauvegarde (appelé au démarrage de l'appli) et recharge les appâts de la dernière session. */
export function brancherPersistance(p: Persistance) {
  persistance = p;
  const r = p.lire<ResultatEtalonnage>('etalonnage');
  const auto = p.lire<number>('arretAuto');
  const al = p.lire<ReglagesAlertes>('alertes');
  const act = p.lire<Record<number, Activite>>('activites');
  if (act && typeof act === 'object') maj((e) => ({ ...e, activites: { ...act, ...e.activites } }));
  maj((e) => ({ ...e, etalonnage: r ? { ...e.etalonnage, resultat: r } : e.etalonnage, arretAutoMin: auto ?? e.arretAutoMin, alertes: al ? { ...alertesDefaut(), ...al } : e.alertes }));
  const c = p.lire<Chrono>('chrono');
  if (c && Array.isArray(c.appats)) {
    chrono = { ...chronoVide(), ...c, message: '' };
    maj((e) => publierChrono(e, chrono.appats.map((a) => a.tag)));
  }
  // sortie interrompue (appli fermée, téléphone redémarré) : on reprend relevés, trajet et station
  const so = sortieRecente();
  if (so && etat.source !== 'simulation') {
    maj((e) => ({ ...e, tags: tagsDe(so), trajet: so.trajet ?? [], tagChoisi: so.tagChoisi, station: so.station ?? e.station,
      evenements: [`Sortie reprise (enregistrée à ${new Date(so.t).toLocaleTimeString('fr-FR', { hour: '2-digit', minute: '2-digit' })})`, ...(so.evenements ?? [])].slice(0, 50),
      reprise: { t: so.t, toit: so.toit, portatif: so.portatif, nTags: so.tags.length } }));
  }
}
/** Chrono des tags (firmware 5) et niveaux récents : mémoire de travail, pas dans l'état affiché ni sur le disque. */
const chronosTags = new Map<number, ChronoTag>();
const niveauxTags = new Map<number, Niveaux>();
/** Frelon posé ou en vol d'après la stabilité du signal (calc/stabilite.ts) ; null : on ne sait pas. */
export const mouvementTag = (tag: number) => mouvement(niveauxTags.get(tag), maintenant());
function noterChronoTag(tag: number, prec: number | undefined, cours: number | undefined, octet: number | undefined, tMs: number) {
  if (!cours) return;                                           // tag plus ancien, ou pas entendu par l'antenne centrale
  chronosTags.set(tag, { precS: dureeTag(prec ?? 0), coursS: dureeTag(cours), nid: !!((octet ?? 0) & 0x80), tMs });
  // le dernier aller-retour à l'appât attend peut-être ce renseignement (le tag vient de revenir)
  const a = appatActif(chrono, tag), t = a?.trajets[a.trajets.length - 1];
  if (!a || !t || t.auNidS != null) return;
  const s = sejourDuTag(chronosTags.get(tag), t.finMs - t.dureeS * 1000, t.finMs);
  if (!s || t.dureeS - s.auNidS < 10) return;
  t.auNidS = s.auNidS; t.allerS = s.allerS; t.retourS = s.retourS;
  chrono.message = messageRetour(chrono, a);
  chronoComplete = true;
}
let chronoComplete = false;
function publierChrono(e: Etat, tags: number[]): Etat {
  // séjour au nid mesuré par le tag pendant le dernier trajet (bit « dans le noir ») : temps de vol réel
  for (const id of new Set(tags)) {
    const a = appatActif(chrono, id), t = a?.trajets[a.trajets.length - 1];
    if (a && t && t.auNidS === undefined) {
      t.auNidS = sejourAuNid(e.activites[id], t.finMs - t.dureeS * 1000, t.finMs);
      if (t.auNidS !== null) chrono.message = messageRetour(chrono, a);
    }
  }
  sauverChrono();
  const n = { ...e, chrono: copieChrono(), tags: { ...e.tags } };
  for (const id of new Set(tags)) { const t = n.tags[id] ?? tagVide(id); n.tags[id] = { ...t, fusion: fus(t) }; }
  return n;
}
const abonnes = new Set<() => void>();
let notifPrevue = false;

function publier() {
  planifierSortie();
  // regroupe les rafales de lignes (la simulation en accéléré en envoie beaucoup d'un coup)
  if (notifPrevue) return;
  notifPrevue = true;
  setTimeout(() => { notifPrevue = false; abonnes.forEach((f) => f()); }, 100); // 10 rafraîchissements par seconde au plus : assez pour l'œil
}
function maj(f: (e: Etat) => Etat) { etat = f(etat); publier(); }

export const store = {
  get: () => etat,
  abonner: (f: () => void) => { abonnes.add(f); return () => abonnes.delete(f); },
  set: (p: Partial<Etat>) => maj((e) => ({ ...e, ...p })),
  remettreAZero: (garder: Partial<Etat> = {}) => maj((e) => {
    // en simulation : chrono vierge ; sur le vrai toit : on reprend les appâts sauvegardés (une sortie peut durer des heures)
    const sauve = garder.source !== 'simulation' ? persistance?.lire<Chrono>('chrono') : null;
    chrono = sauve && Array.isArray(sauve.appats) ? { ...chronoVide(), ...sauve, message: '' } : { ...chronoVide(), reglages: chrono.reglages };
    // vrai toit : la sortie en cours (relevés, trajet) continue, même après une coupure
    const so = garder.source === 'toit' ? sortieRecente() : null;
    const suite: Partial<Etat> = so ? { tags: e.source === 'toit' || e.reprise ? e.tags : tagsDe(so), trajet: e.source === 'toit' || e.reprise ? e.trajet : so.trajet, tagChoisi: e.tagChoisi ?? so.tagChoisi, reprise: e.reprise } : {};
    return { ...initial(), ...suite, station: e.station, telephone: e.telephone, boussole: e.boussole, alertes: e.alertes, nids: e.nids, fichesTags: e.fichesTags, ruchers: e.ruchers, pieges: e.pieges, etalonnage: { ...etalonnageInitial(), resultat: e.etalonnage.resultat }, arretAutoMin: e.arretAutoMin, chrono: copieChrono(), portatif: e.portatif,
      activites: (garder.source === 'simulation') === (e.source === 'simulation') ? e.activites : {}, pas: e.pas, vitesseSim: e.vitesseSim, tagChoisi: e.tagChoisi, ...garder }; }),
  portatif: (p: Partial<PortatifEtat>) => maj((e) => ({ ...e, portatif: { ...e.portatif, ...p } })),
  portatifAZero: (p: Partial<PortatifEtat> = {}) => maj((e) => ({ ...e, portatif: { ...portatifInitial(), ...p } })),
  /** Estimation externe d'un tag (« drone » : nid en 3D du dernier vol) ; null pour la retirer. */
  estimationExterne: (tag: number, cle: string, p: PointPortatif | null) => maj((e) => { const n = { ...e }; noterExterne(n, tag, cle, p); return n; }),
  effacerPas: (tag: number) => maj((e) => { const p = { ...e.pas }; delete p[tag]; return { ...e, pas: p }; }),
  choisirTag: (id: number | null) => maj((e) => ({ ...e, tagChoisi: id })),
  /** Tag tombé : relèvements pris depuis `depuisMs` mis de côté (null : le tag bouge de nouveau, tout reprend). */
  exclureReleves: (tag: number, depuisMs: number | null) => maj((e) => {
    if ((exclusDepuis.get(tag) ?? null) === depuisMs) return e;
    if (depuisMs === null) exclusDepuis.delete(tag); else exclusDepuis.set(tag, depuisMs);
    const t = e.tags[tag];
    if (!t) return e;
    const nt = { ...t }; nt.fusion = fus(nt);
    return { ...e, tags: { ...e.tags, [tag]: nt }, evenements: [depuisMs === null ? `Tag ${tag} : il bouge de nouveau, tous ses relèvements comptent` : `Tag ${tag} tombé : relèvements pris depuis ${new Date(depuisMs).toLocaleTimeString('fr-FR', { hour: '2-digit', minute: '2-digit' })} mis de côté`, ...e.evenements].slice(0, 50) };
  }),
  relevesExclus: (tag: number) => exclusDepuis.get(tag) ?? null,
  evenement: (txt: string) => maj((e) => ({ ...e, evenements: [txt, ...e.evenements].slice(0, 50) })),
};

function egalSuperficiel(a: unknown, b: unknown): boolean {
  if (Object.is(a, b)) return true;
  if (typeof a !== 'object' || typeof b !== 'object' || !a || !b || Array.isArray(a) !== Array.isArray(b)) return false;
  const ka = Object.keys(a), kb = Object.keys(b);
  return ka.length === kb.length && ka.every((k) => Object.is((a as any)[k], (b as any)[k]));
}

/** Lit une partie de l'état ; le composant ne se redessine que si cette partie change (comparaison superficielle). */
export function useEtat<T>(sel: (e: Etat) => T): T {
  const cache = useRef<{ v: T } | null>(null);
  const lire = () => {
    const v = sel(etat);
    if (cache.current && egalSuperficiel(cache.current.v, v)) return cache.current.v;
    cache.current = { v };
    return v;
  };
  return useSyncExternalStore(store.abonner, lire, lire);
}

/** Activités gardées d'une session à l'autre (contrôle d'un traitement le lendemain), au plus une écriture par minute. */
let activitesPrevu = false;
function sauverActivites() {
  if (activitesPrevu || !persistance) return;
  activitesPrevu = true;
  setTimeout(() => { activitesPrevu = false; persistance?.ecrire('activites', etat.activites); }, 60000);
}
/** Octet d'état d'un tag (toit ou portatif) → activité au nid / en chasse. */
function noterActivite(n: Etat, tag: number, octet: number | undefined, t: number) {
  const d = decoderEtat(octet);
  if (!d) return;
  const avant = n.activites[tag], apres = noterEtat(avant, d, t);
  if (apres !== avant) { n.activites = { ...n.activites, [tag]: apres }; if (n.source !== 'simulation' && n.portatif.source !== 'simulation') sauverActivites(); }
}

function tagVide(id: number): TagEtat {
  return { id, r: [-128, -128, -128, -128, -128], rel: -1, abs: -1, q: 0, pile: -1, dernierMs: 0, nReleves: 0, lignes: [], oeil: [], portatif: [], fusion: null };
}

const MAX_TRAJET = 4000;

/** Une ligne du toit (texte brut), horodatée par la source. */
/** Enregistrement d'essai : reçoit toutes les lignes brutes (services/essais). */
let espion: ((src: 'T' | 'P', ligne: string) => void) | null = null;
export const espionnerLignes = (f: typeof espion) => { espion = f; };
/** Autres abonnés aux lignes brutes (ordres aux tags…) ; renvoie la fonction de désabonnement. */
const ecouteurs = new Set<(src: 'T' | 'P', ligne: string) => void>();
export const ecouterLignes = (f: (src: 'T' | 'P', ligne: string) => void) => { ecouteurs.add(f); return () => { ecouteurs.delete(f); }; };
export function recevoirLigneToit(texte: string, tMs: number) {
  espion?.('T', texte);
  ecouteurs.forEach((f) => f('T', texte));
  // boîte noire (1.4.0) : relevé enregistré par le toit pendant une coupure, rejoué à son heure
  let rejoue = false;
  if (texte.startsWith('b,')) {
    rejoue = true; texte = texte.slice(2);
    const u = Number(texte.split(',')[1]);
    if (u > 1.6e9 && u * 1000 <= Date.now() + 60000) tMs = u * 1000;
  }
  const l = parseToit(texte);
  if (!l) return;
  maj((e) => {
    const n: Etat = { ...e, horlogeMs: tMs };
    switch (l.kind) {
      case 'S': {
        n.toit = l;
        if (e.source !== 'simulation' && l.calN !== e.etalonnage.n) n.etalonnage = { ...e.etalonnage, n: l.calN, enCours: l.calN >= 0 };
        if (l.lat !== 0) {
          const der = e.trajet[e.trajet.length - 1];
          if (!der || Math.abs(der.lat - l.lat) > 2e-5 || Math.abs(der.lon - l.lon) > 2e-5)
            n.trajet = [...e.trajet.slice(-MAX_TRAJET + 1), { lat: l.lat, lon: l.lon }];
        }
        break;
      }
      case 'R': {
        const t = e.tags[l.tag] ?? tagVide(l.tag);
        const lignes = ajouterReleve(t.lignes, l.lat, l.lon, l.abs, qSelonEtat(l.q, l.etat, noirMaisFroid(e.activites[l.tag], decoderEtat(l.etat))), tMs);
        const nt: TagEtat = rejoue && t.dernierMs > tMs
          ? { ...t, nReleves: t.nReleves + 1, lignes } // relevé rejoué plus ancien : il complète les relèvements, sans changer l'état « en direct »
          : { ...t, r: l.r, rel: l.rel, abs: l.abs, q: l.q, pile: l.pile, dernierMs: tMs, nReleves: t.nReleves + 1, lignes };
        if (lignes !== t.lignes) nt.fusion = fus(nt);
        n.tags = { ...e.tags, [l.tag]: nt };
        if (rejoue) { if (n.tagChoisi === null) n.tagChoisi = l.tag; break; } // pas de chrono sur des relevés anciens
        noterActivite(n, l.tag, l.etat, tMs);
        noterChronoTag(l.tag, l.prec, l.cours, l.etat, tMs);       // même horloge que le chrono de l'appât (tMs)
        if (chronoComplete) { chronoComplete = false; sauverChrono(); n.chrono = copieChrono(); }
        niveauxTags.set(l.tag, noterNiveau(niveauxTags.get(l.tag), tMs, Math.max(...l.r), l.vitesse < 1.5));
        if (n.tagChoisi === null) n.tagChoisi = l.tag;
        const toitPos = n.toit && n.toit.lat ? { lat: n.toit.lat, lon: n.toit.lon } : null;
        const avantMsg = chrono.message;
        // station fixe : chaque nouveau tag entendu a son « appât » à la station (départs chronométrés et cap de départ)
        if (n.station) {
          const a = appatActif(chrono, l.tag);
          if (!a || a.lat !== n.station.lat || a.lon !== n.station.lon) lacher(chrono, l.tag, n.station.lat, n.station.lon, 'voiture', tMs);
        }
        const tictac = tic(chrono, tMs);
        // à l'arrêt, le toit n'a pas de cap GPS : en station, face avant au nord, la direction relative est la direction absolue
        const absEff = n.station && l.abs < 0 && l.rel >= 0 ? l.rel : l.abs;
        const posEff = n.station ? toitPos ?? { lat: n.station.lat, lon: n.station.lon } : toitPos;
        if (trameToit(chrono, l.tag, Math.max(...l.r), absEff, l.q, posEff, tMs) || tictac) {
          const p = publierChrono(n, [l.tag]);
          if (chrono.message !== avantMsg) p.evenements = [chrono.message, ...n.evenements].slice(0, 50);
          return p;
        }
        if (chrono.appats.some((a) => a.tag === l.tag)) n.chrono = copieChrono(); // état « à l'appât » / niveau max
        break;
      }
      case 'C': n.config = l; break;
      case 'V': n.versionToit = { fw: l.fw, proto: l.proto, voies: l.voies, recuMs: Date.now(), ...(l.rst !== undefined ? { rst: l.rst, upS: l.upS, rstVoies: l.rstVoies } : {}) }; break;
      case 'E': {
        // une voie a redémarré seule (le chef l'a vu) : le signaler, surtout si c'est un blocage ou une tension basse
        const qui = l.qui === 'voie' ? `voie ${l.n + 1} du toit` : 'chef du toit';
        const txt = `Redémarrage de la ${qui} : ${causeRedemarrage(l.rst)}`;
        journaliser('toit', causeAnormale(l.rst) ? 'erreur' : 'etat', txt);
        n.evenements = [txt, ...e.evenements].slice(0, 50);
        break;
      }
      case 'N': {
        const t = e.tags[l.tag] ?? tagVide(l.tag);
        const deja = t.portatif[0];
        if (deja && deja.lat === l.lat && deja.lon === l.lon && deja.errM === l.errM) break;
        const nt = { ...t, portatif: [{ lat: l.lat, lon: l.lon, errM: l.errM }] }; // le portatif renvoie toujours son meilleur nid : on remplace
        nt.fusion = fus(nt);
        n.tags = { ...e.tags, [l.tag]: nt };
        n.evenements = [`Nid du portatif reçu pour le tag ${l.tag}`, ...e.evenements].slice(0, 50);
        break;
      }
      case 'K': {
        if (l.type === 'TAG') break; // ordres aux tags : services/ordres
        const et = { ...e.etalonnage, dernierK: { ...l, recuMs: Date.now() } };
        if (l.type === 'ERR') n.evenements = [`Toit : ${l.message}`, ...e.evenements].slice(0, 50);
        if (l.type === 'ROT') n.evenements = [`Toit : orientation corrigée de ${l.deg > 0 ? '+' : ''}${l.deg}°`, ...e.evenements].slice(0, 50);
        if (l.type === 'POS') et.posOk = true;
        if (l.type === 'GO') { et.enCours = true; et.n = 0; }
        if (l.type === 'ERR' && et.enCours && /trames/.test(l.message)) et.enCours = false; // calfin refusé : l'étalonnage est arrêté
        if (l.type === 'RESULTAT') {
          et.resultat = { fwd: l.fwd, beam: l.beam, gains: l.gains, errDeg: l.errDiag ?? l.errDeg, n: l.n, date: Date.now(), diagramme: l.errDiag !== undefined, errModele: l.errDeg };
          et.enCours = false; et.n = -1;
          n.config = { kind: 'C', fwd: l.fwd, beam: l.beam, gains: l.gains, vmin: e.config?.vmin ?? 4 };
          if (e.source !== 'simulation') persistance?.ecrire('etalonnage', et.resultat);
          n.evenements = [l.errDiag !== undefined ? `Étalonnage terminé : diagramme mesuré gardé, erreur ${Math.round(l.errDiag)}° (modèle ${Math.round(l.errDeg)}°)` : `Étalonnage terminé : erreur moyenne ${Math.round(l.errDeg)}°`, ...e.evenements].slice(0, 50);
        }
        n.etalonnage = et;
        break;
      }
    }
    return n;
  });
}

/** Direction de vol notée à l'œil (écran « Cap à l'œil », ou événement VIS de la simulation). */
export function ajouterDirectionOeil(tag: number, d: DirectionOeil) {
  maj((e) => {
    const t = e.tags[tag] ?? tagVide(tag);
    const nt = { ...t, oeil: [...t.oeil, d] };
    nt.fusion = fus(nt);
    return { ...e, tags: { ...e.tags, [tag]: nt }, evenements: [`Direction à l'œil ajoutée au tag ${tag}`, ...e.evenements].slice(0, 50) };
  });
}

/** Âge en secondes de la dernière réception d'un tag, selon l'horloge de la source. */
/** Horloge de la source : temps de la sortie rejouée en simulation, heure réelle sinon (l'âge continue d'augmenter si le toit se tait). */
export const horloge = (e: Etat) => (e.source === 'simulation' ? e.horlogeMs : Date.now());
/** Âge en secondes de la dernière réception d'un tag par le toit. */
export const ageS = (e: Etat, t: TagEtat) => Math.max(0, (horloge(e) - t.dernierMs) / 1000);
/** Âge en secondes du dernier signal du tag suivi par le portatif (âge annoncé + temps depuis la dernière ligne reçue). */
export const agePortatif = (e: Etat) => (e.portatif.st ? e.portatif.st.age + Math.max(0, (Date.now() - e.portatif.recuMs) / 1000) : 1e9);

/** Une ligne JSON du portatif. Son nid est versé dans la fusion du tag qu'il suit (comme le relais N du toit). */
export function recevoirLignePortatif(texte: string) {
  espion?.('P', texte);
  ecouteurs.forEach((f) => f('P', texte));
  const l = parsePortatif(texte);
  if (!l) return;
  maj((e) => {
    const p = { ...e.portatif, recuMs: Date.now() };
    const n: Etat = { ...e, portatif: p };
    switch (l.type) {
      case 'st':
        p.st = l;
        if (l.tag >= 0 && l.age < 5) { noterActivite(n, l.tag, l.etat, Date.now()); noterChronoTag(l.tag, l.prec, l.cours, l.etat, Date.now() - Math.round(l.age * 1000)); if (chronoComplete) { chronoComplete = false; sauverChrono(); n.chrono = copieChrono(); } }
        if (l.tag >= 0 && l.age < 2 && l.fix) {
          const av = e.pas[l.tag], ap = ajouterPas(av, { lat: l.lat, lon: l.lon, rssi: l.rssi, t: Date.now() });
          if (ap !== av) n.pas = { ...e.pas, [l.tag]: ap };
        }
        p.historique = l.tag >= 0 && l.age < 5 ? [...p.historique.slice(-119), l.rssi] : [...p.historique.slice(-119), NaN];
        // chrono automatique d'un appât lâché à la main, suivi par le portatif resté à côté
        if (chrono.appats.some((a) => a.source === 'main')) {
          presencePortatif(chrono, l.fix ? { lat: l.lat, lon: l.lon } : null, Date.now());
          if (l.tag >= 0 && l.age < 2 && tramePortatif(chrono, l.tag, l.rssi, Date.now())) {
            const q = publierChrono(n, [l.tag]);
            if (chrono.message) q.evenements = [chrono.message, ...n.evenements].slice(0, 50);
            return q;
          }
        }
        break;
      case 'sw': p.sw = l; break;
      case 'tour': {
        // tour sur soi-même (portatif 1.4.0) : relèvement versé dans l'estimation comme une direction à l'œil
        const sig = sigmaTour(l.ctr);
        p.tour = { ...l, sig, recuMs: Date.now() };
        if (l.tag < 0 || !l.fix || sig === null) {
          n.evenements = [`Tour sur soi-même : ${l.tag < 0 ? 'aucun tag suivi' : !l.fix ? 'pas de position GPS' : `direction peu nette (${Math.round(l.ctr)} dB), non retenue`}`, ...e.evenements].slice(0, 50);
          break;
        }
        const t = e.tags[l.tag] ?? tagVide(l.tag), tm = l.utc > 1e9 ? l.utc * 1000 : Date.now();
        if (t.oeil.some((o) => o.src === 'tour' && o.t === tm)) break; // déjà reçu (renvoi à la reconnexion)
        const nt = { ...t, oeil: [...t.oeil, { lat: l.lat, lon: l.lon, deg: Math.round(l.brg), t: tm, src: 'tour' as const, sig, ctr: l.ctr }] };
        nt.fusion = fus(nt);
        n.tags = { ...e.tags, [l.tag]: nt };
        n.evenements = [`Tour sur soi-même : ${Math.round(l.brg)}° (± ${sig}°) ajouté au tag ${l.tag}`, ...e.evenements].slice(0, 50);
        break;
      }
      case 'est':
        p.est = l;
        noterExterne(n, l.tag, 'marche', l.ok ? { lat: l.lat, lon: l.lon, errM: Math.max(10, l.err), src: 'marche' } : null);
        break;
      case 'etal': p.etal = l; n.evenements = [l.p1m ? `Tag ${l.id} étalonné : ${l.p1m} dBm à 1 m` : `Étalonnage du tag ${l.id} raté (${l.n} trames)`, ...e.evenements].slice(0, 50); break;
      case 'pas': {
        // point enregistré par le portatif hors connexion : remis dans la carte du signal à pied
        const av = n.pas[l.tag], ap = ajouterPas(av, { lat: l.lat, lon: l.lon, rssi: l.rssi, t: l.utc * 1000 });
        if (ap !== av) n.pas = { ...n.pas, [l.tag]: ap };
        p.pasRecus = (p.pasRecus ?? 0) + 1;
        break;
      }
      case 'ver': p.version = { fw: l.fw, proto: l.proto, recuMs: Date.now(), ...(l.rst !== undefined ? { rst: l.rst, upS: l.up } : {}) }; break;
      case 'tag':
        p.autres = { ...p.autres, [l.id]: l };
        if (l.age < 5) noterActivite(n, l.id, l.etat, Date.now() - l.age * 1000);
        if (l.age < 2 && tramePortatif(chrono, l.id, l.rssi, Date.now())) {
          const q = publierChrono(n, [l.id]);
          if (chrono.message) q.evenements = [chrono.message, ...n.evenements].slice(0, 50);
          return q;
        }
        break;
      case 'nest': {
        const id = p.st?.tag ?? -1;
        if (id < 0) break;
        const t = e.tags[id] ?? tagVide(id);
        const deja = t.portatif[0];
        if (deja && Math.abs(deja.lat - l.lat) < 1e-6 && Math.abs(deja.lon - l.lon) < 1e-6 && deja.errM === l.err) break;
        const nt = { ...t, portatif: [{ lat: l.lat, lon: l.lon, errM: l.err }] };
        nt.fusion = fus(nt);
        n.tags = { ...e.tags, [id]: nt };
        n.evenements = [`Nid du portatif mis à jour pour le tag ${id}`, ...e.evenements].slice(0, 50);
        break;
      }
    }
    return n;
  });
}

/* ---------- chrono à l'appât ---------- */
/** Horloge de la source : temps de la sortie en simulation, heure réelle sinon. */
export const maintenant = () => (etat.source === 'simulation' ? etat.horlogeMs : Date.now());

/** « Lâcher ici » pour un tag, à la position donnée (voiture si connue, sinon portatif). */
export function chronoLacher(tag: number, lat: number, lon: number, source: 'voiture' | 'main') {
  maj((e) => {
    const a = lacher(chrono, tag, lat, lon, source, maintenant());
    if (!a) return e;
    const n = publierChrono(e, [tag]);
    n.evenements = [`Appât ${a.id} ouvert pour le tag ${tag}`, ...e.evenements].slice(0, 50);
    return n;
  });
}
/** tMs : heure du passage quand elle est connue (chrono par la caméra : dernière image où le frelon a été vu). */
export function chronoManuel(tag: number, quoi: 'parti' | 'revenu', cap: number | null, tMs?: number) {
  maj((e) => {
    const avant = chrono.message;
    manuel(chrono, tag, quoi, tMs ?? maintenant(), cap);
    const n = publierChrono(e, [tag]);
    if (chrono.message !== avant) n.evenements = [chrono.message, ...e.evenements].slice(0, 50);
    return n;
  });
}
export function chronoReglages(r: Partial<Reglages>) {
  maj((e) => { Object.assign(chrono.reglages, r); return publierChrono(e, chrono.appats.map((a) => a.tag)); });
}
export function chronoSupprimer(id: number) {
  maj((e) => { const a = chrono.appats.find((x) => x.id === id); chrono.appats = chrono.appats.filter((x) => x.id !== id); return publierChrono(e, a ? [a.tag] : []); });
}
/** Tic d'une seconde (connexion réelle : la simulation avance avec ses propres lignes). */
export function chronoTic() {
  if (!chrono.appats.length) return;
  const t = maintenant();
  if (tic(chrono, t)) maj((e) => publierChrono(e, chrono.appats.map((a) => a.tag)));
}

/** Étalonnage simulé (pas de vraies lignes S pendant le rejeu) : le simulateur publie le compte de trames. */
export function etalonnageSimule(p: Partial<EtalonnageEtat>) { maj((e) => ({ ...e, etalonnage: { ...e.etalonnage, ...p } })); }
export function definirArretAuto(min: number) { maj((e) => ({ ...e, arretAutoMin: min })); persistance?.ecrire('arretAuto', min); }

export function definirAlertes(a: Partial<ReglagesAlertes>) {
  maj((e) => ({ ...e, alertes: { ...e.alertes, ...a } }));
  persistance?.ecrire('alertes', etat.alertes);
}
/** Meilleure position disponible : voiture (toit), portatif, puis téléphone. */
export function meilleurePosition(e: Etat = etat): { lat: number; lon: number; source: 'voiture' | 'portatif' | 'telephone' } | null {
  if (e.toit && e.toit.lat && e.connexion === 'connecte') return { lat: e.toit.lat, lon: e.toit.lon, source: 'voiture' };
  const p = e.portatif.st;
  if (p && p.fix && e.portatif.connexion === 'connecte') return { lat: p.lat, lon: p.lon, source: 'portatif' };
  if (e.telephone && Date.now() - e.telephone.recuMs < 120000) return { lat: e.telephone.lat, lon: e.telephone.lon, source: 'telephone' };
  return null;
}
/** Appât le plus récent d'un tag (copie publiée). */
export const appatActifDe = (tag: number) => { const a = etat.chrono.appats.filter((x) => x.tag === tag); return a.length ? a[a.length - 1] : null; };

export function demarrerStation(st: NonNullable<Station>) { maj((e) => ({ ...e, station: st })); }
export function arreterStation() { maj((e) => ({ ...e, station: null })); }
