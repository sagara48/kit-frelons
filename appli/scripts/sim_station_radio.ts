/**
 * Antenne directive sur la tête de la station : relèvement radio du nid lui-même (docs/ETUDE_STATION_RADIO.md).
 *   npx tsx scripts/sim_station_radio.ts [nombre d'essais]
 * Le calcul est celui de la station : src/calc/lobe.ts (portage du « tour sur place » du portatif).
 * Trois situations :
 *  1. contrôle du portage : le tour à la main du portatif, mêmes hypothèses que firmware/essais (PARABOLE_PORTATIF.md) ;
 *  2. de jour : le frelon tagué est au nid (ses trames disent « noir ») ; la tête balaie de part et d'autre du couloir
 *     pendant le séjour, et les séjours s'ajoutent ;
 *  3. le soir : le tag ne bouge plus, il émet deux fois par seconde pendant une heure ; la tête fait des tours complets.
 * HYPOTHÈSES (HYP) : rien n'est mesuré. Trames toutes les 500 ms dont 10 % perdues et 3 dB d'une trame à l'autre
 * (comme l'essai du portatif) ; le niveau change de 4 dB d'un séjour à l'autre (le tag ne se présente jamais pareil) ;
 * l'azimut vient du comptage des pas, avec 1° de jeu au réducteur (dossier § 4.4) ;
 * les reflets du site ajoutent une ondulation du niveau selon l'azimut, fixe pour un nid donné : c'est elle qui
 * limite, et son ampleur est inconnue (0, 1,5 ou 3 dB essayés).
 */
import { ANTENNE_DIRECTIVE, ANTENNE_PARABOLE, ajusterLobe, croiserDirections, ecartDeg, gainLobe, type Antenne, type TrameAz } from '../src/calc/lobe';

const HYP = {
  periodeS: 0.5, perte: 0.1, trameDb: 3,       // comme firmware/essais
  sejourDb: 4,                                 // niveau d'un séjour à l'autre
  sejourS: [50, 15], noirS: 3,                 // séjour au nid ; délai avant la première trame « noir »
  demiBalayageDeg: 60, vitesseDegS: 8,         // balayage de jour : ± 60° autour du couloir, 8 °/s
  couloirDeg: 6,                               // écart entre le couloir vu par les caméras et la direction du nid
  azimutDeg: 0.5,                              // erreur d'azimut de la tête (recalage sur le paysage), fixe pour une pose
  jeuDeg: 1,                                  // jeu du réducteur : la tête est en retard d'un demi-jeu sur le moteur, dans le sens du mouvement
  tourS: 60,                                   // tour du soir
  ...JSON.parse(process.env.HYP ?? '{}'),
};
let g = 4242;
const alea = () => { g = (g + 0x6d2b79f5) >>> 0; let t = g; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const gauss = () => Math.sqrt(-2 * Math.log(alea() + 1e-12)) * Math.cos(2 * Math.PI * alea());
const centile = (v: number[], p: number) => { const s = v.filter(Number.isFinite).sort((a, b) => a - b); return s.length ? s[Math.min(s.length - 1, Math.floor(p * s.length))] : NaN; };

/** Ondulation du niveau selon l'azimut (reflets) : deux sinusoïdes, crête à peu près `ampDb`, fixe pour un nid. */
function reflets(ampDb: number) {
  const l1 = 25 + 25 * alea(), l2 = 10 + 10 * alea(), p1 = 360 * alea(), p2 = 360 * alea();
  return (az: number) => (ampDb / 1.4) * (Math.sin((2 * Math.PI * (az + p1)) / l1) + 0.5 * Math.sin((2 * Math.PI * (az + p2)) / l2));
}
/** Ce que l'antenne reçoit vraiment, et que le calcul ne sait pas : un lobe réel décalé de `decalDeg` par rapport à
 *  l'axe supposé (montage, masse métallique voisine), et un reflet venu de `refletDeg`, `refletDb` sous le trajet direct. */
type Site = { onde: (az: number) => number; decalDeg: number; refletDeg: number | null; refletDb: number };
const siteSimple = (ampDb: number): Site => ({ onde: reflets(ampDb), decalDeg: 0, refletDeg: null, refletDb: 0 });
/** Niveau d'une trame reçue quand l'antenne est à `az` ; null si elle est perdue ou sous la sensibilité.
 *  `marge` : dB au-dessus de la sensibilité quand l'antenne vise le tag. */
function trame(az: number, nid: number, a: Antenne, marge: number, decalage: number, site: Site): number | null {
  if (alea() < HYP.perte) return null;
  let lobe = gainLobe(ecartDeg(az - site.decalDeg, nid), a);
  if (site.refletDeg !== null) lobe = 10 * Math.log10(10 ** (lobe / 10) + 10 ** ((gainLobe(ecartDeg(az - site.decalDeg, site.refletDeg), a) - site.refletDb) / 10));
  const niveau = marge + decalage + lobe + site.onde(az) + HYP.trameDb * gauss();
  return niveau < 0 ? null : Math.round(niveau);            // le récepteur donne des dB entiers
}

type Bilan = { e: number[]; rien: number; bord: number; dans2sig: number };
const bilan = (): Bilan => ({ e: [], rien: 0, bord: 0, dans2sig: 0 });
const dire = (b: Bilan, n: number) => `${centile(b.e, 0.5).toFixed(1).padStart(4)}°  ${centile(b.e, 0.9).toFixed(1).padStart(4)}°  ${centile(b.e, 0.99).toFixed(0).padStart(3)}°   sans réponse ${String(Math.round(100 * b.rien / n)).padStart(2)} %   dans ± 2 × la précision annoncée : ${b.e.length ? Math.round(100 * b.dans2sig / b.e.length) : 0} %`;
const N = Number(process.argv[2] ?? 300);

// ---- 1. contrôle du portage : tour à la main, boussole à ± 2° par trame, une seule passe ----
console.log(`Relèvement radio par le lobe de l'antenne : ${N} essais par ligne ; erreur médiane, 9 fois sur 10, 99 fois sur 100`);
console.log(`\n1. Contrôle du portage : tour à la main du portatif (document PARABOLE_PORTATIF.md : 1,7° / 4,4° avec l'antenne d'origine, 0,6° / 1,6° avec la parabole)`);
for (const [nom, a, tourS, marge] of [['antenne d\'origine, tour de 30 s', ANTENNE_DIRECTIVE, 30, 40], ['parabole, tour d\'une minute', ANTENNE_PARABOLE, 60, 40], ['antenne d\'origine, limite de portée (sommet à 8 dB)', ANTENNE_DIRECTIVE, 30, 8], ['parabole, limite de portée', ANTENNE_PARABOLE, 60, 8]] as [string, Antenne, number, number][]) {
  const b = bilan();
  for (let i = 0; i < N; i++) {
    g = (99 + i * 7919 + tourS * 31 + marge * 977 + a.ouvertureDeg) >>> 0;
    const nid = 360 * alea(), depart = 360 * alea(), T: TrameAz[] = [], plat = siteSimple(0);
    for (let t = 0; t < tourS; t += HYP.periodeS) {
      const az = depart + (360 * t) / tourS, niv = trame(az, nid, a, marge, 0, plat);
      if (niv !== null) T.push({ azDeg: az + 2 * gauss(), niveauDb: niv });
    }
    const r = ajusterLobe(T, a);
    if (!r) { b.rien++; continue; }
    const e = Math.abs(ecartDeg(r.azDeg, nid)); b.e.push(e); if (e <= 2 * r.sigDeg) b.dans2sig++;
  }
  console.log(`${nom.padEnd(52)} ${dire(b, N)}`);
}

// ---- 2. de jour : balayages pendant les séjours au nid ----
function sejours(nid: number, a: Antenne, marge: number, n: number, site: Site, biais: number): TrameAz[] {
  const T: TrameAz[] = [];
  const couloir = nid + HYP.couloirDeg * gauss();           // la tête part du couloir vu par les caméras
  for (let s = 0; s < n; s++) {
    const duree = Math.max(15, HYP.sejourS[0] + HYP.sejourS[1] * gauss()) - HYP.noirS, decal = HYP.sejourDb * gauss();
    // aller au bord du secteur (2 s), puis allers et retours jusqu'à la fin du séjour
    const W = HYP.demiBalayageDeg, periode = (2 * W) / HYP.vitesseDegS;
    for (let t = 2 + HYP.periodeS * alea(); t < duree; t += HYP.periodeS) {
      const u = ((t - 2) / periode) % 2, az = couloir - W + 2 * W * (u < 1 ? u : 2 - u);
      const niv = trame(az, nid, a, marge, decal, site);
      // l'azimut connu est celui du moteur ; l'antenne est en retard d'un demi-jeu
      if (niv !== null) T.push({ azDeg: az + biais + (u < 1 ? 1 : -1) * HYP.jeuDeg / 2, niveauDb: niv, passe: s });
    }
  }
  return T;
}
console.log(`\n2. De jour : la tête balaie ± ${HYP.demiBalayageDeg}° autour du couloir à ${HYP.vitesseDegS} °/s pendant chaque séjour au nid (${HYP.sejourS[0]} s ± ${HYP.sejourS[1]}), antenne directive`);
console.log('ce que le calcul ignore                         marge  séjours   médiane  9/10  99/100');
type Cas = [string, (nid: number) => Site];
const CAS: Cas[] = [
  ['rien : trajet direct, lobe connu', () => siteSimple(0)],
  ['ondulation de 3 dB (reflets diffus)', () => siteSimple(3)],
  ['lobe réel décalé de 3° (non étalonné)', () => ({ ...siteSimple(0), decalDeg: 3 * (alea() < 0.5 ? -1 : 1) })],
  ['un reflet à 40° du nid, 10 dB plus faible', (nid) => ({ ...siteSimple(0), refletDeg: nid + 40 * (alea() < 0.5 ? -1 : 1), refletDb: 10 })],
  ['un reflet à 40° du nid, 6 dB plus faible', (nid) => ({ ...siteSimple(0), refletDeg: nid + 40 * (alea() < 0.5 ? -1 : 1), refletDb: 6 })],
  ['pas de trajet direct : seul le reflet à 40°', (nid) => ({ ...siteSimple(0), refletDeg: nid + 40 * (alea() < 0.5 ? -1 : 1), refletDb: -30 })],
];
for (const [nom, faire] of CAS) for (const [marge, n] of [[25, 1], [25, 3], [25, 10], [8, 3], [8, 10]]) {
  if (nom !== CAS[0][0] && !(marge === 25 && (n === 3 || n === 10))) continue;
  const b = bilan();
  for (let i = 0; i < N; i++) {
    g = (1234 + i * 104729 + n * 31 + marge * 977 + nom.length * 7919) >>> 0;
    const nid = 360 * alea(), biais = HYP.azimutDeg * gauss(), r = ajusterLobe(sejours(nid, ANTENNE_DIRECTIVE, marge, n, faire(nid), biais));
    if (!r) { b.rien++; continue; }
    if (r.auBord) b.bord++;
    const e = Math.abs(ecartDeg(r.azDeg, nid)); b.e.push(e); if (e <= 2 * r.sigDeg) b.dans2sig++;
  }
  console.log(`${nom.padEnd(46)}  ${String(marge).padStart(3)} dB   ${String(n).padStart(4)}     ${dire(b, N)}`);
}

// ---- 3. le soir : tours complets, tag immobile ----
console.log(`\n3. Le soir : tours complets d'une minute, tag immobile au nid (deux trames par seconde pendant une heure)`);
console.log('antenne     ce que le calcul ignore            marge  tours   médiane  9/10  99/100');
for (const [nom, a] of [['directive', ANTENNE_DIRECTIVE], ['parabole', ANTENNE_PARABOLE]] as [string, Antenne][]) for (const [quoi, ampDb, marge, tours] of [['rien', 0, 25, 1], ['rien', 0, 25, 10], ['rien', 0, 8, 10], ['rien', 0, 8, 40], ['ondulation de 3 dB', 3, 25, 10]] as [string, number, number, number][]) {
  const b = bilan();
  for (let i = 0; i < N; i++) {
    g = (777 + i * 104729 + tours * 31 + marge * 977 + Math.round(ampDb * 10) * 7919 + a.ouvertureDeg * 13) >>> 0;
    const nid = 360 * alea(), biais = HYP.azimutDeg * gauss(), site = siteSimple(ampDb), T: TrameAz[] = [];
    for (let k = 0; k < tours; k++) {
      const decal = 2 * gauss(), depart = 360 * alea();
      for (let t = HYP.periodeS * alea(); t < HYP.tourS; t += HYP.periodeS) {
        const az = depart + (k % 2 ? -1 : 1) * (360 * t) / HYP.tourS, niv = trame(az, nid, a, marge, decal, site);
        if (niv !== null) T.push({ azDeg: az + biais, niveauDb: niv, passe: k });
      }
    }
    const r = ajusterLobe(T, a);
    if (!r) { b.rien++; continue; }
    const e = Math.abs(ecartDeg(r.azDeg, nid)); b.e.push(e); if (e <= 2 * r.sigDeg) b.dans2sig++;
  }
  console.log(`${nom.padEnd(10)}  ${quoi.padEnd(32)}  ${String(marge).padStart(3)} dB  ${String(tours).padStart(4)}    ${dire(b, N)}`);
}

// ---- 4. ce que vaut un relèvement, en mètres, et avec les caméras ----
console.log(`\n4. En mètres, en travers de la direction du nid`);
console.log('nid à     radio ± 5°   caméras ± 3°   les deux    radio ± 8° (annonce du portatif)');
for (const d of [200, 400, 800, 1500]) {
  const m = (sig: number) => `± ${Math.round(d * Math.tan((sig * Math.PI) / 180))} m`.padStart(8);
  const c = croiserDirections({ capDeg: 0, sigDeg: 3 }, { capDeg: 0, sigDeg: 5 });
  console.log(`${String(d).padStart(5)} m   ${m(5)}     ${m(3)}       ${m(c.sigDeg)}    ${m(8)}`);
}
const d1 = croiserDirections({ capDeg: 100, sigDeg: 3 }, { capDeg: 118, sigDeg: 5 });
console.log(`Désaccord : caméras 100° ± 3°, radio 118° ± 5° → écart ${d1.ecartDeg.toFixed(0)}°, soit ${d1.desaccord.toFixed(1)} écarts-types : l'un des deux se trompe (détour du frelon, ou reflet).`);
