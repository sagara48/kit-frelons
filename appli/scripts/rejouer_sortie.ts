/**
 * Rejeu d'une sortie en voiture enregistrée (Menu → Essais, fichier sortie_….txt ; calc/rejeuSortie.ts) :
 *   npx tsx scripts/rejouer_sortie.ts sortie_20270905_1630.txt [tag] [lat,lon du vrai nid]
 * Pour chaque tag (ou celui demandé) : l'estimation au fil des relèvements ; avec le vrai nid : l'écart, le moment où
 * l'estimation est devenue bonne, et l'erreur réelle des relèvements par classe (qualité, tag au nid / dehors, format).
 */
import { lireSortie, rejouerSortie, tagsDe } from '../src/calc/rejeuSortie';

async function principal() {
  const args: string[] = process.argv.slice(2), fichier = args[0];
  if (!fichier) { console.log('usage : npx tsx scripts/rejouer_sortie.ts fichier.txt [tag] [lat,lon du vrai nid]'); process.exit(1); }
  const nidTxt = args.find((a, i) => i > 0 && a.includes(',')), tagTxt = args.find((a, i) => i > 0 && !a.includes(','));
  const nid = nidTxt ? { lat: Number(nidTxt.split(',')[0]), lon: Number(nidTxt.split(',')[1]) } : undefined;
  const { readFileSync } = (await import('node:' + 'fs')) as { readFileSync: (p: string, e: string) => string };
  const l = lireSortie(readFileSync(fichier, 'utf8'));
  if (!l.length) { console.log('Aucun relèvement du toit dans ce fichier (lignes « T;R,… »).'); process.exit(1); }
  const h = (ms: number) => new Date(ms).toLocaleTimeString('fr-FR');
  for (const tag of tagTxt ? [Number(tagTxt)] : tagsDe(l)) {
    const r = rejouerSortie(l, tag, nid);
    console.log(`\nTag ${tag} : ${r.releves} lignes, ${r.avecCap} avec un relèvement, ${r.gardes} gardées pour l'estimation`);
    const pas = Math.max(1, Math.floor(r.etapes.length / 12));
    r.etapes.forEach((e, i) => { if (i % pas === 0 || i === r.etapes.length - 1) console.log(`  ${h(e.tMs)} · ${String(e.releves).padStart(2)} relèvements · ${e.lat.toFixed(6)}, ${e.lon.toFixed(6)} ± ${e.errM} m${e.ecartM !== null ? ` · à ${e.ecartM} m du vrai nid` : ''}`); });
    if (!nid) continue;
    console.log(r.bonDepuisMs ? `  estimation à moins de 50 m du vrai nid depuis ${h(r.bonDepuisMs)} (début de la sortie : ${h(l[0].tMs)})` : '  estimation jamais restée à moins de 50 m du vrai nid');
    console.log('  erreur des relèvements (positif = trop à droite) :');
    for (const c of r.classes) console.log(`    ${c.nom.padEnd(28)} ${String(c.n).padStart(4)} relèvements · décalage ${c.biais}° · dispersion ± ${c.medianeAbs}°`);
  }
}
principal().catch((e) => { console.error(e); process.exit(1); });
