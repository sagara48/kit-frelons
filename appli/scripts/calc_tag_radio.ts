/**
 * Alimentation et portée radio du tag V4.2 (docs/ETUDE_RADIO_TAG.md).
 *   npx tsx scripts/calc_tag_radio.ts
 * 1. Tension du tag pendant chaque sorte d'événement radio : la pile ML414H (600 Ω) ne fournit presque rien sur le
 *    moment, ce sont les condensateurs C20 et C6 qui paient la rafale, puis la pile les recharge.
 * 2. Consommation moyenne et autonomie, avec les courants de la fiche technique (la carte n'a pas l'inductance du
 *    convertisseur de la puce : tout passe par le régulateur linéaire, deux fois plus gourmand).
 * 3. Portée : ce que gagne chaque levier (écoute à bande étroite, antenne), en dB et en distance.
 * Rien n'est mesuré. Courants, pile et sensibilités : fiches techniques (sources dans le document). Le reste est
 * SUPPOSÉ (HYP) et se change sans toucher au fichier :   HYP='{"reste":{"sous 3 V (supposé)":[0.5,0.7]}}'
 */
import { CONSO_ESTIMEE, autonomieH } from '../src/calc/autonomie';

const HYP = {
  // pile ML414H : résistance interne et capacité de la fiche ; tensions à vide étudiées et puissance que le firmware
  // choisit à cette tension (tag_pile_pct : +8 dBm à partir de 50 % = 2,75 V, +4 dBm à partir de 16 % = 2,58 V, sinon 0)
  pile: { rOhm: 600, mAh: 1, etats: [[3.0, 8], [2.75, 8], [2.6, 4], [2.5, 0]] as [number, number][] },
  condosUf: [47, 4.7],                // C20 (0603, 6,3 V) et C6 (0402)
  // part de la valeur marquée qui reste sous tension continue : à lire sur la courbe du fabricant (SUPPOSÉ ici)
  reste: { 'valeur marquée': [1, 1], 'sous 3 V (supposé)': [0.4, 0.7] } as Record<string, number[]>,
  vMin: 1.7,                          // tension minimale de la puce
  // courants à 3 V (mA) : [régulateur linéaire, avec convertisseur]. tx, rx, demarrageRx : fiche technique.
  tx: { 8: [30.0, 14.0], 4: [20.4, 9.4], 0: [10.4, 4.9] } as Record<number, number[]>,
  rx: [9.8, 4.7], demarrageRx: [6.8, 3.4],
  demarrageTx: [9, 4.5], cpu: [4, 2], // SUPPOSÉ : montée de l'émetteur ; processeur et quartz entre deux paquets
  veilleUa: 3,                        // entre deux événements (estimation de l'appli)
  demarrageMs: 10,                    // SUPPOSÉ : temps de processeur au réveil du tag (démarrage de Zephyr et de la pile BLE)
  // durées (ms) SUPPOSÉES autour des paquets : réveil, montée de la radio, saut de canal, attente du paquet auxiliaire
  avant: 0.5, montee: 0.14, entreCanaux: 0.35, attenteAux: 1.0, apres: 0.3, retournement: 0.15, fenetreApres: 0.25,
  // firmware 5.0.1 : rythmes (s)
  fw5: { trame: 0.5, codeeTous: 10, ecoute: [0.03, 2], ecouteCodee: [0.06, 8] },
  // firmware d'essai (firmware/tag_essai) : par cycle de 500 ms, 3 trames d'un seul canal et 1 rafale de porteuse
  prop: { tramesParS: 6, rafaleMs: 0.25, rafalesParS: 2 },
  heuresNuit: 11, nuitS: 15,
  // portée
  sens: { '1M': -95, codee: -103 },   // dBm, fiche technique de la puce
  preampliDb: 3,                      // SUPPOSÉ : ce que le préampli des récepteurs gagne sur ces chiffres
  // Seuils de l'écoute à bande étroite : mesurés sur des signaux de synthèse par outils/bande_etroite/simuler.py
  // (9 rafales de 0,25 ms sur 10 retrouvées, récepteur de 4 dB de facteur de bruit) : -117 dBm pour une rafale seule,
  // -122 dBm quand 6 rafales concordantes en 6 s confirment le tag. bruitDb : facteur de bruit du récepteur visé.
  etroite: { bruitDb: 4, simuleDbm: { seule: -117, cumul: -122 }, rafalesMs: [0.25, 0.5, 1, 2] },
  antennes: { 'antenne directive actuelle (60° d\'ouverture, supposé)': 10, 'parabole grillagée': 24 } as Record<string, number>,
  exposants: { 'vue dégagée': 2, bocage: 2.5, bois: 3.3 } as Record<string, number>,   // ceux de l'appli
  ref1mDbm: -23,                      // niveau à 1 m réglé par défaut pour le portatif dans l'appli
};
if (process.env.HYP) {
  const fusion = (a: any, b: any) => { for (const k of Object.keys(b)) if (b[k] && typeof b[k] === 'object' && !Array.isArray(b[k]) && a[k] && !Array.isArray(a[k])) fusion(a[k], b[k]); else a[k] = b[k]; };
  fusion(HYP, JSON.parse(process.env.HYP));
}

const f = (x: number, n = 0) => x.toFixed(n).replace('.', ',');
const pad = (s: string, n: number) => (s.length >= n ? s : s + ' '.repeat(n - s.length));
const padG = (s: string, n: number) => (s.length >= n ? s : ' '.repeat(n - s.length) + s);
const titre = (t: string) => console.log(`\n${t}\n${'-'.repeat(t.length)}`);

/* ---------- événements radio : suite de [durée ms, courant mA] ---------- */
type Seg = [number, number];
/** Durée (ms) d'un paquet 1M de n octets entre l'adresse d'accès et le CRC (préambule 1, adresse d'accès 4, CRC 3). */
const paquet1M = (pdu: number) => (1 + 4 + pdu + 3) * 8 / 1000;
/** Durée (ms) d'un paquet en PHY codée S8 : en-tête fixe de 376 µs, puis 64 µs par octet (PDU + CRC), 24 µs de fin. */
const paquetS8 = (pdu: number) => (376 + (pdu + 3) * 64 + 24) / 1000;
const T_COURT = paquet1M(2 + 6 + 15);            // en-tête, adresse du tag, 15 octets de données : 0,248 ms
const T_PRIM = paquetS8(2 + 1 + 1 + 2 + 3);      // ADV_EXT_IND : 1,17 ms sur chaque canal d'annonce
const T_AUX = paquetS8(2 + 1 + 1 + 6 + 2 + 15);  // AUX_ADV_IND : 2,32 ms d'un seul tenant

function evenement(m: 0 | 1, dbm: number, quoi: 'court3' | 'court1' | 'codee' | 'ecoute30' | 'ecoute60' | 'court1ecoute' | 'rafale' | 'demarrage'): Seg[] {
  const tx = HYP.tx[dbm][m], cpu = HYP.cpu[m], dTx = HYP.demarrageTx[m], rx = HYP.rx[m], dRx = HYP.demarrageRx[m];
  if (quoi === 'demarrage') return [[HYP.demarrageMs, cpu]];
  const s: Seg[] = [[HYP.avant, cpu]];
  const emet = (ms: number) => { s.push([HYP.montee, dTx], [ms, tx]); };
  if (quoi === 'court3') for (let c = 0; c < 3; c++) { emet(T_COURT); if (c < 2) s.push([HYP.entreCanaux, cpu]); }
  if (quoi === 'court1') emet(T_COURT);
  if (quoi === 'court1ecoute') { emet(T_COURT); s.push([HYP.retournement, dRx], [HYP.fenetreApres, rx]); }
  if (quoi === 'rafale') emet(HYP.prop.rafaleMs);
  if (quoi === 'codee') { for (let c = 0; c < 3; c++) { emet(T_PRIM); s.push([c < 2 ? HYP.entreCanaux : HYP.attenteAux, cpu]); } emet(T_AUX); }
  if (quoi === 'ecoute30') s.push([HYP.montee, dRx], [HYP.fw5.ecoute[0] * 1000, rx]);
  if (quoi === 'ecoute60') s.push([HYP.montee, dRx], [HYP.fw5.ecouteCodee[0] * 1000, rx]);
  s.push([HYP.apres, cpu]);
  return s;
}
const charge = (s: Seg[]) => s.reduce((q, [ms, ma]) => q + ms * ma, 0);   // µC
const duree = (s: Seg[]) => s.reduce((t, [ms]) => t + ms, 0);

/** Tension la plus basse pendant l'événement, et instant où elle passe sous vMin (ms, ou null). Départ : condensateurs à la tension de la pile. */
function creux(s: Seg[], fem: number, cUf: number): { vMin: number; coupure: number | null } {
  const dt = 0.002; let v = fem, bas = fem, t = 0, coupure: number | null = null;
  for (const [ms, ma] of s) for (let x = 0; x < ms; x += dt) {
    v += ((fem - v) / HYP.pile.rOhm * 1000 - ma) * dt / cUf;       // mA · ms / µF = V
    t += dt; if (v < bas) bas = v;
    if (coupure === null && v < HYP.vMin) coupure = t;
  }
  return { vMin: bas, coupure };
}

/* ---------- 1. tension pendant un événement ---------- */
const NOMS: [string, Parameters<typeof evenement>[2]][] = [
  ['trame courte, 3 canaux (firmware 5)', 'court3'], ['trame longue portée, PHY codée (firmware 5)', 'codee'],
  ['écoute des ordres, 30 ms (firmware 5)', 'ecoute30'], ['écoute longue portée, 60 ms (firmware 5)', 'ecoute60'],
  [`réveil du tag : ${HYP.demarrageMs} ms de processeur (supposé)`, 'demarrage'],
  ['trame courte, 1 canal (proposition)', 'court1'], ['trame 1 canal + écoute juste après (proposition)', 'court1ecoute'],
  [`rafale de porteuse de ${f(HYP.prop.rafaleMs, 2)} ms (bande étroite)`, 'rafale'],
];
titre('1. Tension du tag pendant un événement radio (sans convertisseur, comme la carte V4.2)');
console.log(`Paquets : trame courte ${f(T_COURT, 3)} ms par canal ; PHY codée ${f(T_PRIM, 2)} ms × 3 canaux puis ${f(T_AUX, 2)} ms.`);
console.log(`Pile ${HYP.pile.rOhm} Ω : sous ${f(HYP.vMin, 1)} V elle ne donne que ${f((3 - HYP.vMin) / HYP.pile.rOhm * 1000, 1)} mA ; la radio en demande ${f(HYP.rx[0], 1)} (réception) à ${f(HYP.tx[8][0], 0)} (émission à +8 dBm).`);
for (const [nomC, r] of Object.entries(HYP.reste)) {
  const cUf = HYP.condosUf[0] * r[0] + HYP.condosUf[1] * r[1];
  console.log(`\nCondensateurs : ${nomC}, soit ${f(cUf, 1)} µF. Réserve entre 3,0 V et ${f(HYP.vMin, 1)} V : ${f(cUf * (3 - HYP.vMin), 0)} µC.`);
  console.log(pad('', 50) + padG('charge', 8) + HYP.pile.etats.map(([v, d]) => padG(`${f(v, 2)} V, ${d > 0 ? '+' : ''}${d} dBm`, 18)).join(''));
  for (const [nom, quoi] of NOMS) {
    const lignes = HYP.pile.etats.map(([fem, dbm]) => {
      const s = evenement(0, dbm, quoi), c = creux(s, fem, cUf);
      return padG(c.coupure !== null ? `coupé à ${f(c.coupure, 1)} ms` : `${f(c.vMin, 2)} V`, 18);
    });
    const q = HYP.pile.etats.map(([, dbm]) => charge(evenement(0, dbm, quoi)));
    console.log(pad(nom, 50) + padG(`${f(Math.max(...q), 0)} µC`, 8) + lignes.join(''));
  }
}
console.log(`\n« coupé » : la tension passe sous ${f(HYP.vMin, 1)} V, la puce se réinitialise. La charge est celle de la colonne la plus gourmande.`);

/* ---------- 2. consommation et autonomie ---------- */
titre('2. Consommation moyenne et autonomie (pile de 1 mAh, valeur de la fiche à 5 µA : on n\'en aura qu\'une partie)');
function moyenneFw5(m: 0 | 1, dbm: number) {
  const q = (x: Parameters<typeof evenement>[2]) => charge(evenement(m, dbm, x));
  const jour = HYP.veilleUa + q('court3') / HYP.fw5.trame + q('codee') / (HYP.fw5.trame * HYP.fw5.codeeTous) + q('ecoute30') / HYP.fw5.ecoute[1] + q('ecoute60') / HYP.fw5.ecouteCodee[1];
  const nuit = HYP.veilleUa + q('court3') / HYP.nuitS + q('codee') / (HYP.nuitS * HYP.fw5.codeeTous) + q('ecoute30') / HYP.fw5.ecoute[1] + q('ecoute60') / HYP.fw5.ecouteCodee[1];
  return { jour, nuit };
}
function moyenneProp(m: 0 | 1, dbm: number, rafales: boolean) {
  const q = (x: Parameters<typeof evenement>[2]) => charge(evenement(m, dbm, x));
  const parS = q('court1') * HYP.prop.tramesParS + (rafales ? q('rafale') * HYP.prop.rafalesParS : 0);
  return { jour: HYP.veilleUa + parS, nuit: HYP.veilleUa + parS * 0.5 / HYP.nuitS };   // la nuit : un cycle toutes les 15 s
}
const autonomie = (x: { jour: number; nuit: number }) => 1000 * HYP.pile.mAh / ((x.jour * (24 - HYP.heuresNuit) + x.nuit * HYP.heuresNuit) / 24);
const ligne = (nom: string, x: { jour: number; nuit: number }) => console.log(pad(nom, 70) + padG(`${f(x.jour, 0)} µA`, 8) + padG(`${f(x.nuit, 0)} µA`, 8) + padG(`${f(autonomie(x), 0)} h`, 7) + padG(`${f(1000 * HYP.pile.mAh / x.jour, 0)} h`, 8));
console.log(pad('', 70) + padG('jour', 8) + padG('nuit', 8) + padG('24 h', 7) + padG('en vol', 8) + '     (24 h : dont 11 h de nuit au nid)');
ligne('firmware 5.0.1 tel qu\'écrit, +8 dBm (si la tension tenait)', moyenneFw5(0, 8));
ligne('  dont les seules trames courtes, 2 par seconde sur 3 canaux', { jour: HYP.veilleUa + charge(evenement(0, 8, 'court3')) / HYP.fw5.trame, nuit: HYP.veilleUa + charge(evenement(0, 8, 'court3')) / HYP.nuitS });
console.log(`firmware d'essai (tag_essai) : ${HYP.prop.tramesParS} trames d'un seul canal et ${HYP.prop.rafalesParS} rafales de porteuse par seconde, sans écoute`);
for (const dbm of [8, 4, 0]) ligne(`  firmware d'essai à ${dbm > 0 ? '+' : ''}${dbm} dBm`, moyenneProp(0, dbm, true));
ligne(`  firmware d'essai à +8 dBm, sans les rafales`, moyenneProp(0, 8, false));
ligne('  même rythme sur un tag V5 avec le convertisseur de la puce, +8 dBm', moyenneProp(1, 8, true));
console.log(`\n« en vol » : pile pleine, tag toujours au jour. Estimation de l'appli jusqu'ici (calc/autonomie.ts) : trame ${CONSO_ESTIMEE.trameUc} µC, ${f(autonomieH(CONSO_ESTIMEE), 0)} h.`);
console.log(`Trame courte calculée ici : ${f(charge(evenement(0, 8, 'court3')), 0)} µC sans convertisseur, ${f(charge(evenement(1, 8, 'court3')), 0)} µC avec.`);

/* ---------- 3. portée ---------- */
titre('3. Portée : ce que gagne chaque levier');
const E = HYP.etroite;
/** Seuil (dBm) pour une rafale de `ms` : valeur simulée à 0,25 ms et 4 dB de bruit, ramenée à la durée et au récepteur. */
const seuilEtroit = (ms: number, mode: 'seule' | 'cumul') => E.simuleDbm[mode] + (E.bruitDb - 4) - 10 * Math.log10(ms / 0.25);
const base = HYP.sens['1M'] - HYP.preampliDb;
console.log(`Référence : trame courte reçue par un récepteur du kit avec préampli, ${base} dBm (fiche ${HYP.sens['1M']} dBm, préampli ${HYP.preampliDb} dB supposé).`);
console.log(`PHY codée : ${HYP.sens.codee} dBm sur la fiche, soit ${HYP.sens['1M'] - HYP.sens.codee} dB de mieux (le tag V4.2 ne peut pas l'émettre, voir 1).`);
console.log(`\nSeuil de l'écoute à bande étroite (dBm), récepteur de ${E.bruitDb} dB de facteur de bruit : simulé pour 0,25 ms (outils/bande_etroite/simuler.py), calculé pour les autres durées.`);
console.log(pad('durée de la rafale', 22) + padG('rafale seule', 14) + padG('6 en 6 s', 14));
for (const ms of E.rafalesMs) console.log(pad(`${f(ms, 2)} ms (${f(1 / ms, 1)} kHz)`, 22) + padG(f(seuilEtroit(ms, 'seule'), 0), 14) + padG(f(seuilEtroit(ms, 'cumul'), 0), 14));
const leviers: [string, number][] = [
  [`PHY codée (pour mémoire)`, HYP.sens['1M'] - HYP.sens.codee],
  [`bande étroite, une rafale de ${f(HYP.prop.rafaleMs, 2)} ms`, base - seuilEtroit(HYP.prop.rafaleMs, 'seule')],
  [`bande étroite, tag confirmé par 6 rafales en 6 s`, base - seuilEtroit(HYP.prop.rafaleMs, 'cumul')],
  [`parabole grillagée de 24 dBi à la place de l'antenne directive`, HYP.antennes['parabole grillagée'] - Object.values(HYP.antennes)[0]],
  [`parabole + bande étroite (une rafale)`, HYP.antennes['parabole grillagée'] - Object.values(HYP.antennes)[0] + base - seuilEtroit(HYP.prop.rafaleMs, 'seule')],
];
console.log(`\nGain et portée multipliée (portée × 10^(gain / (10 × exposant)), exposants de l'appli) :`);
console.log(pad('', 62) + padG('gain', 8) + Object.keys(HYP.exposants).map((k) => padG(k, 13)).join(''));
for (const [nom, g] of leviers) console.log(pad(nom, 62) + padG(`${f(g, 0)} dB`, 8) + Object.values(HYP.exposants).map((n) => padG(`× ${f(10 ** (g / (10 * n)), 1)}`, 13)).join(''));
console.log(`\nPortée du modèle de l'appli (${HYP.ref1mDbm} dBm à 1 m pour le portatif, jamais vérifié sur le terrain) :`);
console.log(pad('', 40) + Object.keys(HYP.exposants).map((k) => padG(k, 13)).join(''));
for (const [nom, s] of [['trame courte', base], [`bande étroite, une rafale`, seuilEtroit(HYP.prop.rafaleMs, 'seule')]] as [string, number][])
  console.log(pad(`${nom} (${f(s, 0)} dBm)`, 40) + Object.values(HYP.exposants).map((n) => padG(`${f(10 ** ((HYP.ref1mDbm - s) / (10 * n)), 0)} m`, 13)).join(''));
console.log('En vue dégagée le modèle n\'a plus de sens au-delà de quelques kilomètres (relief, horizon) : retenir les rapports, pas les distances.');
