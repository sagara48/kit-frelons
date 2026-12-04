/**
 * Rejeu d'un vol de recherche enregistré (boîte noire, calc/rejeu.ts) :
 *   npx tsx scripts/rejouer_vol.ts sortie_20261205_1630.txt [lat,lon du vrai nid] [hauteur du nid en m]
 * Pour chaque vol guidé du fichier : ce que le calcul avait conclu, ce qu'il conclut rejoué ; avec le vrai nid : l'écart,
 * le modèle réel du terrain (exposant, niveau à 1 m, bruit) et le résultat rejoué avec ces réglages.
 */
import { ajusterModele, lireVols, reglagesDe, rejouer, versLatLon, versLocal } from '../src/calc/rejeu';

async function principal() {
const [fichier, nidTxt, hTxt] = process.argv.slice(2);
if (!fichier) { console.log('usage : npx tsx scripts/rejouer_vol.ts fichier.txt [lat,lon du vrai nid] [hauteur du nid]'); process.exit(1); }
  const { readFileSync } = (await import('node:' + 'fs')) as { readFileSync: (p: string, e: string) => string };
const vols = lireVols(readFileSync(fichier, 'utf8'));
if (!vols.length) { console.log('Aucun vol guidé dans ce fichier (lignes « V »).'); process.exit(1); }
const vrai = nidTxt ? nidTxt.split(',').map(Number) : null;
for (const v of vols) {
  const r = rejouer(v), ll = versLatLon(v, r.etat.map);
  console.log(`\nVol du ${new Date(v.t).toLocaleString('fr-FR')} · tag ${v.tag}${v.amis.length ? ` (+ ${v.amis.join(', ')})` : ''}${v.soir ? ' · soir' : ''} · départ ± ${v.errM} m${v.apriori ? ' · a priori du terrain (non rejoué)' : ''}`);
  console.log(`  ${r.trames} trames en ${Math.round(r.dureeS / 60)} min, tag entendu ${r.entendues} fois (${Math.round((100 * r.entendues) / Math.max(1, r.trames))} %), dont ${r.auNid} « au nid »`);
  const der = v.propositions[v.propositions.length - 1];
  if (der) console.log(`  en vol   : nid à ${der.nid.x}, ${der.nid.y} m du départ, ± ${der.rayon95} m${der.fini ? ', CONFIRMÉ' : ''}`);
  console.log(`  rejoué   : nid à ${r.etat.map.x}, ${r.etat.map.y} m du départ (${ll.lat.toFixed(6)}, ${ll.lon.toFixed(6)}), ± ${Math.round(r.etat.rayon95)} m, hauteur ${r.etat.hauteurNid} m`);
  if (!vrai || vrai.length !== 2 || !vrai.every(Number.isFinite)) continue;
  const n = versLocal(v, vrai[0], vrai[1]), ec = (p: { x: number; y: number }) => Math.round(Math.hypot(p.x - n.x, p.y - n.y));
  console.log(`  vrai nid : ${Math.round(n.x)}, ${Math.round(n.y)} m du départ → écart ${ec(r.etat.map)} m${der ? ` (en vol : ${ec(der.nid)} m)` : ''}`);
  const m = ajusterModele(v, n, hTxt ? Number(hTxt) : undefined);
  if (!m) { console.log('  modèle   : pas assez de trames entendues, ou distances trop peu variées'); continue; }
  console.log(`  modèle   : exposant ${m.exposant} (plausible de ${m.exposantMin} à ${m.exposantMax} ; réglage 2,2), niveau à 1 m ${m.p1m} dBm, bruit ${m.sigmaDb} dB (réglage 6), nid à ${m.hauteurNid} m, sur ${m.trames} trames (${m.base}), r² ${m.r2}`);
  const r2 = rejouer(v, reglagesDe(m));
  console.log(`  avec ces réglages ${JSON.stringify(reglagesDe(m))} : écart ${ec(r2.etat.map)} m, ± ${Math.round(r2.etat.rayon95)} m`);
}
}
principal().catch((e) => { console.error(e); process.exit(1); });
