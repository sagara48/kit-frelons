/**
 * Balise d'appât (docs/BALISE_APPAT.md) : énergie, images, données. Tout ce qui est consommation est HYPOTHÈSE, à
 * mesurer sur table.   npx tsx scripts/calc_balise.ts     HYP='{"baseJourW":0.4}' pour changer une valeur.
 * Le soleil est celui de sim_station_energie.ts (PVGIS Lyon, plein sud, 30°, relevé de 5 % pour la moyenne montagne).
 */
import { angleParPoint, portee, SURFACE_FRELON, type Optique } from '../src/calc/stereo';

const HYP = {
  pvgis: [1.26, 2.08, 3.23, 4.31, 4.73, 5.08, 5.11, 4.54, 3.72, 2.28, 1.36, 0.83],   // kWh par kWc et par jour
  site: 1.05, chaine: 0.8,          // chargeur simple, câble, salissure, panneau qui sert de toit (pas toujours bien tourné)
  gel: [0.85, 0.88, 0.92, 0.98, 1, 1, 1, 1, 1, 0.98, 0.92, 0.85],
  vol: [0, 0, 6, 8, 11, 13, 13, 13, 11, 8, 6, 0],                                    // heures de vol des frelons
  panneauW: 6,
  accusWh: 3 * 3.4 * 3.6, utile: 0.8,
  baseJourW: 0.25,                  // carte et caméra d'appât, une à deux images par seconde, sommeil léger entre deux
  baseNuitW: 0.01,                  // sommeil profond, modem coupé
  modemWhJour: 0.4,                 // une trentaine de liaisons de 40 s par jour
  oeilW: 2.4,                       // Raspberry Pi Zero 2 W (0,7 W au repos), caméra et traitement : 2,1 W en 5 V, convertisseur à 88 %
  reveilS: 25, tenueS: 110,         // démarrage de l'œil, puis temps où il reste allumé pour un repas et un départ
  visitesParHeure: [4, 8, 24],      // un frelon peu assidu, un frelon assidu, trois frelons assidus
  quotaDeparts: 60,                 // départs suivis par jour au-delà desquels l'œil se repose
  ...JSON.parse(process.env.HYP ?? '{}'),
};
const MOIS = ['jan', 'fév', 'mars', 'avr', 'mai', 'juin', 'juil', 'août', 'sept', 'oct', 'nov', 'déc'], SAISON = [2, 3, 4, 5, 6, 7, 8, 9, 10];
const f1 = (x: number) => x.toFixed(1), f0 = (x: number) => x.toFixed(0), col = (s: string, n = 8) => s.padStart(n);

console.log('--- énergie, par jour ---');
const prod = (m: number, w = HYP.panneauW) => w * HYP.pvgis[m] * HYP.site * HYP.chaine * HYP.gel[m];
const base = (m: number) => HYP.baseJourW * HYP.vol[m] + HYP.baseNuitW * (24 - HYP.vol[m]) + HYP.modemWhJour;
/** Heures d'œil par jour : allumé à la demande (un réveil par visite, sans jamais dépasser le temps de vol), arrêté au quota. */
const oeilH = (m: number, visites: number) => {
  const parVisite = (HYP.reveilS + HYP.tenueS) / 3600, taux = Math.min(1, visites * parVisite);     // part du temps allumé
  return Math.min(HYP.vol[m], HYP.quotaDeparts / visites) * taux;                                    // quota atteint : l'œil se repose
};
console.log(col('', 34) + SAISON.map((m) => col(MOIS[m])).join(''));
console.log(col('heures de vol', 34) + SAISON.map((m) => col(f0(HYP.vol[m]))).join(''));
console.log(col(`panneau de ${HYP.panneauW} W (Wh)`, 34) + SAISON.map((m) => col(f1(prod(m)))).join(''));
console.log(col('base : carte, caméra, 4G (Wh)', 34) + SAISON.map((m) => col(f1(base(m)))).join(''));
for (const v of HYP.visitesParHeure) {
  console.log(col(`œil à la demande, ${v} visites/h (Wh)`, 34) + SAISON.map((m) => col(f1(oeilH(m, v) * HYP.oeilW))).join(''));
  console.log(col('  reste (Wh)', 34) + SAISON.map((m) => col(f1(prod(m) - base(m) - oeilH(m, v) * HYP.oeilW))).join(''));
}
console.log(col('œil tout le temps de vol (Wh)', 34) + SAISON.map((m) => col(f1(HYP.vol[m] * HYP.oeilW))).join(''));
console.log(col('  reste, 6 W (Wh)', 34) + SAISON.map((m) => col(f1(prod(m) - base(m) - HYP.vol[m] * HYP.oeilW))).join(''));
console.log(col('  reste, deux panneaux (Wh)', 34) + SAISON.map((m) => col(f1(prod(m, 2 * HYP.panneauW) - base(m) - HYP.vol[m] * HYP.oeilW))).join(''));
console.log(col('heures d\'œil que paie le soleil', 34) + SAISON.map((m) => col(f1(Math.max(0, (prod(m) - base(m)) / HYP.oeilW)))).join(''));
const utile = HYP.accusWh * HYP.utile;
console.log(`accus : ${f0(HYP.accusWh)} Wh, dont ${f0(utile)} Wh utilisables. Sans soleil : ${f1(utile / base(8))} jours en base seule (septembre), ` +
  `${f1(utile / (base(8) + oeilH(8, 8) * HYP.oeilW))} jours avec l'œil à la demande (8 visites/h), ${f1(utile / (base(8) + HYP.vol[8] * HYP.oeilW))} jour avec l'œil toute la journée.`);

console.log('\n--- images ---');
// caméra d'appât : OV2640, objectif d'origine d'environ 3,6 mm, points de 2,2 µm, 285 mm au-dessus du plateau de pose
const H = 285, fA = 3.6, pA = 2.2e-3;
for (const [nom, l, h, groupe] of [['1600 × 1200', 1600, 1200, 1], ['800 × 600', 800, 600, 2], ['640 × 480', 640, 480, 2.5]] as [string, number, number, number][]) {
  const mmParPoint = (H * pA * groupe) / fA;
  console.log(`caméra d'appât en ${nom} : champ ${f0(l * mmParPoint)} × ${f0(h * mmParPoint)} mm, ${f1(1 / mmParPoint)} points par mm ; point de peinture de 3 mm : ${f0(3 / mmParPoint)} points de large ; frelon de 25 mm : ${f0(25 / mmParPoint)} points`);
}
const flouMise = ((fA * fA) / 2.8) * (1 / H - 1 / 1000) * 1000;   // objectif réglé pour 1 m, ouvert à 2,8 : tache en µm à 285 mm
console.log(`mise au point d'origine (≈ 1 m) : tache de ${f0(flouMise)} µm à ${H} mm, soit ${f1(flouMise / 2.2)} points en pleine définition (${f1((flouMise / 1000 / fA) * H)} mm sur le plateau)`);
const oeil: Optique = { focaleMm: 0.87, pixelUm: 1.12, largeurPx: 3280, hauteurPx: 2464 }, ifov = angleParPoint(oeil);
console.log(`œil IMX219, 0,87 mm : ${f1(1 / (ifov * 57.3))} points par degré ; cercle de 200° = ${f0((200 / 57.3) / ifov)} points de diamètre (capteur : 3280 × 2464)`);
for (const flou of [3, 5, 8]) console.log(`  flou ${flou} : frelon perdu de dos à ${f1(portee(oeil, SURFACE_FRELON.face + 0.14 * SURFACE_FRELON.profil, 0.075, flou))} m, de profil à ${f1(portee(oeil, SURFACE_FRELON.profil, 0.075, flou))} m`);
for (const d of [2, 5, 10]) console.log(`  à ${d} m : frelon de 28 mm = ${f1(0.028 / d / ifov)} points ; vitesse de 5 m/s en travers = ${f0(5 / d / ifov / 10)} points entre deux images à 10 images/s`);

console.log('\n--- données 4G, par mois ---');
const visites = 150, evenement = 180, liaisons = 30, enTete = 6000, vignettes = 12, vignette = 9000;
const jour = visites * 2 * evenement + liaisons * enTete + vignettes * vignette;
console.log(`${visites} visites par jour (${visites * 2} événements de ${evenement} octets), ${liaisons} liaisons chiffrées (${enTete} octets chacune), ${vignettes} vignettes de ${vignette / 1000} ko : ${f0(jour / 1000)} ko par jour, ${f1((jour * 30) / 1e6)} Mo par mois`);
console.log('\nhypothèses : ' + JSON.stringify(HYP));
