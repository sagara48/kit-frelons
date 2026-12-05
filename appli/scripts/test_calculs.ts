/** Rejoue la sortie simulée dans les calculs de l'appli et compare au vrai nid. Lancer : npm run test:calculs */
import { SORTIE_SIMULEE } from '../src/sim/sortieSimulee';
import { parseToit } from '../src/proto/toit';
import { ajouterReleve, type Ligne } from '../src/calc/releves';
import { fusionner, type DirectionOeil } from '../src/calc/fusion';
import { distM, niveauPct } from '../src/calc/geo';
import { estRoundtrip } from '../src/calc/estim';
import { chronoVide, lacher, resume, tic, trameToit } from '../src/calc/appat';
import * as ST from '../src/calc/stereo';

const VRAIS: Record<number, [number, number]> = { 7: [45.0483716, 3.8839642], 12: [45.0547042, 3.8780927] };
const lignes: Record<number, Ligne[]> = {};
const oeil: Record<number, DirectionOeil[]> = {};
let nR = 0, nS = 0;
for (const brut of SORTIE_SIMULEE.split('\n')) {
  const m = /^@(\d+),(.*)$/.exec(brut);
  if (!m) continue;
  const t = Number(m[1]), corps = m[2];
  if (corps.startsWith('E,VIS,')) {
    const f = corps.split(',');
    (oeil[+f[2]] ??= []).push({ lat: +f[3], lon: +f[4], deg: +f[5] });
    continue;
  }
  const l = parseToit(corps);
  if (l?.kind === 'R') { nR++; lignes[l.tag] = ajouterReleve(lignes[l.tag] ?? [], l.lat, l.lon, l.abs, l.q, t); }
  if (l?.kind === 'S') nS++;
}
console.log(`lignes R ${nR}, S ${nS}`);
let ok = true;
for (const tag of [7, 12]) {
  const L = lignes[tag] ?? [];
  const f = fusionner({ lignes: L, oeil: oeil[tag] ?? [], portatif: [] });
  const [la, lo] = VRAIS[tag];
  const e = f.ok ? distM(f.lat, f.lon, la, lo) : NaN;
  console.log(`tag ${tag}: ${L.length} relevés (${L.filter((x) => x.ecartee).length} écartés), ${f.nOeil} à l'œil → ` +
    (f.ok ? `nid ${f.lat.toFixed(6)},${f.lon.toFixed(6)} ±${f.errM.toFixed(0)} m, écart au vrai ${e.toFixed(0)} m` : 'pas de nid'));
  if (!f.ok || e > Math.max(60, f.errM)) ok = false;
}
// contrôles simples
const chk = (c: boolean, msg: string) => { if (!c) { ok = false; console.log('ÉCHEC', msg); } };
chk(niveauPct(-100) === 0 && niveauPct(-40) === 100 && niveauPct(-70) === 50 && niveauPct(-128) === null, 'niveauPct');
const rt = estRoundtrip([300, 320, 900]);
chk(rt.ok && Math.abs(rt.r - (3.4 * 245) / 2) < 1, 'estRoundtrip');
// chrono à l'appât : mêmes allers-retours que le rejeu de l'écran voiture (outils/rejeu/exemple/rejeu_rapport.txt)
{
  const c = chronoVide(); let toit: { lat: number; lon: number } | null = null, dt = 0;
  for (const brut of SORTIE_SIMULEE.split('\n')) {
    const m = /^@(\d+),(.*)$/.exec(brut); if (!m) continue;
    const t = Number(m[1]), f = m[2].split(',');
    while (dt + 1000 <= t) { dt += 1000; tic(c, dt); }
    if (f[0] === 'E' && f[1] === 'LACHER') lacher(c, +f[2], +f[3], +f[4], 'voiture', t);
    const l = parseToit(m[2]);
    if (l?.kind === 'S' && l.lat) toit = { lat: l.lat, lon: l.lon };
    if (l?.kind === 'R') trameToit(c, l.tag, Math.max(...l.r), l.abs, l.q, toit, t);
  }
  const a = c.appats[0], r = a && resume(c, a);
  const fmt = (s: number) => `${Math.floor(s / 60)}:${String(s % 60).padStart(2, '0')}`;
  const ar = a ? a.trajets.map((x) => fmt(x.dureeS)).join(' ') : '';
  console.log(`appât : [${ar}] -> ${r ? Math.round(r.rt.r) : '?'} m ± ${r ? Math.round(r.rt.sig) : '?'}, cap ${r?.cap?.toFixed(0)}`);
  chk(ar === '4:29 4:34 8:25 4:48 4:35 4:41' && !!r && Math.round(r.rt.r) === 364 && Math.round(r.cap ?? 0) === 115, 'chrono appât');
}
// station stéréo (calc/stereo.ts) : géométrie
{
  const b: ST.Banc = { opt: ST.optique(16), baseM: 0.9, azimutDeg: 40, siteDeg: 8, vergenceMrad: 0.25 };
  const dans = (bb: ST.Banc, x: number, y: number, z: number): ST.V3 => { const { a, r, u } = ST.axes(bb); return [x * r[0] + y * u[0] + z * a[0], x * r[1] + y * u[1] + z * a[1], x * r[2] + y * u[2] + z * a[2]]; };
  const p = dans(b, 3, 2, 60), g = ST.projeter(b, p, -1), d = ST.projeter(b, p, 1), q = g && d ? ST.trianguler(b, g, d) : null;
  chk(!!q && Math.hypot(q.p[0] - p[0], q.p[1] - p[1], q.p[2] - p[2]) < 1e-6 && Math.abs(q.z - 60) < 1e-6, 'stéréo : projeter puis trianguler rend le point');
  chk(ST.projeter(b, dans(b, 30, 0, 60), -1) === null && ST.projeter(b, dans(b, 0, 0, -5), 1) === null, 'stéréo : hors du champ ou derrière');
  const ch = ST.champDeg(ST.optique(16)), pr = ST.precision(b, 100, 0.3);
  chk(Math.abs(ch.l - 17.8) < 0.1 && Math.abs(ch.h - 13.4) < 0.1 && Math.abs(pr.profondeurM - 1.02) < 0.01, `stéréo : champ ${ch.l.toFixed(1)}° × ${ch.h.toFixed(1)}° du 16 mm (fiche : 17,8 × 13,4), profondeur ${pr.profondeurM.toFixed(2)} m à 100 m`);
  // trajet droit : cap 43°, pente 9°, 4,2 m/s, vu par les deux caméras puis triangulé
  const cap = 43 * Math.PI / 180, pe = 9 * Math.PI / 180, v = [4.2 * Math.cos(pe) * Math.sin(cap), 4.2 * Math.cos(pe) * Math.cos(cap), 4.2 * Math.sin(pe)], p0 = dans(b, 0, -0.5, 15);
  const pts: ST.Point3D[] = [];
  for (let i = 0; i < 120; i++) {
    const t = i / 10, x: ST.V3 = [p0[0] + v[0] * t, p0[1] + v[1] * t, p0[2] + v[2] * t], a = ST.projeter(b, x, -1), c = ST.projeter(b, x, 1), y = a && c ? ST.trianguler(b, a, c) : null;
    if (y) pts.push({ t, p: y.p, z: y.z });
  }
  const tr = ST.ajusterTrajet(b, pts);
  chk(pts.length === 120 && !!tr && Math.abs(tr.capDeg - 43) < 0.01 && Math.abs(tr.penteDeg - 9) < 0.01 && Math.abs(tr.vitesse - 4.2) < 0.001 && Math.abs(tr.longueurM - 4.2 * 11.9) < 0.01 && tr.ecartM < 1e-6,
    `stéréo : trajet ajusté (cap ${tr?.capDeg.toFixed(2)}°, pente ${tr?.penteDeg.toFixed(2)}°, ${tr?.vitesse.toFixed(3)} m/s)`);
  chk(ST.ajusterTrajet(b, pts.slice(0, 5)) === null, 'stéréo : trajet trop court refusé');
  // direction du nid : un vol aberrant écarté, précision jamais sous le plancher
  const dn = ST.directionNid([98, 104, 101, 97, 180].map((c) => ({ capDeg: c, sigDeg: 1 })));
  chk(!!dn && Math.abs(dn.capDeg - 100) < 0.01 && dn.n === 4 && dn.ecartes === 1 && dn.sigDeg === 3 && Math.abs(dn.dispersionDeg - 3.16) < 0.01, `stéréo : direction du nid ${dn?.capDeg.toFixed(1)}° ± ${dn?.sigDeg}°, dispersion ${dn?.dispersionDeg.toFixed(2)}°`);
  const d1 = ST.directionNid([{ capDeg: 350, sigDeg: 2 }, { capDeg: 10, sigDeg: 2 }]);
  chk(!!d1 && (d1.capDeg < 0.01 || d1.capDeg > 359.99) && Math.abs(d1.sigDeg - ST.DISPERSION_VOL_DEG / Math.SQRT2) < 0.01 && ST.directionNid([]) === null, 'stéréo : direction autour du nord, moins de 3 vols');
  // plusieurs nids : deux groupes de caps et un vol isolé ; trop peu de vols ; groupe à cheval sur le nord
  const vols = (l: number[]) => l.map((c) => ({ capDeg: c, sigDeg: 2 }));
  const dz = ST.directionsNids(vols([40, 44, 38, 43, 41, 36, 130, 126, 133, 128, 250]));
  chk(dz.nids.length === 2 && dz.nids[0].n === 6 && Math.abs(dz.nids[0].capDeg - 40.33) < 0.05 && dz.nids[1].n === 4 && Math.abs(dz.nids[1].capDeg - 129.25) < 0.05 && dz.isoles === 1,
    `stéréo : deux nids séparés (${dz.nids.map((n) => `${n.capDeg.toFixed(1)}° sur ${n.n} vols`).join(', ')}, ${dz.isoles} vol isolé)`);
  const dz0 = ST.directionsNids(vols([355, 358, 2, 5, 359]));
  chk(ST.directionsNids(vols([10, 12, 200])).nids.length === 0 && dz0.nids.length === 1 && dz0.nids[0].n === 5 && (dz0.nids[0].capDeg > 359.7 || dz0.nids[0].capDeg < 0.3) && dz0.isoles === 0, 'stéréo : trop peu de vols, groupe autour du nord');
  const queue = ST.directionsNids(vols([94, 96, 97, 98, 99, 100, 100, 101, 101, 102, 103, 104, 105, 106, 100, 99, 101, 98, 102, 100, 126, 127, 128, 129]));
  chk(queue.nids.length === 1 && queue.nids[0].n === 20 && queue.isoles === 4, `stéréo : la queue d'un gros groupe n'est pas un nid (${queue.nids.length} nid, ${queue.isoles} vols isolés)`);
  // kit à 4 caméras : champ de la paire grand champ, point de précision fourni (barre à deux paires)
  const ov = ST.champDeg(ST.optique(2.8, ST.CAPTEUR_OV9281));
  const trP = ST.ajusterTrajet(b, pts.map((q) => ({ ...q, prec: { traversM: 0.05, profondeurM: 0.5 } })));
  chk(Math.abs(ov.l - 68.9) < 0.1 && Math.abs(ov.h - 46.4) < 0.1 && !!trP && Math.abs(trP.capDeg - 43) < 0.01 && Math.abs(trP.vitesse - 4.2) < 0.001, `stéréo : kit à 4 caméras, champ ${ov.l.toFixed(1)}° × ${ov.h.toFixed(1)}° au 2,8 mm`);
  // distance : aller chargé à 4 m/s, retour à 6,5 m/s, 50 s au nid
  const da = ST.distanceAllerRetour({ dureeS: 400 / 4 + 400 / 6.5 + 50, auNidS: 50, sigAuNidS: 10, vAller: 4, vRetour: 6.5, sigV: 0.05 }), dt = ST.distanceTrajet(100, 4, 0.05);
  chk(!!da && Math.abs(da.r - 400) < 1e-6 && Math.round(da.sig) === 32 && dt.r === 400 && Math.round(dt.sig) === 23 && ST.distanceAllerRetour({ dureeS: 40, auNidS: 50, sigAuNidS: 10, vAller: 4, vRetour: 6, sigV: 0.05 }) === null,
    `stéréo : distance par les vitesses mesurées (${da?.r.toFixed(0)} m ± ${da?.sig.toFixed(0)} ; par le chrono du tag ± ${dt.sig.toFixed(0)})`);
  // étalonnage sur une cible connue : banc cru à 44,5° et 7° de site, sans défaut de parallélisme
  const reps: ST.Reperage[] = [];
  for (let i = 0; i < 9; i++) {
    const x = dans(b, -6 + 1.5 * i, -4 + i, 50 + 15 * i), a = ST.projeter(b, x, -1), c = ST.projeter(b, x, 1);
    if (a && c) reps.push({ g: a, d: c, vrai: x });
  }
  const et = ST.etalonnerSurCible({ ...b, azimutDeg: 44.5, siteDeg: 7, vergenceMrad: 0 }, reps);
  chk(reps.length === 9 && !!et && Math.abs(et.banc.azimutDeg - 40) < 0.02 && Math.abs(et.banc.siteDeg - 8) < 0.02 && Math.abs((et.banc.vergenceMrad ?? 0) - 0.25) < 0.005 && et.ecartDeg < 0.05 && ST.etalonnerSurCible(b, reps.slice(0, 3)) === null,
    `stéréo : étalonnage sur cible (azimut ${et?.banc.azimutDeg.toFixed(3)}°, site ${et?.banc.siteDeg.toFixed(3)}°, parallélisme ${et?.banc.vergenceMrad?.toFixed(4)} mrad)`);
  // visibilité : un frelon de dos se perd vers 36 m au 6 mm, 95 m au 16 mm
  const dos = ST.SURFACE_FRELON.face + 0.14 * ST.SURFACE_FRELON.profil;
  chk(Math.round(ST.portee(ST.optique(6), dos)) === 36 && Math.round(ST.portee(ST.optique(16), dos)) === 95 && ST.contraste(ST.optique(16), 5, dos) === 1, 'stéréo : portée sur fond de ciel');
}
console.log(ok ? 'OK' : 'ÉCHEC');
if (!ok) process.exit(1);
// la compilation GitHub ne lance que ce script : il enchaîne sur les tests des services
import('./test_services');
