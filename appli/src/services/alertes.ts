/**
 * Moteur d'alertes (écran « Sons et alertes ») : vérifie l'état une fois par seconde et prévient par
 * un bandeau, une vibration et une annonce vocale. Chaque alerte ne sonne qu'une fois par cause.
 */
import { distM } from '../calc/geo';
import { idTag } from '../ui/theme';
import { ageS, agePortatif, maintenant, meilleurePosition, store } from '../store/store';
import { controleTraitement, diagnosticImmobile, rentrePourLeSoir } from '../calc/activite';
import { coucherSoleil, hauteurSoleil } from '../calc/soleil';
import { interventionsDe } from '../calc/intervention';
import { annoncer, vibrer } from './sons';
import { estMarque } from '../calc/marques';
import { param } from './parametres';
import { facteurEstimations } from './terrain';

const dejaVu = new Set<string>();
let silenceZoneJusque = 0;
let minuterie: ReturnType<typeof setInterval> | null = null;
let dernierMsgChrono = '';
let ouvrirZone: ((nidId: number, dist: number) => void) | null = null;

export const couperZone = (minutes: number) => { silenceZoneJusque = Date.now() + minutes * 60000; };

function alerter(cle: string, texte: string, voix: string, grave = false) {
  if (dejaVu.has(cle)) return;
  dejaVu.add(cle);
  store.set({ bandeau: { texte, grave, ms: Date.now() } });
  vibrer(grave);
  annoncer(voix);
}
/** Oublie une cause (le tag est revenu, la batterie remontée…) pour qu'elle puisse sonner de nouveau. */
const oublier = (cle: string) => dejaVu.delete(cle);

function verifier() {
  const e = store.get();
  const a = e.alertes;
  const P = param();
  const pos0 = meilleurePosition(e);
  // tags
  const entendus = new Map<number, number>(); // id → âge (s)
  for (const t of Object.values(e.tags)) if (!estMarque(t.id)) entendus.set(t.id, ageS(e, t)); // frelons marqués à la peinture : pas des tags
  const p = e.portatif.connexion === 'connecte' ? e.portatif.st : null;
  if (p && p.tag >= 0 && p.age < 600) entendus.set(p.tag, Math.min(entendus.get(p.tag) ?? 1e9, agePortatif(e)));
  for (const t of Object.values(e.portatif.autres)) if (t.age < 600) entendus.set(t.id, Math.min(entendus.get(t.id) ?? 1e9, t.age + (Date.now() - e.portatif.recuMs) / 1000));
  for (const [id, age] of entendus) {
    if (a.nouveauTag && age < P.tagNouveauS) alerter(`nouveau-${id}`, `Nouveau tag entendu : ${idTag(id)}`, `Nouveau tag, ${id}`);
    if (age > P.tagPerduS) { if (a.tagPerdu) alerter(`perdu-${id}`, `Tag ${idTag(id)} perdu : plus rien depuis ${P.tagPerduS >= 120 ? `${Math.round(P.tagPerduS / 60)} min` : `${P.tagPerduS} s`}`, `Tag ${id} perdu`); }
    else oublier(`perdu-${id}`);
  }
  // tag immobile : plus aucun passage nid ↔ dehors depuis 3 h de jour (tombé, frelon mort)
  for (const [k, act] of Object.entries(e.activites)) {
    const id = Number(k), d = diagnosticImmobile(act, maintenant());
    const tombe = d && d.cas !== 'auNid' ? d.depuisMs : null;
    if (store.relevesExclus(id) !== tombe) store.exclureReleves(id, tombe);
    if (!d) { oublier(`immobile-${id}`); continue; }
    if (a.tagPerdu) alerter(`immobile-${id}-${d.cas}`, `Tag ${idTag(id)} : ${d.texte}`, d.cas === 'auNid' ? `Tag ${id} resté au nid` : `Tag ${id} tombé`);
  }
  // « il est rentré » : frelon marqué au nid en fin de journée → moment de la recherche du soir au drone (une fois par jour)
  if (a.rentreSoir) for (const [k, act] of Object.entries(e.activites)) {
    const id = Number(k), f = e.tags[id]?.fusion, ou = f?.ok ? f : pos0;
    if (!ou) continue;
    const t = maintenant(), reste = rentrePourLeSoir(act, t, hauteurSoleil(ou.lat, ou.lon, t), coucherSoleil(ou.lat, ou.lon, t));
    if (reste !== null) alerter(`rentre-${id}-${new Date(t).toDateString()}`, `Tag ${idTag(id)} rentré au nid : bon moment pour la recherche du soir au drone (${reste} min avant le coucher du soleil)`, `Tag ${id} rentré au nid`);
  }
  // contrôle d'un nid traité par son tag : prévenir quand le verdict tombe (mort probable, ou encore actif)
  for (const n of e.nids) {
    if (n.tag <= 0 || n.etat !== 'traite' || !e.activites[n.tag]) continue;
    const tT = [...interventionsDe(n)].reverse().find((x) => x.type === 'destruction' || x.type === 'retraitement')?.t ?? n.traite_ms;
    if (!tT) continue;
    const c = controleTraitement(e.activites[n.tag], tT, maintenant());
    if (c.verdict === 'mort' || c.verdict === 'actif') alerter(`controle-${n.id}-${c.verdict}`, `Nid du tag ${idTag(n.tag)} : ${c.texte}`, c.verdict === 'mort' ? `Nid du tag ${n.tag} probablement mort` : `Nid du tag ${n.tag} encore actif`, c.verdict === 'actif');
  }
  for (const t of Object.values(e.tags)) {
    if (a.pileFaible && t.pile >= 0 && t.pile < P.pileFaiblePct) alerter(`pile-${t.id}`, `Pile du tag ${idTag(t.id)} faible (${t.pile} %)`, `Pile faible, tag ${t.id}`);
    if (a.nidLocalise && t.fusion?.ok && t.fusion.errM * (facteurEstimations() ?? 1) < P.nidLocaliseM) alerter(`nid-${t.id}`, `Nid du tag ${idTag(t.id)} localisé à ± ${Math.round(t.fusion.errM)} m`, `Nid localisé, tag ${t.id}`);
  }
  // retour à l'appât (message du chrono)
  if (e.chrono.message && e.chrono.message !== dernierMsgChrono) {
    dernierMsgChrono = e.chrono.message;
    if (a.retourAppat) { dejaVu.delete('chrono'); alerter('chrono', e.chrono.message, e.chrono.message.split(':')[0]); }
  }
  // batteries
  const bt = e.connexion === 'connecte' && e.source === 'toit' && e.toit ? e.toit.battPct : 100;
  const bp = p ? p.bat : 100;
  if (a.batterie && bt < P.battFaiblePct) alerter('batt-toit', `Batterie du toit faible (${bt} %)`, 'Batterie du toit faible'); else if (bt > P.battFaiblePct + 10) oublier('batt-toit');
  if (a.batterie && bp < P.battFaiblePct) alerter('batt-port', `Batterie du portatif faible (${bp} %)`, 'Batterie du portatif faible'); else if (bp > P.battFaiblePct + 10) oublier('batt-port');
  // approche d'un nid connu (encore actif) : écran rouge
  const pos = meilleurePosition(e);
  if (a.approcheNid && pos && pos.source !== 'voiture' && Date.now() > silenceZoneJusque && ouvrirZone) {
    for (const n of e.nids) {
      if (n.etat === 'mort') continue;
      const d = distM(pos.lat, pos.lon, n.lat, n.lon);
      if (d < P.zoneNidM) {
        if (!dejaVu.has(`zone-${n.id}`)) { dejaVu.add(`zone-${n.id}`); vibrer(true); annoncer('Attention, nid tout proche'); ouvrirZone(n.id, d); }
      } else if (d > P.zoneNidM * 2.5) oublier(`zone-${n.id}`);
    }
  }
}

export function demarrerAlertes(surZone: (nidId: number, dist: number) => void) {
  ouvrirZone = surZone;
  if (!minuterie) minuterie = setInterval(() => { try { verifier(); } catch {} }, 1000);
  return () => { if (minuterie) clearInterval(minuterie); minuterie = null; };
}
/** Oublie tout (nouvelle sortie). */
export const remettreAlertes = () => dejaVu.clear();
