/**
 * Bilan d'énergie de la station de rucher sur une saison (docs/DOSSIER_STATION_RUCHER.md).
 *   npx tsx scripts/sim_station_energie.ts [nombre de saisons simulées]
 * De mars à novembre, heure par heure : un panneau, une batterie LiFePO4 12,8 V, la station qui tourne pendant les
 * heures de vol des frelons et dort la nuit. Pour chaque taille de panneau et de batterie : part des heures de vol
 * réellement observées, par mois, et jours d'arrêt.
 * Données : production mensuelle PVGIS (Lyon, plein sud, 30°, 14 % de pertes), relevée de 5 % pour un site de moyenne
 * montagne mieux ensoleillé (à refaire dans PVGIS avec les coordonnées du rucher). Tout le reste est HYPOTHÈSE à
 * mesurer : consommations, part de soleil par mois et enchaînement des jours gris, heures de vol par mois, matins de
 * gel. HYP='{"pleinW":14}' pour en changer.
 */
const HYP = {
  // production d'un panneau, en kWh par kWc et par jour (janvier à décembre) : PVGIS Lyon / 6 kWc / jours du mois
  pvgis: [1.26, 2.08, 3.23, 4.31, 4.73, 5.08, 5.11, 4.54, 3.72, 2.28, 1.36, 0.83],
  site: 1.05,               // correction pour l'emplacement : 7 400 kWh/an contre 7 045 à Lyon pour 6 kWc
  horsReseau: 0.9,          // régulateur, câbles, salissure, inclinaison imparfaite
  charge: 0.95,             // rendement de charge de la batterie
  soleil: [0.33, 0.4, 0.45, 0.48, 0.5, 0.58, 0.65, 0.62, 0.55, 0.42, 0.33, 0.3],   // part de soleil dans la journée
  persistance: 0.6,         // un jour gris en appelle un autre
  diffus: 0.1,              // un jour entièrement couvert donne 10 % d'un jour clair
  gel: [0.85, 0.88, 0.92, 0.98, 1, 1, 1, 1, 1, 0.98, 0.92, 0.85],                  // pas de charge sous 0 °C le matin
  jour: [9, 10.3, 12, 13.5, 14.9, 15.6, 15.2, 14, 12.5, 11, 9.6, 8.8],             // durée du jour à 45° nord, en heures
  vol: [0, 0, 6, 8, 11, 13, 13, 13, 11, 8, 6, 0],                                   // heures de vol des frelons par jour
  pleinW: 11,               // station en marche, vue de la batterie (Raspberry, caméras, modem, convertisseur)
  arretW: 0.35,             // station arrêtée : régulateur, convertisseur, horloge
  reveilWh: 1,              // un réveil de cinq minutes à midi les jours d'arrêt (4G)
  mini: 0.15,               // en dessous, plus rien n'est tiré de la batterie
  ...JSON.parse(process.env.HYP ?? '{}'),
};
let g = 4242;
const alea = () => { g = (g + 0x6d2b79f5) >>> 0; let t = g; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const gauss = () => Math.sqrt(-2 * Math.log(alea() + 1e-12)) * Math.cos(2 * Math.PI * alea());
const JOURS = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31], MOIS = ['jan', 'fév', 'mars', 'avr', 'mai', 'juin', 'juil', 'août', 'sept', 'oct', 'nov', 'déc'];
const SAISON = [2, 3, 4, 5, 6, 7, 8, 9, 10];        // mars à novembre

/** Part de soleil d'un jour : valeur du mois, dispersée, corrélée d'un jour au suivant. */
const partSoleil = (m: number, z: number) => 1 / (1 + Math.exp(-(Math.log(HYP.soleil[m] / (1 - HYP.soleil[m])) + 1.3 * z)));
// moyenne de (diffus + (1 − diffus) × soleil) par mois, pour que la production moyenne du mois soit celle de PVGIS
const MOY = HYP.soleil.map((_: number, m: number) => { let s = 0; for (let i = 0; i < 4000; i++) s += HYP.diffus + (1 - HYP.diffus) * partSoleil(m, gauss()); return s / 4000; });

type Regle = 'tout' | 'selon batterie';
type Bilan = { vues: number[]; possibles: number[]; arrets: number; pireJours: number; plusBas: number };
/** Une saison. Règle « selon batterie » : au-dessus de 50 % tout le créneau de vol ; entre 25 et 50 % les heures du
 *  milieu (60 % du créneau) ; en dessous de 25 % arrêt, avec un réveil à midi, jusqu'au retour à 35 %. */
function saison(panneauW: number, batterieAh: number, regle: Regle): Bilan {
  const cap = batterieAh * 12.8, b: Bilan = { vues: MOIS.map(() => 0), possibles: MOIS.map(() => 0), arrets: 0, pireJours: 0, plusBas: 1 };
  let wh = cap * 0.8, z = gauss(), enArret = false, suite = 0;
  for (const m of SAISON) for (let j = 0; j < JOURS[m]; j++) {
    z = HYP.persistance * z + Math.sqrt(1 - HYP.persistance ** 2) * gauss();
    const prodJour = panneauW * HYP.pvgis[m] * HYP.site * HYP.horsReseau * HYP.gel[m] * (HYP.diffus + (1 - HYP.diffus) * partSoleil(m, z)) / MOY[m];
    const L = HYP.jour[m], lever = 13.5 - L / 2, V = HYP.vol[m];
    const soc = wh / cap;
    if (regle === 'selon batterie') { if (soc < 0.25) enArret = true; else if (soc > 0.35) enArret = false; }
    const creneau = regle === 'tout' ? V : enArret ? 0 : soc < 0.5 ? 0.6 * V : V, debut = 14 - creneau / 2;
    let vuesJour = 0;
    for (let h = 0; h < 24; h++) {
      // production de l'heure : demi-sinusoïde entre le lever et le coucher
      const a = Math.max(lever, h), c = Math.min(lever + L, h + 1);
      const prod = c > a ? prodJour * (Math.cos(Math.PI * (a - lever) / L) - Math.cos(Math.PI * (c - lever) / L)) / 2 : 0;
      const marche = Math.max(0, Math.min(debut + creneau, h + 1) - Math.max(debut, h));        // part de l'heure en marche
      let conso = marche * HYP.pleinW + (1 - marche) * HYP.arretW + (creneau === 0 && h === 12 ? HYP.reveilWh : 0);
      let vu = marche;
      if (wh + prod * HYP.charge - conso < cap * HYP.mini) { vu = 0; conso = Math.min(HYP.arretW, Math.max(0, wh - cap * 0.02)); }   // batterie vide : coupure
      wh = Math.min(cap, wh + prod * HYP.charge - conso);
      vuesJour += vu;
    }
    b.vues[m] += vuesJour; b.possibles[m] += V; b.plusBas = Math.min(b.plusBas, wh / cap);
    if (V > 0 && vuesJour < 0.05 * V) { b.arrets++; suite++; b.pireJours = Math.max(b.pireJours, suite); } else suite = 0;
  }
  return b;
}

const N = Number(process.argv[2] ?? 300);
const pct = (v: number[], p: number) => { const s = [...v].sort((a, b) => a - b); return s[Math.min(s.length - 1, Math.floor(s.length * p))]; };
const somme = (v: number[]) => v.reduce((a, b) => a + b, 0);
console.log(`--- énergie par jour, moyenne du mois (Wh) : consommation de la station, production pour 100 W de panneau ---`);
console.log(SAISON.map((m) => `${MOIS[m]} ${Math.round(HYP.vol[m] * HYP.pleinW + (24 - HYP.vol[m]) * HYP.arretW)} / ${Math.round(100 * HYP.pvgis[m] * HYP.site * HYP.horsReseau * HYP.gel[m])}`).join(' ; '));
for (const regle of ['tout', 'selon batterie'] as Regle[]) {
  console.log(`\n--- ${N} saisons de mars à novembre, règle « ${regle} » : heures de vol observées (saison ; sept ; oct ; nov), jours d'arrêt par saison (moyenne ; 1 saison sur 10), plus longue suite ---`);
  for (const panneau of [50, 80, 100, 150]) for (const ah of [20, 30, 50]) {
    g = 4242 + panneau * 131 + ah;
    const r = Array.from({ length: N }, () => saison(panneau, ah, regle));
    const part = (ms: number[]) => (100 * somme(r.map((x) => somme(ms.map((m) => x.vues[m])))) / somme(r.map((x) => somme(ms.map((m) => x.possibles[m]))))).toFixed(1);
    console.log(`${String(panneau).padStart(3)} W, ${ah} Ah : ${part(SAISON)} % ; ${part([8])} % ; ${part([9])} % ; ${part([10])} % ; arrêts ${(somme(r.map((x) => x.arrets)) / N).toFixed(1)} j ; ${pct(r.map((x) => x.arrets), 0.9)} j ; suite ${pct(r.map((x) => x.pireJours), 0.9)} j ; batterie au plus bas ${Math.round(100 * pct(r.map((x) => x.plusBas), 0.1))} %`);
  }
}
console.log('\nhypothèses : ' + JSON.stringify(HYP));
