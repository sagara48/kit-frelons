/**
 * Frelons simulés qui font la navette entre un appât et leur nid, vus par la station (barre sur le couloir).
 * Sert aux simulations (scripts/sim_chrono_sans_marque.ts) et aux tests du chrono sans marque.
 * Vitesses : radar harmonique (Lioy et al. 2021). Tout le reste est une HYPOTHÈSE, la même que dans
 * scripts/sim_station_plateau.ts et scripts/sim_stereo.ts : rythme des navettes, pauses, séjour au nid, part des vols
 * suivis, erreur sur la vitesse.
 */
import type { Passage } from '../calc/chronoSansMarque';

export const HYP_NAVETTES = {
  vAller: [4.06, 1.34], vRetour: [6.66, 2.31],   // m/s, moyenne et écart-type : chargé vers le nid, à vide vers l'appât
  auNidS: [50, 15], auNidFrelonS: 8,             // séjour au nid : moyenne, d'un trajet à l'autre, d'un frelon à l'autre
  aAppatS: [40, 90],                             // repas : entre 40 et 90 s
  pauseS: [600, 1800],                           // pause longue : le frelon revient 10 à 30 minutes plus tard
  vu: 0.9,                                       // part des vols que la barre suit quand elle est sur le couloir
  erreurVitesse: 0.05,                           // écart entre la vitesse mesurée près de l'appât et celle du trajet
  dUnTrajetALAutre: 0.03,                        // variation de la vitesse d'un même frelon d'un trajet à l'autre
};
export type HypNavettes = typeof HYP_NAVETTES;
export type Vol = Passage & { frelon: number; tour: number };
/** Erreur d'une mesure de vitesse, en relatif : c'est l'unité de l'empreinte (logarithme de la vitesse / SIG_E). */
export const SIG_E = 0.06;

/**
 * Les vols suivis pendant `dureeS` sur le couloir d'un nid à `distM`.
 * - `pause` : probabilité qu'un frelon, au lieu d'un aller-retour direct, ne revienne qu'après une pause longue.
 * - `repete` : la vitesse d'un frelon se répète d'un trajet à l'autre (sinon elle est retirée au sort à chaque trajet).
 * - La caméra d'appât relie l'arrivée d'un frelon à son départ suivant : chacun porte en empreinte les deux vitesses
 *   de la visite (celle de l'autre vol manque s'il n'a pas été suivi).
 * Même graine, mêmes vols.
 */
export function observerNavettes(distM: number, frelons: number, dureeS: number, pause: number, repete: boolean, graine: number, hyp: HypNavettes = HYP_NAVETTES): { departs: Vol[]; arrivees: Vol[] } {
  let g = graine >>> 0;
  const alea = () => { g = (g + 0x6d2b79f5) >>> 0; let t = g; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
  const gauss = () => Math.sqrt(-2 * Math.log(alea() + 1e-12)) * Math.cos(2 * Math.PI * alea());
  const borne = (x: number, a: number, b: number) => Math.min(b, Math.max(a, x));
  const departs: Vol[] = [], arrivees: Vol[] = [];
  const tirA = () => borne(hyp.vAller[0] + hyp.vAller[1] * gauss(), 1.8, 8), tirR = () => borne(hyp.vRetour[0] + hyp.vRetour[1] * gauss(), 2.5, 12);
  for (let h = 0; h < frelons; h++) {
    const vA0 = tirA(), vR0 = tirR(), sejour = hyp.auNidS[0] + hyp.auNidFrelonS * gauss();
    let t = -900 * alea(), tour = 0, vR = vR0 * (1 + hyp.dUnTrajetALAutre * gauss());
    while (t < dureeS) {
      const mesure = (v: number) => v * (1 + hyp.erreurVitesse * gauss());
      // arrivée à l'appât (vitesse du retour qui s'achève), repas, départ (vitesse de l'aller qui commence)
      const vA = (repete ? vA0 : tirA()) * (1 + hyp.dUnTrajetALAutre * gauss());
      const tA = t, tD = t + hyp.aAppatS[0] + (hyp.aAppatS[1] - hyp.aAppatS[0]) * alea();
      const mA = tA >= 0 && tA < dureeS && alea() < hyp.vu ? mesure(vR) : null, mD = tD >= 0 && tD < dureeS && alea() < hyp.vu ? mesure(vA) : null;
      const e = [mA ? Math.log(mA) / SIG_E : null, mD ? Math.log(mD) / SIG_E : null];
      if (mA) arrivees.push({ t: tA, v: mA, e, frelon: h, tour });
      tour++;
      if (mD) departs.push({ t: tD, v: mD, e, frelon: h, tour });
      vR = (repete ? vR0 : tirR()) * (1 + hyp.dUnTrajetALAutre * gauss());
      t = tD + (alea() < pause ? hyp.pauseS[0] + (hyp.pauseS[1] - hyp.pauseS[0]) * alea()
        : distM / vA + distM / vR + Math.max(15, sejour + hyp.auNidS[1] * gauss()));
    }
  }
  const parT = (a: Vol, b: Vol) => a.t - b.t;
  return { departs: departs.sort(parT), arrivees: arrivees.sort(parT) };
}
