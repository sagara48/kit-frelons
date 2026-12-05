/**
 * Calculs de dimensionnement de la station de rucher (docs/DOSSIER_STATION_RUCHER.md).
 *   npx tsx scripts/calc_station.ts
 * Ordres de grandeur à partir d'hypothèses écrites ici (HYP) : consommation, plateau tournant, vent, câble, chaleur du
 * boîtier, volume de données 4G, portée de la caméra de veille, mât pas d'aplomb. Rien n'est mesuré : chaque ligne dit
 * ce qu'il faudra vérifier sur table.   HYP='{"vent":[80,110]}' pour changer une hypothèse.
 */
import { CAPTEUR_GS, CAPTEUR_OV9281, SURFACE_FRELON, angleParPoint, champDeg, contraste, optique, portee, precision } from '../src/calc/stereo';

const HYP = {
  // consommation en marche, côté 5 V (W)
  conso: { 'Raspberry Pi 5 en traitement': 6, '4 caméras et carte de synchronisation': 1.5, "caméras d'appât et de veille": 0.6, 'modem 4G (150 mA en moyenne)': 0.75, 'récepteur de tags, codeur, capteurs': 0.15 } as Record<string, number>,
  convertisseur: 0.9,                 // rendement du convertisseur 12 V → 5 V
  arret: { 'régulateur solaire (20 mA)': 0.25, 'convertisseur à vide': 0.1, 'Raspberry arrêté, horloge': 0.02 } as Record<string, number>,
  heuresMarche: 13, pointagesJour: 400, moteurW: 12,
  // tête tournante : masse (kg) et rayon de giration (m) de chaque pièce
  tete: { 'barre de 1 m': [0.6, 1 / Math.sqrt(12)], '2 caméras grand champ à 0,25 m': [0.12, 0.25], '2 caméras longue focale à 0,45 m': [0.18, 0.45], 'boîtier (Raspberry, modem)': [1.2, 0.08], "haut du mât, appât, caméra d'appât": [0.8, 0.03] } as Record<string, number[]>,
  reducteur: 26.85, rendementReducteur: 0.8, coupleCranNm: 0.02, pas: 200, micropas: 16,
  rapide: [240, 600], lent: [60, 60],   // vitesse (°/s) et accélération (°/s²) en sortie
  dissymetrie: [0.01, 0.3],           // surface au vent non équilibrée (m²) et son bras de levier (m)
  // vent
  vent: [60, 100, 130],               // km/h
  panneau: [1.19, 0.54, 40],          // largeur, hauteur (m), inclinaison (°)
  cpPanneau: 1.5, teteM2: 0.07, cxTete: 1.2, hauteurPousseeM: 0.6, masseMatKg: 8, rayonPiedsM: 0.5,
  // câble 12 V entre la batterie et le mât
  cable: { longueursM: [5, 10], sectionsMm2: [1.5, 2.5], courantsA: [0.9, 3] },
  // boîtier
  boitier: [0.2, 0.15, 0.075], echangeWm2K: 9, dissipeW: 8, soleilWm2: 1000, absorption: { blanc: 0.3, sombre: 0.9 } as Record<string, number>, airC: 35, processeurAuDessusC: 25,
  // données 4G
  battementMin: 15, appelKo: 6, appelGardeKo: 0.6, alertesJour: 4, vignetteKo: 20, resumeKo: 20, joursMois: 30, moisSaison: 9,
  // caméra de veille : fish-eye de 5 Mpx (points de 1,4 µm, focale 1 mm) ou caméra du kit (OV9281) avec un fish-eye de 0,9 mm
  veille: { '5 Mpx, 1,0 mm': [1.4, 1.0], 'OV9281, 0,9 mm': [3, 0.9] } as Record<string, number[]>,
  aplombDeg: [0.2, 1], siteDeg: 15,
  // résolution : frelon de 28 mm de long, vitesse en travers 5 m/s, point de peinture de 3 mm
  frelonMm: 28, traversMs: 5, pointMm: 3, distancesM: [5, 10, 20, 50, 100],
  appat: { largeurPx: 4608, champDeg: 66, distancesM: [0.2, 0.3, 0.5] },   // Camera Module 3, objectif standard
  // pistes d'amélioration : marque rétro-réfléchissante éclairée par un éclair infrarouge à 850 nm, à côté de l'objectif
  retro: { ledW: 3, demiAngleDeg: 10, poseMs: 0.2, bandeNm: 40, transmission: 0.7, qe: 0.2, lectureE: 8, seuil: 6,
    coefficients: { 'tissu à billes': 100, 'film à microprismes': 500 } as Record<string, number>,          // W/sr par W/m² et par m²
    marquesMm2: { 'pastille de 3 mm': 7.07, 'bande de 8 × 4 mm': 32 } as Record<string, number>,
    fonds: { 'ciel clair': 0.01, 'feuillage au soleil': 0.1 } as Record<string, number> },                  // W/m²/sr/nm à 850 nm
  ...JSON.parse(process.env.HYP ?? '{}'),
};
const R = Math.PI / 180, f1 = (x: number) => x.toFixed(1), f2 = (x: number) => x.toFixed(2);
const somme = (o: Record<string, number>) => Object.values(o).reduce((a, b) => a + b, 0);
const titre = (t: string) => console.log(`\n--- ${t} ---`);

titre('1. Consommation');
for (const [k, v] of Object.entries(HYP.conso)) console.log(`  ${k} : ${v} W`);
const sous5V = somme(HYP.conso), plateauWh = (HYP.pointagesJour * 2 * HYP.moteurW) / 3600;
const marcheW = sous5V / HYP.convertisseur + plateauWh / HYP.heuresMarche;
console.log(`  total côté 5 V : ${f1(sous5V)} W ; côté batterie (convertisseur à ${HYP.convertisseur * 100} %) : ${f1(sous5V / HYP.convertisseur)} W`);
console.log(`  plateau : ${HYP.pointagesJour} pointages de 2 s à ${HYP.moteurW} W = ${f1(plateauWh)} Wh par jour, soit ${f2(plateauWh / HYP.heuresMarche)} W en moyenne`);
console.log(`  en marche : ${f1(marcheW)} W (la simulation d'énergie prend 11 W) ; à l'arrêt : ${f2(somme(HYP.arret))} W (elle prend 0,35 W)`);
console.log(`  par jour à ${HYP.heuresMarche} h de marche : ${Math.round(marcheW * HYP.heuresMarche + somme(HYP.arret) * (24 - HYP.heuresMarche))} Wh`);

titre('2. Plateau tournant');
let inertie = 0, masse = 0;
for (const [, [m, r]] of Object.entries(HYP.tete) as [string, number[]][]) { inertie += m * r * r; masse += m; }
console.log(`  tête tournante : ${f1(masse)} kg, inertie ${f2(inertie)} kg·m² autour de l'axe`);
const duree = (angle: number, [v, a]: number[]) => (angle < (v * v) / a ? 2 * Math.sqrt(angle / a) : angle / v + v / a);
for (const [nom, reg] of [['rapide (pointage à la volée)', HYP.rapide], ['lent (pré-pointage)', HYP.lent]] as [string, number[]][]) {
  const couple = inertie * reg[1] * R, moteur = couple / (HYP.reducteur * HYP.rendementReducteur);
  console.log(`  ${nom} : ${reg[0]} °/s, ${reg[1]} °/s² → 30° en ${f1(duree(30, reg))} s, 90° en ${f1(duree(90, reg))} s, 180° en ${f1(duree(180, reg))} s, 350° en ${f1(duree(350, reg))} s ; couple ${f2(couple)} N·m en sortie, ${(moteur * 1000).toFixed(0)} mN·m au moteur, moteur à ${Math.round((reg[0] / 6) * HYP.reducteur)} tr/min`);
}
console.log(`  finesse : ${(360 / (HYP.pas * HYP.micropas * HYP.reducteur)).toFixed(4)}° par micropas (le jeu du réducteur, de l'ordre du degré, compte bien plus : d'où le codeur sur l'axe)`);
const tenue = HYP.coupleCranNm * HYP.reducteur;
console.log(`  tenue moteur coupé : ${f2(tenue)} N·m (couple de cran × réduction, hors frottements)`);
for (const v of HYP.vent.slice(0, 2)) { const q = 0.5 * 1.225 * (v / 3.6) ** 2; console.log(`  vent de ${v} km/h sur ${HYP.dissymetrie[0]} m² mal équilibré à ${HYP.dissymetrie[1]} m : ${f2(q * HYP.dissymetrie[0] * 1.2 * HYP.dissymetrie[1])} N·m`); }

titre('3. Vent');
const [pl, ph, pi] = HYP.panneau, surface = pl * ph;
for (const v of HYP.vent) {
  const q = 0.5 * 1.225 * (v / 3.6) ** 2, fn = q * surface * HYP.cpPanneau, leve = fn * Math.cos(pi * R), pousse = fn * Math.sin(pi * R);
  const fTete = q * HYP.teteM2 * HYP.cxTete, moment = fTete * HYP.hauteurPousseeM, retenue = HYP.masseMatKg * 9.81 * HYP.rayonPiedsM / 2;
  console.log(`  ${v} km/h (${Math.round(q)} Pa) : panneau de ${f2(surface)} m² → ${Math.round(fn)} N, dont ${Math.round(leve)} N vers le haut (${Math.round(leve / 9.81)} kg) et ${Math.round(pousse)} N à l'horizontale ; mât → ${Math.round(fTete)} N, ${f1(moment)} N·m pour ${f1(retenue)} N·m de retenue sans piquets`);
}

titre('4. Câble 12 V (aller et retour, cuivre)');
for (const L of HYP.cable.longueursM) for (const s of HYP.cable.sectionsMm2) {
  const r = (0.0175 * 2 * L) / s;
  console.log(`  ${L} m en ${s} mm² : ${f2(r)} Ω → ${HYP.cable.courantsA.map((i: number) => `${f2(r * i)} V à ${i} A`).join(', ')}`);
}

titre('5. Chaleur du boîtier');
const [bx, by, bz] = HYP.boitier, peau = 2 * (bx * by + bx * bz + by * bz), dT = HYP.dissipeW / (peau * HYP.echangeWm2K);
console.log(`  boîtier de ${bx * 1000} × ${by * 1000} × ${bz * 1000} mm (${f2(peau)} m²), ${HYP.dissipeW} W dedans : +${f1(dT)} °C à l'ombre`);
for (const [nom, a] of Object.entries(HYP.absorption) as [string, number][]) {
  const soleil = (HYP.soleilWm2 * a * bx * by) / (peau * HYP.echangeWm2K);
  console.log(`  en plein soleil, boîtier ${nom} : +${f1(dT + soleil)} °C → boîtier à ${Math.round(HYP.airC + dT + soleil)} °C par ${HYP.airC} °C, processeur vers ${Math.round(HYP.airC + dT + soleil + HYP.processeurAuDessusC)} °C`);
}
console.log(`  à l'ombre d'une plaque : boîtier à ${Math.round(HYP.airC + dT)} °C, processeur vers ${Math.round(HYP.airC + dT + HYP.processeurAuDessusC)} °C (il se bride à 80-85 °C)`);

titre('6. Données 4G');
const battements = (HYP.heuresMarche * 60) / HYP.battementMin;
for (const [nom, ko] of [['un appel chiffré neuf à chaque fois', HYP.appelKo], ['connexion gardée ouverte', HYP.appelGardeKo]] as [string, number][]) {
  const jour = battements * ko + HYP.alertesJour * HYP.vignetteKo + HYP.resumeKo, mois = (jour * HYP.joursMois) / 1000;
  console.log(`  ${nom} : ${Math.round(battements)} battements × ${ko} ko + ${HYP.alertesJour} alertes avec vignette de ${HYP.vignetteKo} ko + résumé de ${HYP.resumeKo} ko = ${Math.round(jour)} ko par jour, ${f1(mois)} Mo par mois, ${Math.round(mois * HYP.moisSaison)} Mo par saison`);
}

titre('7. Caméra de veille (fish-eye vers le zénith) : distance de repérage sur fond de ciel');
for (const [nom, [pixel, focale]] of Object.entries(HYP.veille) as [string, number[]][]) {
  const o = optique(focale, { pixelUm: pixel, largeurPx: 1, hauteurPx: 1 });
  console.log(`  ${nom} : frelon de dos ${Math.round(portee(o, SURFACE_FRELON.face))} m, de profil ${Math.round(portee(o, SURFACE_FRELON.profil))} m (même seuil de contraste que pour la barre ; un fish-eye fera moins bien)`);
}
const large = optique(2.8, CAPTEUR_OV9281), long = optique(12, CAPTEUR_OV9281);
console.log(`  rappel de la barre : grand champ ${f1(champDeg(large).l)}° → ${Math.round(portee(large, SURFACE_FRELON.face))} à ${Math.round(portee(large, SURFACE_FRELON.profil))} m ; longue focale ${f1(champDeg(long).l)}° → ${Math.round(portee(long, SURFACE_FRELON.face))} à ${Math.round(portee(long, SURFACE_FRELON.profil))} m`);

titre("8. Mât pas d'aplomb");
for (const a of HYP.aplombDeg) console.log(`  axe penché de ${a}° : jusqu'à ${f2(a * Math.tan(HYP.siteDeg * R))}° d'erreur de cap pour un frelon vu à ${HYP.siteDeg}° au-dessus de l'horizon`);

titre('9. Résolution des caméras');
for (const [nom, focale, base] of [['grand champ 2,8 mm', 2.8, 0.5], ['longue focale 12 mm', 12, 0.9]] as [string, number, number][]) {
  const o = optique(focale, CAPTEUR_OV9281), k = angleParPoint(o), banc = { opt: o, baseM: base, azimutDeg: 0, siteDeg: 0 };
  console.log(`  ${nom} : ${f2(k * 1000)} mrad par point, champ ${f1(champDeg(o).l)}° × ${f1(champDeg(o).h)}°, frelon repéré jusqu'à ${Math.round(portee(o, SURFACE_FRELON.face))} m (de dos) à ${Math.round(portee(o, SURFACE_FRELON.profil))} m (de profil)`);
  for (const d of HYP.distancesM) {
    const pied = k * d * 1000;
    console.log(`    à ${String(d).padStart(3)} m : un point couvre ${f1(pied)} mm, le frelon fait ${f1(HYP.frelonMm / pied)} points de long, contraste ${Math.round(100 * contraste(o, d, SURFACE_FRELON.face))} à ${Math.round(100 * contraste(o, d, SURFACE_FRELON.profil))} %, profondeur à ${f2(precision(banc, d, 0.3).profondeurM)} m près, pose de ${f2(pied / HYP.traversMs)} ms pour un point de filé`);
  }
}
const { largeurPx, champDeg: champAppat, distancesM: dAppat } = HYP.appat;
for (const d of dAppat) { const pxMm = largeurPx / (2 * d * 1000 * Math.tan((champAppat / 2) * R)); console.log(`  caméra d'appât à ${d * 100} cm : ${f1(pxMm)} points par mm, point de peinture de ${HYP.pointMm} mm sur ${Math.round(pxMm * HYP.pointMm)} points, frelon sur ${Math.round(pxMm * HYP.frelonMm)} points`); }

titre("10. Pistes d'amélioration");
console.log('  a) téléobjectif sur caméra Global Shutter (points de 3,45 µm), barre qui suit le frelon :');
for (const f of [16, 35, 50]) {
  const o = optique(f, CAPTEUR_GS), banc = { opt: o, baseM: 0.9, azimutDeg: 0, siteDeg: 0 };
  console.log(`     ${f} mm : champ ${f1(champDeg(o).l)}° × ${f1(champDeg(o).h)}°, frelon repéré jusqu'à ${Math.round(portee(o, SURFACE_FRELON.face))} à ${Math.round(portee(o, SURFACE_FRELON.profil))} m, profondeur à ${f1(precision(banc, 200, 0.3).profondeurM)} m près à 200 m ; à 100 m un frelon à ${HYP.traversMs} m/s en travers défile à ${f1((HYP.traversMs / 100) / R)} °/s`);
}
console.log("  b) accumulation de N images le long de la trajectoire prévue (bruit ÷ √N, donc portée × N^¼) :");
console.log('     ' + [4, 9, 16].map((n) => `${n} images → portée × ${f2(n ** 0.25)}`).join(' ; '));
console.log('  c) marque rétro-réfléchissante et éclair infrarouge : distance où la marque sort du bruit');
const rt = HYP.retro, photon = 6.626e-34 * 3e8 / 850e-9, intensite = rt.ledW / (2 * Math.PI * (1 - Math.cos(rt.demiAngleDeg * R)));
for (const [nomObj, focale, ouverture] of [['longue focale 12 mm F2', 12, 2], ['grand champ 2,8 mm F2,8', 2.8, 2.8]] as [string, number, number][]) {
  const o = optique(focale, CAPTEUR_OV9281), surfObj = Math.PI * (focale / ouverture / 2000) ** 2, gain = surfObj * rt.transmission * rt.poseMs / 1000 * rt.qe / photon;
  for (const [nomFond, lum] of Object.entries(rt.fonds) as [string, number][]) {
    const fond = lum * rt.bandeNm * angleParPoint(o) ** 2 * gain, bruit = Math.sqrt(4 * 2 * (fond + rt.lectureE ** 2));
    const lignes = (Object.entries(rt.marquesMm2) as [string, number][]).flatMap(([nomM, mm2]) => (Object.entries(rt.coefficients) as [string, number][]).map(([nomC, ra]) => `${nomM} en ${nomC} ${Math.round((intensite * ra * mm2 * 1e-6 * gain / (rt.seuil * bruit)) ** 0.25)} m`));
    console.log(`     ${nomObj}, ${nomFond} (fond ${Math.round(fond)} électrons par point) : ${lignes.join(' ; ')}`);
  }
}

console.log('\nhypothèses : ' + JSON.stringify(HYP));
