/**
 * Cage de capture de la station (docs/ETUDE_CAGE_CAPTURE.md) : la logique, sans le matériel.
 * Une jupe grillagée descend autour de l'appât quand la caméra d'appât y voit UN frelon asiatique, seul et bien
 * reconnu ; le téléphone sonne ; sans visite au bout du délai, la jupe remonte et le frelon repart.
 * Ce n'est pas un piège : rien n'est tué, rien n'est retenu sans que quelqu'un ait dit qu'il venait.
 * Règles de prudence, toutes dans ce fichier :
 * - armée seulement par l'utilisateur, pour une durée qu'il donne ;
 * - fermeture seulement si la vue est stable (plusieurs images de suite), sans autre insecte sous la jupe ni sous
 *   son bord (rien ne doit être écrasé) ;
 * - après la fermeture, contrôle : si la caméra ne voit plus exactement un frelon asiatique, ou si le doute dure,
 *   la jupe remonte tout de suite ;
 * - délai court, plus court encore par temps chaud ; pas de capture au-dessus d'une température, ni de nuit ;
 * - une mécanique qui ne confirme pas son mouvement met la cage en défaut, ouverte.
 * Module pur : `avancer(état, événement)` rend le nouvel état et les actions à faire. Testé.
 */

export type ReglagesCage = {
  stableS: number;          // durée pendant laquelle la vue doit rester bonne avant de fermer
  confiance: number;        // certitude minimale de l'espèce (0 à 1)
  douteS: number;           // cage fermée : durée de doute tolérée avant de rouvrir
  attenteMin: number;       // délai de visite
  attenteChaudMin: number;  // délai de visite par temps chaud
  chaudC: number;           // au-dessus : temps chaud
  tropChaudC: number;       // au-dessus : pas de capture
  reposMin: number;         // temps mort après une fermeture, réussie ou non
  parJour: number;          // fermetures au plus par jour
  visiteMin: number;        // pas de fermeture s'il reste moins que cela de disponibilité
  mouvementS: number;       // temps laissé à la jupe pour confirmer son mouvement
};
export const CAGE: ReglagesCage = { stableS: 3, confiance: 0.9, douteS: 5, attenteMin: 30, attenteChaudMin: 15, chaudC: 28, tropChaudC: 33, reposMin: 20, parJour: 6, visiteMin: 10, mouvementS: 3 };

/** Ce que la caméra d'appât voit à l'instant t (secondes). */
export type Vue = {
  asiatiques: number;       // insectes sous la jupe que la reconnaissance donne pour des frelons asiatiques
  autres: number;           // insectes sous la jupe qu'elle donne pour autre chose (abeille, frelon européen, guêpe, papillon…)
  auBord: number;           // insectes à l'aplomb du bord de la jupe, quels qu'ils soient
  confiance: number;        // certitude de « frelon asiatique » (la plus faible s'il y en a plusieurs)
};
export type Evenement =
  | { type: 'disponible'; t: number; jusqua: number }   // l'utilisateur peut venir jusqu'à cette heure
  | { type: 'indisponible'; t: number }
  | { type: 'vue'; t: number; vue: Vue; jour: boolean; temperatureC: number }
  | { type: 'capteur'; t: number; fermee: boolean }     // contact de fin de course de la jupe
  | { type: 'fait'; t: number }                         // l'utilisateur a pris ou marqué le frelon
  | { type: 'minuit'; t: number };

export type Action = { type: 'fermer' } | { type: 'ouvrir' } | { type: 'alerte'; texte: string; urgent: boolean } | { type: 'journal'; texte: string };

export type EtatCage = {
  phase: 'repos' | 'armee' | 'fermeture' | 'retenu' | 'ouverture' | 'pause' | 'defaut';
  jusqua: number;           // fin de la disponibilité de l'utilisateur
  depuis: number;           // début de la phase
  bonDepuis: number | null; // armée : depuis quand la vue est bonne
  douteDepuis: number | null;
  finAttente: number;       // retenu : heure de la remise en liberté
  fermetures: number;       // aujourd'hui, réussies ou non
  capteurFermee: boolean;
};
export const cageAuRepos = (): EtatCage => ({ phase: 'repos', jusqua: 0, depuis: 0, bonDepuis: null, douteDepuis: null, finAttente: 0, fermetures: 0, capteurFermee: false });

/** La vue permet-elle de fermer ? Un seul frelon asiatique, bien reconnu, rien d'autre, rien sous le bord. */
export const vueBonne = (v: Vue, r: ReglagesCage = CAGE) => v.asiatiques === 1 && v.autres === 0 && v.auBord === 0 && v.confiance >= r.confiance;

export function avancer(e0: EtatCage, ev: Evenement, r: ReglagesCage = CAGE): { etat: EtatCage; actions: Action[] } {
  const e = { ...e0 }, actions: Action[] = [];
  const aller = (phase: EtatCage['phase']) => { e.phase = phase; e.depuis = ev.t; e.bonDepuis = null; e.douteDepuis = null; };
  const rouvrir = (pourquoi: string, urgent = false) => {
    actions.push({ type: 'ouvrir' }, urgent ? { type: 'alerte', texte: pourquoi, urgent: true } : { type: 'journal', texte: pourquoi });
    aller('ouverture');
  };
  const min = (s: number) => Math.round(s / 60);

  if (ev.type === 'capteur') e.capteurFermee = ev.fermee;
  if (ev.type === 'minuit') e.fermetures = 0;
  if (ev.type === 'disponible') {
    e.jusqua = ev.jusqua;
    if (e.phase === 'repos') { aller('armee'); actions.push({ type: 'journal', texte: `cage armée pour ${min(ev.jusqua - ev.t)} min` }); }
    return { etat: e, actions };
  }
  if (ev.type === 'indisponible') {
    e.jusqua = ev.t;
    if (e.phase === 'retenu' || e.phase === 'fermeture') rouvrir('utilisateur indisponible : frelon relâché');
    else if (e.phase === 'armee' || e.phase === 'pause') aller('repos');
    return { etat: e, actions };
  }

  switch (e.phase) {
    case 'armee': {
      if (ev.t >= e.jusqua) { aller('repos'); actions.push({ type: 'journal', texte: 'fin de la disponibilité : cage désarmée' }); break; }
      if (ev.type !== 'vue') break;
      const permis = ev.jour && ev.temperatureC <= r.tropChaudC && e.fermetures < r.parJour && ev.t + 60 * r.visiteMin <= e.jusqua;
      if (!permis || !vueBonne(ev.vue, r)) { e.bonDepuis = null; break; }
      if (e.bonDepuis === null) e.bonDepuis = ev.t;
      if (ev.t - e.bonDepuis >= r.stableS) {
        actions.push({ type: 'fermer' });
        aller('fermeture');
        e.fermetures++;
        e.finAttente = Math.min(e.jusqua, ev.t + 60 * (ev.temperatureC > r.chaudC ? r.attenteChaudMin : r.attenteMin));
      }
      break;
    }
    case 'fermeture': {
      // la caméra doit toujours voir exactement un frelon asiatique, et la jupe confirmer qu'elle est en bas
      if (ev.type === 'vue' && ev.t - e.depuis >= 1) {
        if (ev.vue.asiatiques === 0 && ev.vue.autres === 0) { rouvrir('fermeture manquée : le frelon est parti'); break; }
        if (ev.vue.asiatiques !== 1 || ev.vue.autres > 0) { rouvrir('fermeture annulée : un autre insecte est sous la jupe'); break; }
        if (e.capteurFermee) {
          aller('retenu');
          actions.push({ type: 'alerte', texte: `Frelon asiatique retenu sous la cage. Il sera relâché dans ${min(e.finAttente - ev.t)} min.`, urgent: true });
          break;
        }
      }
      if (ev.t - e.depuis > r.mouvementS && !e.capteurFermee) {
        actions.push({ type: 'ouvrir' }, { type: 'alerte', texte: 'Cage : la jupe ne confirme pas sa descente. Cage laissée ouverte, à vérifier.', urgent: false });
        aller('defaut');
      }
      break;
    }
    case 'retenu': {
      if (ev.type === 'fait') { rouvrir('frelon pris en charge par l\'utilisateur'); break; }
      if (ev.t >= e.finAttente) { rouvrir('Personne n\'est venu : frelon relâché.', true); break; }
      if (ev.type !== 'vue') break;
      if (!e.capteurFermee) { rouvrir('cage ouverte à la main'); break; }
      // le doute profite à l'insecte : un insecte reconnu pour autre chose, ou un « frelon asiatique » devenu incertain.
      // Ne rien voir n'est pas un doute : le frelon retenu grimpe sur la grille, le délai suffit à borner l'attente.
      const doute = ev.vue.autres > 0 || (ev.vue.asiatiques > 0 && ev.vue.confiance < 0.5);
      if (!doute) { e.douteDepuis = null; break; }
      if (e.douteDepuis === null) e.douteDepuis = ev.t;
      if (ev.t - e.douteDepuis >= r.douteS) rouvrir('Doute sur l\'insecte retenu : relâché.', true);
      break;
    }
    case 'ouverture': {
      if (!e.capteurFermee && ev.t - e.depuis >= 1) { aller('pause'); break; }
      if (ev.t - e.depuis > r.mouvementS) {
        actions.push({ type: 'ouvrir' }, { type: 'alerte', texte: 'Cage : la jupe ne confirme pas sa remontée. À vérifier tout de suite : un insecte est peut-être retenu.', urgent: true });
        aller('defaut');
      }
      break;
    }
    case 'pause': {
      if (ev.t - e.depuis >= 60 * r.reposMin) aller(ev.t < e.jusqua ? 'armee' : 'repos');
      break;
    }
    case 'defaut': {
      // on n'en sort que par l'utilisateur, une fois la mécanique vérifiée
      if (ev.type === 'fait' && !e.capteurFermee) { aller('repos'); actions.push({ type: 'journal', texte: 'défaut de la cage acquitté' }); }
      break;
    }
    default: break;
  }
  return { etat: e, actions };
}
