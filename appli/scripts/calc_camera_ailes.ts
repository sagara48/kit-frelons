/**
 * Caméra au rythme des ailes : est-ce viable pour voir le frelon devant des arbres ? (docs/ETUDE_CAMERA_AILES.md)
 *   npx tsx scripts/calc_camera_ailes.ts
 * L'idée : filmer vite, et ne garder dans l'image que ce qui varie à la fréquence du battement d'ailes.
 * Ce calcul compare, pour le même frelon et la même caméra, deux façons de le sortir du bruit :
 *  - l'accumulation : on additionne les images le long de la trajectoire (déjà au dossier, § pistes d'amélioration) ;
 *  - le battement : on cherche dans la même suite d'images une variation périodique.
 * Données : capteur OV9281 (cadences Arducam), fréquences de battement (publications, voir le document).
 * HYPOTHÈSES, notées HYP : part de la lumière qui bat, reflets des ailes, clartés du frelon et du feuillage.
 * Une simulation courte vérifie les deux formules (suite de valeurs bruitées, détection à fausse alarme égale).
 */
import * as ST from '../src/calc/stereo';

const HYP = {
  bruit: 0.015,            // bruit d'un point de l'image, par image, en part du fond (dossier : 1,5 %)
  // part de la lumière du corps qui varie au rythme des ailes, sur fond de ciel : les ailes, transparentes, cachent
  // peu de lumière ; d'après leur surface (≈ 300 mm², estimation), leur opacité (≈ 20 %) et le corps (63 à 130 mm²)
  bat: 0.2, batBas: 0.1, batHaut: 0.35,
  poseMs: 3,               // durée de pose
  cases: 20,               // fréquences indépendantes essayées par la recherche du battement (bande du frelon, phase inconnue)
  // clartés vues par le capteur (part de lumière renvoyée), sans filtre (proche infrarouge compris) puis avec un filtre
  // qui coupe l'infrarouge : le feuillage est sombre dans le visible et clair dans l'infrarouge
  corps: { sansFiltre: 0.14, visible: 0.10 }, feuillage: { sansFiltre: 0.20, visible: 0.06 },
  soleilSurOmbre: 7,       // éclairement au soleil / à l'ombre
  // reflet d'une aile : part renvoyée comme un miroir, demi-angle sur lequel ce reflet s'étale (aile ni plane ni lisse),
  // surface qui brille en même temps, durée de l'éclair, part des vols où la géométrie le permet
  miroir: 0.08, etalementDeg: 10, surfaceMm2: 75, eclairMs: 0.25, volsAvecEclairs: 0.3,
  ...JSON.parse(process.env.HYP ?? '{}'),
};
const f1 = (x: number, n = 1) => x.toFixed(n);
const LONG = ST.optique(12, ST.CAPTEUR_OV9281);                       // paire longue du kit : 12 mm
const DOS = ST.SURFACE_FRELON.face + 0.14 * ST.SURFACE_FRELON.profil;  // frelon qui s'éloigne, vu d'en dessous (63 mm²)

// ---- 1. cadences et repliement ----
console.log('1. Cadences du capteur OV9281 et fréquence apparente du battement (une caméra ne voit que jusqu\'à la moitié de sa cadence)');
console.log('mode                                  cadence   voit jusqu\'à   frelon asiatique 100-125 Hz   frelon européen 110 Hz   abeille 210-240 Hz');
const apparente = (f: number, fps: number) => { const r = f % fps; return Math.min(r, fps - r); };
const plage = (a: number, b: number, fps: number) => { const v = [a, (a + b) / 2, b].map((f) => apparente(f, fps)); return `${f1(Math.min(...v), 0)} à ${f1(Math.max(...v), 0)} Hz`; };
const MODES: [string, number, number][] = [['les 4 caméras synchronisées (carte du kit)', 45, 1], ['une caméra seule, USB', 120, 1], ['une caméra seule, 1280 × 800', 143, 1], ['une caméra seule, 640 × 400', 309, 2]];
for (const [nom, fps] of MODES) console.log(`${nom.padEnd(44)} ${String(fps).padStart(3)} /s   ${f1(fps / 2, 0).padStart(5)} Hz      ${plage(100, 125, fps).padEnd(28)} ${(f1(apparente(110, fps), 0) + ' Hz').padEnd(23)}  ${plage(210, 240, fps)}`);
console.log('Sous 20 Hz environ, le battement se confond avec ce qui bouge dans le paysage (feuilles, herbes). Seul le mode à 309 images');
console.log('par seconde voit le frelon à sa vraie fréquence ; une abeille y apparaît de 69 à 99 Hz : la fréquence seule ne suffit pas à trier.');

// ---- 2. les deux façons de sortir le frelon du bruit ----
const sinc = (x: number) => (x === 0 ? 1 : Math.sin(x) / x);
const pose = (fHz: number) => Math.abs(sinc(Math.PI * fHz * HYP.poseMs / 1000));       // la pose moyenne le battement
/** Contraste du corps (part du fond) qu'il faut pour le voir 1 fois sur 2 avec N images, à 5 fois le bruit pour une image. */
const seuilAccumulation = (N: number) => (5 * HYP.bruit) / Math.sqrt(N);
/** Même fausse alarme pour la recherche d'un battement parmi `cases` fréquences : la puissance d'une case, rapportée
 *  au bruit, suit une loi exponentielle ; amplitude vue 1 fois sur 2 = 2 σ √(T / N). */
const T = Math.log(HYP.cases / 2.87e-7);                                               // 2,87e-7 : probabilité de dépasser 5 σ
const seuilBattement = (N: number, bat: number) => (2 * HYP.bruit * Math.sqrt(T / N)) / (bat * pose(112));
const rapport = (bat: number) => seuilBattement(100, bat) / seuilAccumulation(100);
console.log(`\n2. Le même frelon, les mêmes images : accumulation ou battement ? (pose de ${HYP.poseMs} ms : elle laisse ${Math.round(100 * pose(112))} % d'un battement à 112 Hz)`);
console.log(`Si ${Math.round(100 * HYP.bat)} % de la lumière du corps bat (HYP ; de ${Math.round(100 * HYP.batBas)} à ${Math.round(100 * HYP.batHaut)} %) : le battement demande un frelon ${f1(rapport(HYP.bat))} fois plus contrasté que l'accumulation`);
console.log(`(de ${f1(rapport(HYP.batHaut))} à ${f1(rapport(HYP.batBas))} fois), donc ${Math.round(rapport(HYP.bat) ** 2)} fois plus d'images à distance égale (de ${Math.round(rapport(HYP.batHaut) ** 2)} à ${Math.round(rapport(HYP.batBas) ** 2)}), ou une portée divisée par ${f1(Math.sqrt(rapport(HYP.bat)))}.`);

// vérification par simulation : suites de N valeurs, bruit gaussien, avec ou sans frelon
{
  let g = 20261206;
  const alea = () => { g = (g + 0x6d2b79f5) >>> 0; let t = g; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
  const gauss = () => Math.sqrt(-2 * Math.log(alea() + 1e-12)) * Math.cos(2 * Math.PI * alea());
  const N = 128, fps = 309, essais = 4000, freqs = Array.from({ length: 51 }, (_, k) => 100 + 0.5 * k);
  const vu = (contraste: number, bat: number) => {
    let acc = 0, btm = 0;
    for (let e = 0; e < essais; e++) {
      const fHz = 100 + 25 * alea(), ph = 2 * Math.PI * alea(), x = new Float64Array(N);
      let s = 0;
      for (let i = 0; i < N; i++) { x[i] = contraste * (1 + bat * pose(fHz) * Math.cos(2 * Math.PI * fHz * i / fps + ph)) + HYP.bruit * gauss(); s += x[i]; }
      if (s / N >= seuilAccumulation(N)) acc++;
      let pmax = 0;
      for (const f of freqs) { let c = 0, q = 0; for (let i = 0; i < N; i++) { const a = 2 * Math.PI * f * i / fps; c += (x[i] - s / N) * Math.cos(a); q += (x[i] - s / N) * Math.sin(a); } pmax = Math.max(pmax, (c * c + q * q) / (N * HYP.bruit * HYP.bruit)); }
      if (pmax >= T) btm++;
    }
    return [acc / essais, btm / essais];
  };
  const c0 = seuilAccumulation(N), [a1, b1] = vu(c0, HYP.bat), [, b2] = vu(seuilBattement(N, HYP.bat), HYP.bat);
  console.log(`Simulation (${N} images à ${fps} par seconde, ${essais} essais) : au contraste où l'accumulation voit le frelon ${Math.round(100 * a1)} fois sur 100, le battement le voit ${f1(100 * b1)} fois sur 100 ;`);
  console.log(`il lui faut un contraste ${f1(seuilBattement(N, HYP.bat) / c0)} fois plus fort pour le voir ${Math.round(100 * b2)} fois sur 100.`);
}
console.log(`Le battement ne l'emporterait que si le paysage qui bouge gênait l'accumulation ${f1(rapport(HYP.bat), 0)} fois plus que le bruit du capteur`);
console.log('(au-dessus de 60 Hz, feuilles et herbes ne gênent plus). Rien ne dit que ce soit le cas : c\'est la seule question que l\'essai doit trancher.');

// ---- 3. portées ----
console.log(`\n3. Portée sur fond de ciel, frelon qui s'éloigne (${Math.round(DOS)} mm²), objectif de 12 mm ; le frelon suivi une demi-seconde`);
console.log('                                                   images    accumulation   battement');
const porteeAcc = (N: number, binning = 1) => ST.portee(LONG, DOS, seuilAccumulation(N) * binning);
// 640 × 400 : quatre points n'en font qu'un (le frelon y pèse 4 fois moins, le bruit 2 fois moins : contraste utile ÷ 2)
const porteeBat = (N: number, binning = 1) => ST.portee(LONG, DOS, seuilBattement(N, HYP.bat) * binning);
console.log(`une image des caméras synchronisées (dossier)          1      ${f1(porteeAcc(1), 0).padStart(4)} m          —`);
for (const [nom, fps, bin] of MODES) {
  const N = Math.round(fps / 2), visible = fps >= 250;
  console.log(`${nom.padEnd(50)} ${String(N).padStart(4)}      ${f1(porteeAcc(N, bin), 0).padStart(4)} m       ${visible ? f1(porteeBat(N, bin), 0).padStart(4) + ' m' : fps > 130 ? f1(porteeBat(N, bin), 0).padStart(4) + ' m (fréquence repliée)' : '   — (battement replié sous 25 Hz)'}`);
}
console.log('Le battement porte moins loin que la simple accumulation dans tous les cas, et moins loin qu\'une seule image quand la caméra est seule à pleine définition.');

// ---- 4. combien de temps le frelon reste sur le même point de l'image ----
console.log('\n4. Images pendant lesquelles le frelon reste sur le même point de l\'image (le battement se cherche point par point, sauf à suivre déjà le frelon)');
console.log('distance   en travers à 5 m/s           en s\'éloignant, 10° hors de l\'axe (0,9 m/s en travers)');
for (const d of [20, 40, 60, 100]) {
  const cote = ST.angleParPoint(LONG) * d * 2;              // m, flou compris (deux points)
  const n = (v: number, fps: number, bin: number) => f1((cote * bin / v) * fps, 1);
  console.log(`${String(d).padStart(5)} m    ${n(5, 309, 2).padStart(4)} images à 309 /s (${f1(2000 * cote / 5, 0)} ms)      ${n(0.87, 309, 2).padStart(5)} images à 309 /s (${f1(2000 * cote / 0.87, 0)} ms) ; un battement dure 9 ms`);
}
console.log('En travers, le frelon ne reste sur un point que le temps d\'un ou deux battements : trop peu pour y reconnaître une fréquence.');
console.log('Il faut d\'abord le suivre d\'un point à l\'autre, donc déjà le voir.');

// ---- 5. ce qui aide vraiment devant des arbres : l'éclairage ----
console.log('\n5. Contraste du frelon selon l\'éclairage, à surface égale (ciel = 1 ; HYP sur les clartés) — et portée correspondante');
console.log('situation                                                   sans filtre        avec filtre anti-infrarouge');
const K = (corps: number, fond: number, eclCorps: number, eclFond: number) => (corps * eclCorps) / (fond * eclFond) - 1;
const lig = (nom: string, kS: number, kV: number) => console.log(`${nom.padEnd(58)} ${(kS >= 0 ? '+' : '−') + f1(Math.abs(kS))}  (portée × ${f1(Math.sqrt(Math.abs(kS)))})   ${(kV >= 0 ? '+' : '−') + f1(Math.abs(kV))}  (portée × ${f1(Math.sqrt(Math.abs(kV)))})`);
lig('frelon sur le ciel (sombre sur clair)', -1, -1);
lig('soleil dans le dos de la caméra, fond à l\'ombre', K(HYP.corps.sansFiltre, HYP.feuillage.sansFiltre, HYP.soleilSurOmbre, 1), K(HYP.corps.visible, HYP.feuillage.visible, HYP.soleilSurOmbre, 1));
lig('soleil dans le dos, feuillage au soleil', K(HYP.corps.sansFiltre, HYP.feuillage.sansFiltre, 1, 1), K(HYP.corps.visible, HYP.feuillage.visible, 1, 1));
lig('contre-jour ou temps couvert, fond à l\'ombre', K(HYP.corps.sansFiltre, HYP.feuillage.sansFiltre, 1, 1), K(HYP.corps.visible, HYP.feuillage.visible, 1, 1));
console.log('+ : frelon plus clair que le fond ; − : plus sombre. Frelon et fond sous le même éclairage : contraste faible, de signe incertain.');
console.log('Les feuilles qui bougent ne sont pas comptées : c\'est un plafond.');

// ---- 6. les éclairs des ailes ----
{
  const omega = Math.PI * (HYP.etalementDeg * Math.PI / 180) ** 2;                  // angle solide où le reflet s'étale
  const blanc = (HYP.miroir * Math.PI) / omega;                                      // clarté de l'aile pendant l'éclair, feuille blanche au soleil = 1
  const eclair = blanc * HYP.surfaceMm2, corps = HYP.corps.sansFiltre * DOS;         // mm² × clarté
  console.log(`\n6. Éclairs des ailes au soleil (HYP : ${Math.round(100 * HYP.miroir)} % renvoyés comme un miroir, étalés sur ± ${HYP.etalementDeg}°, ${HYP.surfaceMm2} mm² à la fois, ${HYP.eclairMs} ms)`);
  console.log(`Pendant l'éclair, l'aile renvoie ${f1(eclair / corps, 0)} fois la lumière du corps ; sur une pose de ${HYP.poseMs} ms qui le contient, l'image du frelon est ${f1(1 + (eclair / corps) * HYP.eclairMs / HYP.poseMs)} fois plus claire.`);
  console.log(`Étalé sur ± 5° : ${f1(1 + 4 * (eclair / corps) * HYP.eclairMs / 2 / HYP.poseMs)} fois ; sur ± 20° : ${f1(1 + (eclair / corps) / 4 * HYP.eclairMs * 2 / HYP.poseMs)} fois. Et seulement quand le soleil, l'aile et la caméra s'alignent : ${Math.round(100 * HYP.volsAvecEclairs)} % des vols (HYP, sans mesure).`);
}

// ---- 7. lire la fréquence d'un frelon déjà suivi ----
console.log('\n7. Lire la fréquence du battement sur un frelon déjà suivi (caméra seule à 309 images par seconde)');
for (const d of [20, 40, 60]) {
  const c = ST.contraste(LONG, d, DOS) / 2, N = Math.ceil((2 * HYP.bruit / (c * HYP.bat * pose(112))) ** 2 * T);
  console.log(`à ${d} m : ${N} images, soit ${f1(N / 309, 1)} s de suivi`);
}
console.log('Possible de près, mais l\'espèce est déjà connue par la caméra d\'appât, et le point suivi est le frelon qui vient d\'en partir.');
