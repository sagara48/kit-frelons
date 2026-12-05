/** « Au nid » ou « en chasse » : le tag (firmware 4, carte V4.1) envoie un octet d'état dans chaque trame.
 *  bit 7 = dans le noir (dans le nid), bits 0-6 = température + 40 °C (0 = inconnue). 0 = tag sans cet octet.
 *  On en déduit les sorties de chasse : passage nid → dehors (départ) puis dehors → nid (retour).
 *  Sans dépendance au téléphone (testé). */

export type EtatTag = { nid: boolean; tempC: number | null };
/** Octet d'état → au nid / température ; null pour un tag ancien (octet absent ou nul). */
export function decoderEtat(b: number | null | undefined): EtatTag | null {
  if (!b || !Number.isFinite(b) || b < 0 || b > 255) return null;
  const t = b & 0x7f;
  return { nid: (b & 0x80) !== 0, tempC: t ? t - 40 : null };
}

export type Sortie = { debut: number; fin: number | null };
/** Relevé espacé (5 min, ou à chaque changement) : sert au contrôle d'un traitement par le tag. */
export type ReleveT = { t: number; c: number | null; nid: boolean };
/** Séjour au nid : première trame dans le noir → départ ; inc = incertitude totale sur sa durée (ms), -1 = inconnue. */
export type Sejour = { debut: number; fin: number | null; inc: number };
export type Activite = { nid: boolean; depuisMs: number; vuMs: number; tempC: number | null; sorties: Sortie[]; releves?: ReleveT[]; sejours?: Sejour[] };
const MAX_SEJOURS = 20;
const MAX_RELEVES = 600; // ~2 jours à 5 min
function ajouterReleveT(l: ReleveT[] | undefined, e: EtatTag, t: number): ReleveT[] | undefined {
  const der = l?.[l.length - 1];
  if (der && der.nid === e.nid && t - der.t < 5 * 60000) return l;
  return [...(l ?? []), { t, c: e.tempC, nid: e.nid }].slice(-MAX_RELEVES);
}
const MAX_SORTIES = 50;
/** Au-delà de ce silence, on ne sait plus ce qu'il s'est passé : la sortie en cours n'est pas comptée. */
const TROU_MS = 20 * 60000;

/** Ajoute une trame (état décodé, heure) ; renvoie la même activité si rien n'a changé d'utile. */
export function noterEtat(a: Activite | null | undefined, e: EtatTag, t: number): Activite {
  if (!a) return { nid: e.nid, depuisMs: t, vuMs: t, tempC: e.tempC, sorties: [], releves: [{ t, c: e.tempC, nid: e.nid }] };
  if (t < a.vuMs) return a; // trame plus ancienne (deux sources)
  const trou = t - a.vuMs > TROU_MS;
  if (e.nid === a.nid) {
    if (e.tempC === a.tempC && t - a.vuMs < 3000) return a; // pas de nouveau à moins de 3 s près (précision des passages nid ↔ dehors)
    return { ...a, vuMs: t, tempC: e.tempC ?? a.tempC, releves: ajouterReleveT(a.releves, e, t) };
  }
  let sorties = a.sorties;
  if (!e.nid) sorties = [...sorties, { debut: trou ? t : a.vuMs + Math.round((t - a.vuMs) / 2), fin: null }].slice(-MAX_SORTIES); // départ
  else {
    const der = sorties[sorties.length - 1];
    if (der && der.fin === null) sorties = [...sorties.slice(0, -1), trou ? { ...der, fin: -1 } : { ...der, fin: t }]; // retour (-1 = durée inconnue)
  }
  // séjours au nid (pour le temps de vol réel d'un aller-retour à l'appât, sejourAuNid) ; le retour est vu avec un retard
  // de 0 à (t − vuMs) : on prend le milieu, comme pour le départ
  let sejours = a.sejours ?? [];
  const demi = Math.round((t - a.vuMs) / 2);
  if (e.nid) sejours = [...sejours, { debut: t - demi, fin: null, inc: trou ? -1 : demi }].slice(-MAX_SEJOURS);
  else {
    const der = sejours[sejours.length - 1];
    if (der && der.fin === null) sejours = [...sejours.slice(0, -1), { ...der, fin: t - demi, inc: trou || der.inc < 0 ? -1 : der.inc + demi }];
  }
  return { nid: e.nid, depuisMs: t, vuMs: t, tempC: e.tempC ?? a.tempC, sorties, releves: ajouterReleveT(a.releves, e, t), sejours };
}

/** Séjour au nid observé pendant un aller-retour à l'appât ]t0, t1[, en secondes. null s'il n'a pas été observé en
 *  entier et à ± 10 s près (tag pas entendu au nid, deux séjours, silence autour d'un passage). Sert à calculer le
 *  temps de vol réel (calc/appat.ts). */
export function sejourAuNid(a: Activite | null | undefined, t0: number, t1: number): number | null {
  const l = (a?.sejours ?? []).filter((x) => x.debut > t0 && x.fin !== null && x.fin < t1);
  if (l.length !== 1 || l[0].inc < 0 || l[0].inc > 10000) return null;
  const s = ((l[0].fin as number) - l[0].debut) / 1000;
  return s >= 5 && s < (t1 - t0) / 1000 - 10 ? Math.round(s) : null;
}

/** Températures du tag apprises sur lui-même : médiane dehors (au jour) et médiane au nid (dans le noir), d'après ses
 *  relevés espacés. Le premier relevé après un passage est écarté (le tag n'a pas encore pris la température du lieu).
 *  null tant qu'il n'y a pas 4 relevés de chaque côté ou que l'écart est sous 5 °C (température alors sans valeur :
 *  été chaud, ou tag qui reste tiède sur le frelon). */
export type TempsTag = { dehorsC: number; nidC: number; seuilC: number; n: number };
export function tempsAppris(a: Activite | null | undefined): TempsTag | null {
  const r = a?.releves ?? [], d: number[] = [], n: number[] = [];
  for (let i = 1; i < r.length; i++) { const x = r[i]; if (x.c === null || r[i - 1].nid !== x.nid) continue; (x.nid ? n : d).push(x.c); }
  if (d.length < 4 || n.length < 4) return null;
  const med = (v: number[]) => { const t = [...v].sort((x, y) => x - y), m = t.length >> 1; return t.length % 2 ? t[m] : (t[m - 1] + t[m]) / 2; };
  const md = med(d), mn = med(n);
  if (mn - md < 5) return null;
  return { dehorsC: Math.round(md), nidC: Math.round(mn), seuilC: (md + mn) / 2, n: d.length + n.length };
}
/** Le tag est dans le noir mais froid comme dehors (feuillage sombre, tombée du jour, tag tombé) : « au nid » douteux.
 *  false tant que rien n'est appris. */
export function noirMaisFroid(a: Activite | null | undefined, e: EtatTag | null): boolean {
  if (!e || !e.nid || e.tempC === null) return false;
  const t = tempsAppris(a);
  return !!t && e.tempC < t.seuilC - 1;
}
export const texteTemps = (t: TempsTag | null) => (t ? `Dehors ${t.dehorsC} °C · au nid ${t.nidC} °C` : null);

/** « Il est rentré » : en fin de journée (soleil sous 15°, avant son coucher), le tag est au nid depuis 10 min au moins
 *  et vient d'être entendu (3 min) : c'est le moment de la recherche du soir au drone. Renvoie les minutes de jour qui
 *  restent, ou null. `hauteurSoleilDeg` et `coucherMs` : calc/soleil.ts à l'endroit du nid estimé. */
export function rentrePourLeSoir(a: Activite | null | undefined, maintenant: number, hauteurSoleilDeg: number, coucherMs: number | null): number | null {
  if (!a || !a.nid || coucherMs === null) return null;
  if (maintenant - a.vuMs > 3 * 60000 || maintenant - a.depuisMs < 10 * 60000) return null;
  const reste = Math.round((coucherMs - maintenant) / 60000);
  if (hauteurSoleilDeg >= 15 || reste <= 0 || reste > 180) return null;
  return reste;
}

/** Chrono du tag (firmware 5) : le tag mesure lui-même ses périodes dans le noir (au nid) et au jour, même hors de portée.
 *  Code d'une durée : 0 = inconnue ; 1 à 150 = secondes ; 151 à 254 = 150 s + 10 s par pas ; 255 = davantage (inutilisable). */
export const dureeTag = (code: number): number | null => (!code || code >= 255 ? null : code <= 150 ? code : 150 + (code - 150) * 10);
/** precS : durée de la période précédente (dehors : dernier séjour au nid) ; coursS : durée écoulée dans l'état actuel. */
export type ChronoTag = { precS: number | null; coursS: number | null; nid: boolean; tMs: number };
/** Séjour au nid d'un aller-retour à l'appât ]t0, t1[ d'après le chrono du tag, entendu à son retour à l'appât (entre
 *  5 s avant et 30 s après l'arrivée) : le tag est dehors, il a quitté le nid il y a coursS, après y être resté precS.
 *  Renvoie aussi les deux trajets (appât → nid, nid → appât). null si le séjour ne tient pas dans cet aller-retour. */
export function sejourDuTag(c: ChronoTag | null | undefined, t0: number, t1: number): { auNidS: number; allerS: number; retourS: number } | null {
  if (!c || c.nid || c.precS === null || c.coursS === null || c.tMs < t1 - 5000 || c.tMs > t1 + 30000) return null;
  const sortie = c.tMs - c.coursS * 1000, entree = sortie - c.precS * 1000;
  // marge de 6 s : le tag ne voit un passage qu'après deux mesures (4 s), et code ses durées à la seconde ou aux 10 s
  if (entree < t0 - 6000 || sortie > t1 + 6000 || c.precS < 5) return null;
  const aller = Math.round((entree - t0) / 1000), retour = Math.round((t1 - sortie) / 1000);
  return { auNidS: c.precS, allerS: Math.max(0, aller), retourS: Math.max(0, retour) };
}

export type BilanActivite = { sortiesJour: number; dureeMedianeMin: number | null; derniereMin: number | null; enCours: boolean };
/** Sorties du jour (depuis minuit), durée médiane des sorties terminées, durée de la dernière. */
export function bilanActivite(a: Activite | null | undefined, maintenant: number): BilanActivite | null {
  if (!a) return null;
  const minuit = new Date(maintenant); minuit.setHours(0, 0, 0, 0);
  const jour = a.sorties.filter((s) => s.debut >= minuit.getTime());
  const finies = a.sorties.filter((s) => s.fin !== null && s.fin > 0).map((s) => ((s.fin as number) - s.debut) / 60000);
  const tri = [...finies].sort((x, y) => x - y), m = tri.length >> 1;
  const med = !tri.length ? null : tri.length % 2 ? tri[m] : (tri[m - 1] + tri[m]) / 2;
  const der = [...a.sorties].reverse().find((s) => s.fin !== null && s.fin > 0);
  return {
    sortiesJour: jour.length,
    dureeMedianeMin: med === null ? null : Math.round(med),
    derniereMin: der ? Math.round(((der.fin as number) - der.debut) / 60000) : null,
    enCours: !a.nid,
  };
}

/** Texte court : « Au nid depuis 12 min » / « En chasse depuis 3 min ». `null` si l'information est trop vieille (> 10 min sans trame). */
export function texteActivite(a: Activite | null | undefined, maintenant: number): string | null {
  if (!a || maintenant - a.vuMs > 10 * 60000) return null;
  const min = Math.max(0, Math.round((maintenant - a.depuisMs) / 60000));
  const d = min < 1 ? "à l'instant" : min < 90 ? `depuis ${min} min` : `depuis ${Math.floor(min / 60)} h ${String(min % 60).padStart(2, '0')}`;
  return `${a.nid ? 'Au nid' : 'En chasse'} ${d}${a.tempC !== null ? ` · ${a.tempC} °C` : ''}`;
}

/* ---------- remontée des erreurs ---------- */
/** Cause de redémarrage (registre RESETREAS, vu par hwinfo de Zephyr) → texte. */
export function causeRedemarrage(r: number): string {
  if (r & 0x10) return 'chien de garde (blocage logiciel)';
  if (r & 0x100) return 'blocage du processeur';
  if (r & 0x4) return 'tension trop basse';
  if (r & 0x2) return 'redémarrage logiciel';
  if (r & 0x1) return 'bouton reset';
  if (r & 0x80) return 'réveil';
  if (r & 0x8) return 'mise sous tension';
  return r ? 'autre' : 'inconnue';
}
/** Une cause qui mérite d'être signalée (pas une mise sous tension ou une mise à jour normale). */
export const causeAnormale = (r: number) => (r & (0x10 | 0x100 | 0x4)) !== 0;

/* ---------- tag immobile ---------- */
/** Minutes de jour (8 h - 20 h, heure du téléphone) entre deux instants. */
export function minutesDeJour(debut: number, fin: number): number {
  let m = 0;
  for (let t = debut; t < fin; t += 60000) { const h = new Date(t).getHours(); if (h >= 8 && h < 20) m++; }
  return m;
}
/** Tag toujours entendu mais sans le moindre passage nid ↔ dehors depuis au moins `heures` heures de jour :
 *  tombé du frelon, ou frelon mort (au nid ou à terre). Renvoie la durée en minutes, ou null. */
export function immobileDepuis(a: Activite | null | undefined, maintenant: number, heures = 3): number | null {
  if (!a || maintenant - a.vuMs > 15 * 60000) return null;           // il faut l'entendre encore
  const debut = Math.max(a.depuisMs, maintenant - 48 * 3600000);
  return minutesDeJour(debut, maintenant) >= heures * 60 ? Math.round((maintenant - a.depuisMs) / 60000) : null;
}

/** Tag immobile : où est-il ? Trois cas, d'après la lumière et la température depuis qu'il ne bouge plus.
 *  - auNid : dans le noir et tiède (≥ 22 °C, ou ≥ air + 5 °C) : le frelon est resté au nid (mort ou n'en sort plus) ;
 *    les relèvements visent toujours le nid.
 *  - tombeOmbre : dans le noir mais à la température de l'air : tag tombé à l'abri, ou frelon mort au sol ;
 *  - tombeDehors : à la lumière : tag tombé ou frelon mort à découvert.
 *  Dans les deux derniers cas, les relèvements pris depuis visent le tag, pas le nid : à mettre de côté. */
export type CasImmobile = 'auNid' | 'tombeOmbre' | 'tombeDehors';
export type DiagImmobile = { cas: CasImmobile; depuisMs: number; heures: number; tempC: number | null; texte: string };
export function diagnosticImmobile(a: Activite | null | undefined, maintenant: number, airC: number | null = null): DiagImmobile | null {
  const min = immobileDepuis(a, maintenant);
  if (min === null || !a) return null;
  const temps = (a.releves ?? []).filter((x) => x.t >= a.depuisMs && x.c !== null).map((x) => x.c as number);
  const tempC = temps.length ? med(temps) : a.tempC;
  const heures = Math.round(min / 60);
  const t = tempC !== null ? ` (${Math.round(tempC)} °C)` : '';
  if (a.nid) {
    const tiede = tempC !== null && (airC !== null ? tempC >= airC + 5 : tempC >= 22);
    if (tiede) return { cas: 'auNid', depuisMs: a.depuisMs, heures, tempC, texte: `Immobile depuis ${heures} h, dans le noir et au chaud${t} : le frelon est resté au nid (mort, ou il n'en sort plus). Les relèvements visent toujours le nid : finissez la recherche au portatif.` };
    return { cas: 'tombeOmbre', depuisMs: a.depuisMs, heures, tempC, texte: `Immobile depuis ${heures} h, dans le noir mais à la température de l'air${t} : tag tombé à l'abri (feuilles, trou) ou frelon mort au sol. Les relèvements pris depuis visent le tag, pas le nid : mis de côté.` };
  }
  return { cas: 'tombeDehors', depuisMs: a.depuisMs, heures, tempC, texte: `Immobile depuis ${heures} h, à la lumière${t} : tag tombé ou frelon mort à découvert. Les relèvements pris depuis visent le tag, pas le nid : mis de côté. Le tag est récupérable à cet endroit.` };
}

/* ---------- contrôle d'un traitement par le tag ---------- */
export type VerdictControle = 'inconnu' | 'attente' | 'actif' | 'mort' | 'doute';
export type Controle = { verdict: VerdictControle; texte: string; cAvant: number | null; cApres: number | null; sortiesApres: number; heures: number };
function med(v: number[]): number | null { if (!v.length) return null; const s = [...v].sort((a, b) => a - b), m = s.length >> 1; return s.length % 2 ? s[m] : (s[m - 1] + s[m]) / 2; }
/** Un frelon tagué vivant sort du nid ; au nid, le tag est au chaud (25-30 °C dans un nid actif).
 *  Après le traitement (`tT`) : plus de sortie, et un tag dans le noir qui refroidit (≤ 18 °C, ou 6 °C de moins qu'avant)
 *  → nid probablement mort. Il faut au moins 6 h de recul et le tag encore entendu. */
export function controleTraitement(a: Activite | null | undefined, tT: number, maintenant: number): Controle {
  const heures = Math.max(0, Math.round((maintenant - tT) / 3600000));
  const vide = { cAvant: null, cApres: null, sortiesApres: 0, heures };
  if (!a || a.vuMs < tT + 2 * 3600000) return { ...vide, verdict: 'inconnu', texte: 'Tag pas entendu depuis le traitement : passez près du nid avec le portatif ou la voiture.' };
  const r = a.releves ?? [];
  const cAvant = med(r.filter((x) => x.nid && x.c !== null && x.t < tT && x.t >= tT - 48 * 3600000).map((x) => x.c as number));
  const apres = r.filter((x) => x.nid && x.c !== null && x.t >= tT + 2 * 3600000);
  const recents = apres.filter((x) => x.t >= a.vuMs - 2 * 3600000);
  const cApres = med(recents.map((x) => x.c as number));
  const sortiesApres = a.sorties.filter((s) => s.debut > tT + 3600000).length;
  const base = { cAvant, cApres: cApres === null ? null : Math.round(cApres), sortiesApres, heures };
  if (sortiesApres > 0) return { ...base, verdict: 'actif', texte: `Le frelon tagué est ressorti ${sortiesApres} fois depuis le traitement : nid probablement encore actif.` };
  if (a.vuMs - tT < 6 * 3600000) return { ...base, verdict: 'attente', texte: `Pas de sortie depuis ${heures} h ; attendre au moins 6 h pour conclure.` };
  if (!a.nid) return { ...base, verdict: 'doute', texte: 'Le tag ne bouge plus mais il est à la lumière : frelon mort hors du nid, ou tag tombé ?' };
  const froid = cApres !== null && (cApres <= 18 || (cAvant !== null && cApres <= cAvant - 6));
  if (froid) return { ...base, verdict: 'mort', texte: `Aucune sortie depuis ${heures} h et le tag a refroidi dans le nid (${Math.round(cApres!)} °C${cAvant !== null ? `, ${Math.round(cAvant)} °C avant` : ''}) : nid probablement mort.` };
  return { ...base, verdict: 'attente', texte: `Aucune sortie depuis ${heures} h, mais le nid reste tiède${cApres !== null ? ` (${Math.round(cApres)} °C)` : ''} : à revoir.` };
}
