/**
 * Méthode du temps d'aller-retour à l'appât : portage de aller.c (écran de la voiture).
 * - « Lâcher ici » ouvre un appât à la position de la voiture (ou du portatif).
 * - Détection automatique par le toit : niveau proche du maximum = à l'appât ; plus de signal fort pendant 20 s = PARTI
 *   (heure du dernier signal fort) ; signal fort à nouveau = REVENU. Distance = v·(T − p)/2 sur le trajet le plus rapide.
 * - Le toit donne aussi le cap de départ (1re minute) et de retour (dernière minute) si la voiture est à moins de 30 m.
 * - Appât lâché à la main : même détection automatique avec le portatif, tant qu'il reste à moins de 30 m de l'appât
 *   (s'il s'éloigne, le suivi est suspendu : un frelon qu'on n'entend plus parce qu'on est parti n'est pas « parti »).
 * - « Parti » / « Revenu » à la main, avec en option le cap pointé avec le portatif.
 * Ce module est pur (pas de React) : l'état est un objet modifié en place, l'appelant publie une copie.
 */
import { estRoundtrip, type ELine, type ERing, type RtRes, RT_P_DEF, RT_V_DEF } from './estim';
import { D2R, KY, capDeg, distM, kxOf } from './geo';

export const MAX_APPATS = 8, MAX_TRAJETS = 12;
const CAP_FENETRE_S = 60, PRES_M = 30, HIST = 128;

type Releve = { t: number; deg: number; q: number };
/** auNidS : séjour au nid mesuré pendant ce trajet par le bit « dans le noir » du tag (calc/activite.ts), s'il l'a été. */
/** allerS, retourS : durées appât → nid et nid → appât quand le chrono du tag (firmware 5) les donne. */
export type Trajet = { dureeS: number; capDep: number | null; capRet: number | null; finMs: number; auNidS?: number | null; allerS?: number; retourS?: number };
export type Appat = {
  id: number; tag: number; lat: number; lon: number; source: 'voiture' | 'main'; creeMs: number;
  trajets: Trajet[]; nDep: number; nRet: number; capDeg: number; // cap moyen (départs + retours)
  // suivi en cours (non sauvegardé)
  etat: 0 | 1 | 2; // 0 rien, 1 à l'appât, 2 parti
  maxr: number; dernierFort: number; depart: number; depFait: boolean; depOk: boolean; depCap: number; hist: Releve[];
  presMs?: number; // appât « main » : dernière fois que le portatif était à moins de 30 m (non sauvegardé)
};
export type Reglages = { vitesse: number; auNid: number; partiS: number; fortDb: number };
export const reglagesDefaut = (): Reglages => ({ vitesse: RT_V_DEF, auNid: RT_P_DEF, partiS: 20, fortDb: 15 });

export type Chrono = { appats: Appat[]; reglages: Reglages; prochainId: number; message: string };
export const chronoVide = (): Chrono => ({ appats: [], reglages: reglagesDefaut(), prochainId: 1, message: '' });

export const appatActif = (c: Chrono, tag: number) => { for (let i = c.appats.length - 1; i >= 0; i--) if (c.appats[i].tag === tag) return c.appats[i]; return null; };

function ajouterCap(a: Appat, d: number) {
  const n = a.nDep + a.nRet;
  if (!n) { a.capDeg = d; return; }
  const sx = Math.cos(a.capDeg * D2R) * n + Math.cos(d * D2R), sy = Math.sin(a.capDeg * D2R) * n + Math.sin(d * D2R);
  a.capDeg = (Math.atan2(sy, sx) / D2R + 360) % 360;
}

/** Cap moyen des relèvements de ]t0, t1], en écartant ceux à plus de 35° de la moyenne ; au moins 2 relèvements. */
function capRobuste(h: Releve[], t0: number, t1: number): number | null {
  let sx = 0, sy = 0, n = 0;
  for (const r of h) if (r.t > t0 && r.t <= t1) { sx += Math.cos(r.deg * D2R) * r.q; sy += Math.sin(r.deg * D2R) * r.q; n++; }
  if (n < 2) return null;
  for (let pass = 0; pass < 2; pass++) {
    const m = Math.atan2(sy, sx); let ax = 0, ay = 0, k = 0;
    for (const r of h) if (r.t > t0 && r.t <= t1) {
      const a = r.deg * D2R; if (Math.cos(a - m) < 0.819) continue;
      ax += Math.cos(a) * r.q; ay += Math.sin(a) * r.q; k++;
    }
    if (k < 2) break;
    sx = ax; sy = ay;
  }
  return (Math.atan2(sy, sx) / D2R + 360) % 360;
}

/** « Lâcher ici » : ouvre (ou reprend, à moins de 30 m) l'appât de ce tag. */
export function lacher(c: Chrono, tag: number, lat: number, lon: number, source: Appat['source'], maintenant: number): Appat | null {
  if (lat === 0 && lon === 0) return null;
  let a = c.appats.find((x) => x.tag === tag && distM(lat, lon, x.lat, x.lon) < 30) ?? null;
  if (!a) {
    if (c.appats.length === MAX_APPATS) c.appats.shift();
    a = { id: c.prochainId++, tag, lat, lon, source, creeMs: maintenant, trajets: [], nDep: 0, nRet: 0, capDeg: 0,
      etat: 0, maxr: -128, dernierFort: maintenant, depart: 0, depFait: false, depOk: false, depCap: 0, hist: [] };
  } else c.appats.splice(c.appats.indexOf(a), 1);
  c.appats.push(a); // le plus récent de ce tag en dernier : c'est lui que suivent les boutons
  Object.assign(a, { source, etat: 1, maxr: -128, dernierFort: maintenant, depFait: false, depOk: false, hist: [] });
  return a;
}

/** Distance du nid d'après les trajets d'un appât. Si le tag a été entendu au nid pendant au moins un trajet, le
 *  temps de vol est mesuré (durée − séjour au nid mesuré) au lieu d'être déduit du réglage « temps passé au nid » :
 *  l'incertitude ne garde que la vitesse du frelon (20 %) et ± 8 s sur les passages. */
export function rtAppat(c: Chrono, a: Appat): RtRes & { mesures: number } {
  const base = estRoundtrip(a.trajets.map((t) => t.dureeS), c.reglages.vitesse, c.reglages.auNid);
  const vols = a.trajets.filter((t) => t.auNidS != null && t.dureeS >= 40 && t.dureeS <= 2400 && t.dureeS - t.auNidS >= 10).map((t) => t.dureeS - (t.auNidS as number)).sort((x, y) => x - y);
  const m = vols.length;
  if (!m) return { ...base, mesures: 0 };
  let k = 0;
  if (m >= 3) { for (k = 0; k < m - 1; k++) if (vols[k + 1] <= vols[k] * 1.3) break; if (k >= m - 1) k = 0; } // le plus court confirmé
  const r = (c.reglages.vitesse * vols[k]) / 2, sv = 0.2 * r, sp = (c.reglages.vitesse * 8) / 2;
  const sig = Math.sqrt(sv * sv + sp * sp) * (m === 1 ? 1.5 : m >= 3 ? 0.85 : 1);
  return { ok: true, r, sig, nUsed: m, tMin: base.tMin, mesures: m };
}
/** Message après un retour à l'appât. */
export function messageRetour(c: Chrono, a: Appat): string {
  const t = a.trajets[a.trajets.length - 1]; if (!t) return '';
  const rt = rtAppat(c, a), s = t.dureeS;
  return `Tag ${a.tag} revenu : ${Math.floor(s / 60)} min ${String(s % 60).padStart(2, '0')} s` + (t.auNidS != null ? ` dont ${t.auNidS} s au nid (mesuré)` : '') + (t.allerS !== undefined && t.retourS !== undefined ? `, aller ${t.allerS} s, retour ${t.retourS} s` : '') +
    ` → nid à ~${Math.round(rt.r)} m (± ${Math.round(rt.sig)})` + (rt.tMin < 90 ? ' : NID TOUT PROCHE' : '');
}

function ajouterTrajet(c: Chrono, a: Appat, maintenant: number, capMain: number | null = null) {
  const s = Math.round((maintenant - a.depart) / 1000);
  if (s >= 40 && s <= 2400) {
    let capDep: number | null = null, capRet: number | null = null;
    if (!a.depFait) { const d = capRobuste(a.hist, a.depart, a.depart + CAP_FENETRE_S * 1000); a.depOk = d !== null; if (d !== null) a.depCap = d; a.depFait = true; }
    if (a.depOk) { capDep = a.depCap; ajouterCap(a, a.depCap); a.nDep++; }
    const de = Math.max(maintenant - CAP_FENETRE_S * 1000, a.depart + CAP_FENETRE_S * 1000);
    const r = capMain ?? capRobuste(a.hist, de, maintenant);
    if (r !== null) { capRet = r; ajouterCap(a, r); a.nRet++; }
    if (a.trajets.length === MAX_TRAJETS) a.trajets.shift();
    a.trajets.push({ dureeS: s, capDep, capRet, finMs: maintenant });
    c.message = messageRetour(c, a);
  }
  Object.assign(a, { etat: 1, dernierFort: maintenant, depFait: false, depOk: false, hist: [] });
}

/** Trame d'un tag reçue par le toit (niveau max des voies, direction absolue, qualité). Renvoie vrai si un trajet a été ajouté. */
export function trameToit(c: Chrono, tag: number, best: number, absDeg: number, q: number, toit: { lat: number; lon: number } | null, maintenant: number): boolean {
  const a = appatActif(c, tag);
  if (!a || !a.etat || best <= -128) return false;
  if (absDeg >= 0 && q >= 40 && toit && toit.lat && distM(toit.lat, toit.lon, a.lat, a.lon) < PRES_M) {
    if (a.hist.length === HIST) a.hist.shift();
    a.hist.push({ t: maintenant, deg: absDeg, q });
  }
  if (a.source !== 'voiture') return false; // le toit ne suit que l'appât « voiture » (l'appât « main » : le portatif)
  return suivreNiveau(c, a, best, maintenant);
}
function suivreNiveau(c: Chrono, a: Appat, best: number, maintenant: number): boolean {
  if (a.etat === 1) {
    if (best > a.maxr) a.maxr = best;
    if (best >= a.maxr - c.reglages.fortDb) a.dernierFort = maintenant;
  } else if (a.etat === 2 && best >= a.maxr - c.reglages.fortDb + 3) { ajouterTrajet(c, a, maintenant); return true; }
  return false;
}

/** Position du portatif (à chaque ligne d'état) : note sa présence près des appâts « main ». */
export function presencePortatif(c: Chrono, pos: { lat: number; lon: number } | null, maintenant: number) {
  if (!pos || (pos.lat === 0 && pos.lon === 0)) return;
  for (const a of c.appats) if (a.source === 'main' && distM(pos.lat, pos.lon, a.lat, a.lon) < PRES_M) a.presMs = maintenant;
}
/** Trame d'un tag reçue par le portatif (niveau en dBm) : chrono automatique d'un appât lâché à la main.
 *  Renvoie vrai si un trajet a été ajouté. */
export function tramePortatif(c: Chrono, tag: number, niveau: number, maintenant: number): boolean {
  const a = appatActif(c, tag);
  if (!a || !a.etat || a.source !== 'main' || niveau <= -128) return false;
  if (!a.presMs || maintenant - a.presMs > 5000) return false; // portatif loin de l'appât : on ne conclut rien
  if (a.etat === 2 && a.maxr === 0) return false; // « Parti » noté à la main : seul « Revenu » à la main termine
  return suivreNiveau(c, a, niveau, maintenant);
}

/** Appelé régulièrement (1 fois par seconde au moins) : passage à « parti », cap de départ figé après 1 minute. */
export function tic(c: Chrono, maintenant: number): boolean {
  let change = false;
  for (const a of c.appats) {
    // appât « main » : départ conclu seulement si le portatif est resté près de l'appât
    const present = a.source !== 'main' || (!!a.presMs && maintenant - a.presMs < 5000);
    if (a.etat === 1 && a.source === 'main' && !present) a.dernierFort = Math.max(a.dernierFort, maintenant - c.reglages.partiS * 500);
    if (a.etat === 1 && present && a.maxr > -128 && maintenant - a.dernierFort > c.reglages.partiS * 1000) {
      a.etat = 2; a.depart = a.dernierFort; a.depFait = a.depOk = false;
      a.hist = a.hist.filter((h) => h.t > a.depart); // relevements pris après le dernier signal fort
      change = true;
    }
    if (a.etat === 2 && !a.depFait && maintenant - a.depart > CAP_FENETRE_S * 1000) {
      const d = capRobuste(a.hist, a.depart, a.depart + CAP_FENETRE_S * 1000); a.depOk = d !== null; if (d !== null) a.depCap = d; a.depFait = true;
      change = true;
    }
    if (a.etat === 2 && maintenant - a.depart > 2400 * 1000) { a.etat = 1; a.hist = []; change = true; } // > 40 min : abandonné
  }
  return change;
}

/** Boutons « Parti » / « Revenu » ; cap optionnel (direction pointée avec le portatif, ou à l'œil). */
export function manuel(c: Chrono, tag: number, quoi: 'parti' | 'revenu', maintenant: number, cap: number | null = null) {
  const a = appatActif(c, tag); if (!a) return;
  if (quoi === 'parti') {
    Object.assign(a, { etat: 2, depart: maintenant, depFait: cap !== null, depOk: cap !== null, depCap: cap ?? 0, hist: [], maxr: 0 }); // maxr 0 : seul « Revenu » termine
  } else if (a.etat === 2) ajouterTrajet(c, a, maintenant, cap);
}

/** Résumé d'un appât : distance (anneau) et cap. */
export function resume(c: Chrono, a: Appat) {
  const rt = rtAppat(c, a);
  const nCaps = a.nDep + a.nRet;
  return { rt, cap: nCaps ? a.capDeg : null, nCaps, sigCap: nCaps ? Math.max(5, 15 / Math.sqrt(nCaps)) : null };
}

/** Sources de la fusion pour un tag : anneaux et caps de ses appâts (bait_sources). */
export function sourcesFusion(c: Chrono, tag: number): { anneaux: ERing[]; lignes: ELine[] } {
  const anneaux: ERing[] = [], lignes: ELine[] = [];
  for (const a of c.appats) if (a.tag === tag) {
    const r = resume(c, a);
    if (anneaux.length < 8 && r.rt.ok) anneaux.push({ lat: a.lat, lon: a.lon, r: r.rt.r, sig: r.rt.sig, w: 1 });
    if (r.cap !== null) lignes.push({ lat: a.lat, lon: a.lon, deg: r.cap, sigDeg: r.sigCap!, w: 1 });
  }
  return { anneaux, lignes };
}

/** Méthode des sauts : où poser l'appât suivant (bait_next). Cible = nid estimé s'il existe, sinon l'anneau dans l'axe du cap. */
export function appatSuivant(c: Chrono, tag: number, nid: { lat: number; lon: number } | null):
  { ok: true; lat: number; lon: number; dist: number; cap: number; reste: number } | { ok: false; message: string } {
  const a = appatActif(c, tag);
  if (!a) return { ok: false, message: 'Il faut d\'abord un appât' };
  const r = resume(c, a);
  let cible = nid;
  if (!cible && r.rt.ok && r.cap !== null) {
    const k = kxOf(a.lat);
    cible = { lat: a.lat + (r.rt.r * Math.cos(r.cap * D2R)) / KY, lon: a.lon + (r.rt.r * Math.sin(r.cap * D2R)) / k };
  }
  if (!cible) return { ok: false, message: 'Attendre un aller-retour et un cap (départ, retour ou pointé)' };
  const d = distM(a.lat, a.lon, cible.lat, cible.lon);
  if ((r.rt.ok && r.rt.tMin < 90) || d < 100) return { ok: false, message: 'Nid à moins de ~100 m de l\'appât : finir au portatif' };
  const cc = capDeg(a.lat, a.lon, cible.lat, cible.lon) * D2R, cote = c.appats.indexOf(a) % 2 ? -1 : 1;
  const av = 0.55 * d, lat = 0.2 * d * cote, kx = kxOf(a.lat);
  const ny = av * Math.cos(cc) - lat * Math.sin(cc), nx = av * Math.sin(cc) + lat * Math.cos(cc);
  const p = { lat: a.lat + ny / KY, lon: a.lon + nx / kx };
  return { ok: true, ...p, dist: Math.hypot(nx, ny), cap: capDeg(a.lat, a.lon, p.lat, p.lon), reste: distM(p.lat, p.lon, cible.lat, cible.lon) };
}
