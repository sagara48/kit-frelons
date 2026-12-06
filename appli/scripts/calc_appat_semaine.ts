/**
 * Appât protéiné d'une semaine : ce que le calcul peut dire (docs/ETUDE_APPAT_SEMAINE.md).   npx tsx scripts/calc_appat_semaine.ts
 * 1. Garder des portions au froid une semaine : glace nécessaire, ou énergie d'un module à effet Peltier.
 * 2. Comparer deux appâts avec les comptes de la caméra d'appât : combien de journées.
 * HYPOTHÈSES notées comme telles. Rien n'est mesuré.
 */
import { comparerAppats, joursNecessaires } from '../src/calc/comparaisonAppats';

// ---- 1. le froid ----
const FUSION = 334;                              // kJ par kg de glace
const R_AIR = 0.17;                              // m²·K/W : résistance des deux couches d'air, dehors et dedans
const boite = (nom: string, surfaceM2: number, epaisseurM: number, lambda: number, dehorsC: number, dedansC: number) => {
  const w = (surfaceM2 * (dehorsC - dedansC)) / (epaisseurM / lambda + R_AIR), kgJour = (w * 86.4) / FUSION;
  console.log(`${nom.padEnd(62)} ${w.toFixed(1).padStart(4)} W   ${kgJour.toFixed(1).padStart(4)} kg de glace par jour   ${(7 * kgJour).toFixed(0).padStart(3)} kg pour 7 jours`);
};
console.log('1. Garder des portions à 5 °C, dehors à 22 °C de moyenne (journée d\'été à l\'ombre, nuit comprise : HYPOTHÈSE)');
boite('gamelle à pains de glace (0,15 m², 1 cm de plastique, λ 0,2)', 0.15, 0.01, 0.2, 22, 5);
boite('boîte en polystyrène de 10 l (0,35 m², 5 cm, λ 0,035)', 0.35, 0.05, 0.035, 22, 5);
boite('glacière de 25 l à parois épaisses (0,6 m², 8 cm, λ 0,025)', 0.6, 0.08, 0.025, 22, 5);
console.log('Les deux pains de glace d\'une gamelle programmable font 0,2 à 0,4 kg (estimation) : deux à trois heures dehors, un peu plus avec des portions congelées.');
const peltierW = 12, jourWh = 137;
console.log(`Module à effet Peltier : ≈ ${peltierW} W en continu (HYPOTHÈSE, ordre de grandeur des gamelles réfrigérées), soit ${peltierW * 24} Wh par jour ; la station entière en consomme ${jourWh} (dossier § 3.1).`);

// ---- 2. comparer deux appâts ----
console.log('\n2. Deux appâts côte à côte, places échangées chaque jour : journées nécessaires pour le voir 8 fois sur 10');
console.log('dispersion d\'une journée à l\'autre      A attire 2 fois plus   1,5 fois plus   1,25 fois plus');
for (const [nom, s] of [['faible (0,2)', 0.2], ['moyenne (0,35) : HYPOTHÈSE de travail', 0.35], ['forte (0,5)', 0.5], ['un seul appât, un jour sur deux (0,8)', 0.8]] as [string, number][]) {
  console.log(`${nom.padEnd(38)} ${String(joursNecessaires(2, s)).padStart(8)} j ${String(joursNecessaires(1.5, s)).padStart(17)} j ${String(joursNecessaires(1.25, s)).padStart(14)} j`);
}
console.log('Dernière ligne : un seul appât à la fois, changé un jour sur deux. Le temps et la saison s\'ajoutent à la dispersion :');
console.log('c\'est pourquoi les deux appâts sont posés en même temps.');
const ex = comparerAppats([{ a: 62, b: 31, aGauche: true }, { a: 40, b: 28, aGauche: false }, { a: 75, b: 30, aGauche: true }, { a: 51, b: 33, aGauche: false }, { a: 58, b: 22, aGauche: true }, { a: 37, b: 25, aGauche: false }]);
if (ex) console.log(`\nExemple, six journées : A attire ${ex.rapport.toFixed(2)} fois plus (de ${ex.bas.toFixed(2)} à ${ex.haut.toFixed(2)}), la place de gauche ${ex.place.toFixed(2)} fois plus ; verdict : ${ex.verdict}.`);
