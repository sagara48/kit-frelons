/** Rejoue la sortie simulée dans les calculs de l'appli et compare au vrai nid. Lancer : npm run test:calculs */
import { SORTIE_SIMULEE } from '../src/sim/sortieSimulee';
import { parseToit } from '../src/proto/toit';
import { ajouterReleve, type Ligne } from '../src/calc/releves';
import { fusionner, type DirectionOeil } from '../src/calc/fusion';
import { distM, niveauPct } from '../src/calc/geo';
import { estRoundtrip } from '../src/calc/estim';
import { chronoVide, lacher, resume, tic, trameToit } from '../src/calc/appat';
import * as ST from '../src/calc/stereo';
import { distanceAppatSeul, distanceSansMarque } from '../src/calc/chronoSansMarque';
import { HYP_NAVETTES, observerNavettes, type Vol } from '../src/sim/navettes';
import * as LB from '../src/calc/lobe';
import * as CG from '../src/calc/cage';
import { comparerAppats, joursNecessaires } from '../src/calc/comparaisonAppats';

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
// chrono sans marque (calc/chronoSansMarque.ts) : frelons simulés de sim/navettes.ts, graines fixes
{
  const nu = (v: Vol[]) => v.map(({ t, v: vit }) => ({ t, v: vit }));
  const dit = (r: ReturnType<typeof distanceSansMarque>) => (r ? `${r.distM.toFixed(1)} m ± ${r.sigM.toFixed(1)}, ${r.couples} couples, rapport ${r.rapport.toFixed(2)}${r.sure ? ', sûre' : ''}` : 'pas de réponse');
  // trois frelons en navette régulière, nid à 400 m, une heure sur le couloir
  const a = observerNavettes(400, 3, 3600, 0.15, true, 3), ra = distanceSansMarque(nu(a.departs), nu(a.arrivees));
  chk(!!ra && Math.abs(ra.distM - 400) < 2 * ra.sigM && ra.couples >= 15 && ra.sure && ra.ressemblance === null && Math.abs(ra.mParS - 2.5) < 0.5, `chrono sans marque : nid à 400 m, 3 frelons, 1 h (${dit(ra)})`);
  const ra2 = distanceSansMarque(nu(a.departs), nu(a.arrivees));
  chk(!!ra && !!ra2 && ra2.distM === ra.distM && ra2.rapport === ra.rapport, 'chrono sans marque : même entrée, même sortie');
  // mêmes départs, retours sans lien avec eux (chacun déplacé de 7 à 23 minutes selon son rang) ; trop peu de vols
  const sansLien = nu(a.arrivees).map((x, i) => ({ ...x, t: x.t + 420 + ((i * 337) % 960) }));
  chk(distanceSansMarque(nu(a.departs), sansLien) === null && distanceSansMarque(nu(a.departs).slice(0, 2), nu(a.arrivees)) === null && distanceSansMarque([], []) === null, 'chrono sans marque : retours sans lien ou trop peu de vols, pas de réponse');
  // un seul frelon très régulier : son deuxième retour donnerait le double trajet (vers 1 000 m)
  const c = observerNavettes(400, 1, 7200, 0, true, 2), rc = distanceSansMarque(nu(c.departs), nu(c.arrivees));
  chk(!!rc && Math.abs(rc.distM - 400) < 2 * rc.sigM && rc.sure, `chrono sans marque : un frelon régulier, pas le double trajet (${dit(rc)})`);
  // nid lointain ; hors de la distance cherchée : pas de réponse plutôt qu'une réponse fausse
  const h = observerNavettes(1200, 3, 7200, 0.15, true, 2), rh = distanceSansMarque(nu(h.departs), nu(h.arrivees));
  chk(!!rh && Math.abs(rh.distM - 1200) < 2.5 * rh.sigM && distanceSansMarque(nu(h.departs), nu(h.arrivees), { maxM: 800 }) === null, `chrono sans marque : nid à 1 200 m (${dit(rh)}), rien si on ne cherche que jusqu'à 800 m`);
  // frelons peu assidus : l'empreinte des vitesses resserre la réponse, et la ressemblance dit si elle a le droit de servir
  const d = observerNavettes(400, 4, 7200, 0.67, true, 3), rd = distanceSansMarque(d.departs, d.arrivees), re = distanceSansMarque(d.departs, d.arrivees, { empreinte: true });
  chk(!!rd && !!re && Math.abs(re.distM - 400) < 2 * re.sigM && re.rapport > rd.rapport && (re.ressemblance ?? 0) > 0.9, `chrono sans marque : empreinte (${dit(rd)} ; avec : ${dit(re)}, ressemblance ${re?.ressemblance?.toFixed(2)})`);
  const d2 = observerNavettes(400, 4, 7200, 0.67, false, 1), r2 = distanceSansMarque(d2.departs, d2.arrivees);
  chk(!!r2 && Math.abs(r2.distM - 400) < 2 * r2.sigM && r2.ressemblance !== null && r2.ressemblance < 0.3 && distanceSansMarque(d2.departs, d2.arrivees, { empreinte: true }) === null,
    `chrono sans marque : vitesses qui ne se répètent pas, ressemblance ${r2?.ressemblance?.toFixed(2)}, empreinte inutilisable`);
  // caméra d'appât seule : ordre de grandeur
  const e = observerNavettes(400, 3, 10800, 0.15, true, 2, { ...HYP_NAVETTES, vu: 1 }), rs = distanceAppatSeul(e.departs.map((x) => x.t), e.arrivees.map((x) => x.t));
  chk(!!rs && Math.abs(rs.distM - 400) < 400 / 3, `chrono sans marque : caméra d'appât seule (${dit(rs)})`);
}
// relèvement radio par le lobe de l'antenne (calc/lobe.ts) : mêmes lobes que le firmware du portatif
{
  const D = LB.ANTENNE_DIRECTIVE, P = LB.ANTENNE_PARABOLE;
  chk(LB.gainLobe(0, D) === 0 && Math.abs(LB.gainLobe(30, D) + 3) < 1e-9 && Math.abs(LB.gainLobe(-30, D) + 3) < 1e-9 && LB.gainLobe(90, D) === -15 && Math.abs(LB.gainLobe(6, P) + 3) < 1e-9 && LB.gainLobe(40, P) === -22
    && LB.ecartDeg(350, 10) === -20 && LB.ecartDeg(10, 350) === 20, 'lobe : −3 dB à une demi-ouverture, plancher, écart d\'angles autour du nord');
  // deux séjours au nid, niveaux différents de 6 dB, balayage de ± 60° autour de 100° ; nid à 112,25°
  const balayage = (nid: number, centre: number, niveau: number, passe: number, de = -60, a = 60) => { const T: LB.TrameAz[] = []; for (let x = de; x <= a; x += 4) T.push({ azDeg: centre + x, niveauDb: niveau + LB.gainLobe(LB.ecartDeg(centre + x, nid), D), passe }); return T; };
  const r = LB.ajusterLobe([...balayage(112.25, 100, 30, 0), ...balayage(112.25, 100, 24, 1)]);
  chk(!!r && Math.abs(r.azDeg - 112.25) < 0.13 && r.passes === 2 && r.n === 62 && !r.auBord && r.sigDeg === 5 && r.ecartDb < 0.1, `lobe : nid retrouvé sur deux séjours (${r?.azDeg.toFixed(2)}°, annoncé ± ${r?.sigDeg}°)`);
  // un séjour vu à gauche, l'autre à droite, 6 dB d'écart : sans niveau libre par passe, la direction serait tirée vers le plus fort
  const moities = [...balayage(100, 100, 24, 0, -60, 0), ...balayage(100, 100, 30, 1, 0, 60)];
  const r2 = LB.ajusterLobe(moities), r3 = LB.ajusterLobe(moities.map((t) => ({ ...t, passe: 0 })));
  chk(!!r2 && !!r3 && Math.abs(r2.azDeg - 100) < 0.3 && Math.abs(LB.ecartDeg(r3.azDeg, 100)) > 5, `lobe : niveau libre pour chaque passe (${r2?.azDeg.toFixed(2)}° ; sans : ${r3?.azDeg.toFixed(1)}°)`);
  // nid hors du secteur balayé : signalé ; autour du nord ; trop peu de trames
  const r4 = LB.ajusterLobe(balayage(180, 100, 30, 0)), r5 = LB.ajusterLobe(balayage(2, 355, 30, 0));
  chk(!!r4 && r4.auBord && !!r5 && Math.abs(LB.ecartDeg(r5.azDeg, 2)) < 0.26 && LB.ajusterLobe(balayage(100, 100, 30, 0).slice(0, 3)) === null, `lobe : bord du secteur signalé, nord (${r5?.azDeg.toFixed(2)}°), trop peu de trames`);
  // parabole : tag entendu dans le faisceau seulement
  const fin: LB.TrameAz[] = []; for (let x = -9; x <= 9; x += 1.5) fin.push({ azDeg: 247 + x, niveauDb: 8 + LB.gainLobe(x - 0.6, P) });
  const r6 = LB.ajusterLobe(fin, P);
  chk(!!r6 && Math.abs(r6.azDeg - 247.6) < 0.13 && r6.sigDeg === 2, `lobe : parabole, secteur étroit (${r6?.azDeg.toFixed(2)}°)`);
  // caméras et radio : moyenne pondérée, désaccord
  const c = LB.croiserDirections({ capDeg: 100, sigDeg: 3 }, { capDeg: 118, sigDeg: 5 }), c0 = LB.croiserDirections({ capDeg: 358, sigDeg: 3 }, { capDeg: 4, sigDeg: 3 });
  chk(Math.abs(c.capDeg - 104.76) < 0.01 && Math.abs(c.sigDeg - 2.572) < 0.001 && c.ecartDeg === 18 && Math.abs(c.desaccord - 3.087) < 0.001 && Math.abs(c0.capDeg - 1) < 1e-9 && Math.abs(c0.desaccord - 1.414) < 0.001, 'lobe : caméras et radio croisées, désaccord');
}
// cage de capture (calc/cage.ts) : scénarios joués seconde par seconde
{
  type Sc = { e: CG.EtatCage; a: CG.Action[] };
  const jouer = (sc: Sc, ev: CG.Evenement) => { const x = CG.avancer(sc.e, ev); sc.e = x.etat; sc.a.push(...x.actions); };
  const frelon: CG.Vue = { asiatiques: 1, autres: 0, auBord: 0, confiance: 0.97 }, rien: CG.Vue = { asiatiques: 0, autres: 0, auBord: 0, confiance: 0 };
  const voir = (sc: Sc, de: number, a: number, vue: CG.Vue, temperatureC = 22, jour = true) => { for (let t = de; t <= a; t++) jouer(sc, { type: 'vue', t, vue, jour, temperatureC }); };
  const actions = (sc: Sc) => sc.a.map((x) => x.type + (x.type === 'alerte' && x.urgent ? '!' : '')).join(' ');
  const debut = (): Sc => { const sc: Sc = { e: CG.cageAuRepos(), a: [] }; jouer(sc, { type: 'disponible', t: 0, jusqua: 7200 }); return sc; };
  // capture normale : 3 s de vue stable, fermeture confirmée, alerte, l'utilisateur prend le frelon, temps mort, cage réarmée
  let sc = debut();
  voir(sc, 1, 2, rien); voir(sc, 3, 5, frelon);
  chk(sc.e.phase === 'armee' && actions(sc) === 'journal', 'cage : pas de fermeture avant 3 s de vue stable');
  voir(sc, 6, 6, frelon);
  chk(sc.e.phase === 'fermeture' && sc.e.finAttente === 6 + 1800 && actions(sc) === 'journal fermer', 'cage : fermeture après 3 s de vue stable');
  jouer(sc, { type: 'capteur', t: 6.4, fermee: true }); voir(sc, 7, 8, frelon);
  chk(sc.e.phase === 'retenu' && actions(sc) === 'journal fermer alerte!' && sc.e.fermetures === 1, 'cage : frelon retenu, alerte');
  voir(sc, 9, 400, rien);      // le frelon grimpe sur la grille : ne rien voir n'ouvre pas
  chk(sc.e.phase === 'retenu', 'cage : frelon caché, la cage reste fermée');
  jouer(sc, { type: 'fait', t: 600 }); jouer(sc, { type: 'capteur', t: 600.5, fermee: false }); voir(sc, 601, 602, rien);
  chk(sc.e.phase === 'pause' && actions(sc) === 'journal fermer alerte! ouvrir journal', 'cage : rouverte quand l\'utilisateur a fini');
  voir(sc, 603, 1800, frelon);
  chk(sc.e.phase === 'pause', 'cage : temps mort de 20 min après une capture');
  voir(sc, 1801, 1805, frelon);
  chk(sc.e.phase === 'fermeture' && sc.e.fermetures === 2, 'cage : réarmée après le temps mort');
  // personne ne vient : relâché au bout du délai, plus court par temps chaud
  sc = debut(); voir(sc, 1, 4, frelon, 30); jouer(sc, { type: 'capteur', t: 4.5, fermee: true }); voir(sc, 5, 903, frelon, 30);
  chk(sc.e.phase === 'retenu' && sc.e.finAttente === 4 + 900, 'cage : délai de 15 min par temps chaud');
  voir(sc, 904, 904, frelon, 30);
  chk(sc.e.phase === 'ouverture' && actions(sc) === 'journal fermer alerte! ouvrir alerte!', 'cage : personne n\'est venu, frelon relâché');
  // ce qui empêche de fermer : abeille sous la jupe, insecte sous le bord, espèce incertaine, deux frelons, nuit, chaleur, fin de disponibilité
  for (const [nom, vue, temp, jour] of [['abeille', { ...frelon, autres: 1 }, 22, true], ['bord', { ...frelon, auBord: 1 }, 22, true], ['incertain', { ...frelon, confiance: 0.8 }, 22, true],
    ['deux frelons', { ...frelon, asiatiques: 2 }, 22, true], ['nuit', frelon, 22, false], ['trop chaud', frelon, 34, true]] as [string, CG.Vue, number, boolean][]) {
    sc = debut(); voir(sc, 1, 30, vue, temp, jour);
    chk(sc.e.phase === 'armee' && actions(sc) === 'journal', `cage : pas de fermeture (${nom})`);
  }
  sc = debut(); voir(sc, 1, 2, frelon); voir(sc, 3, 3, { ...frelon, autres: 1 }); voir(sc, 4, 6, frelon);
  chk(sc.e.phase === 'armee', 'cage : une abeille de passage remet le compte à zéro');
  sc = debut(); voir(sc, 6700, 6800, frelon);
  chk(sc.e.phase === 'armee', 'cage : pas de fermeture à moins de 10 min de la fin de disponibilité');
  voir(sc, 7200, 7200, rien);
  chk(sc.e.phase === 'repos', 'cage : désarmée à la fin de la disponibilité');
  // après la fermeture : frelon parti, autre insecte enfermé avec lui, espèce devenue incertaine
  sc = debut(); voir(sc, 1, 4, frelon); jouer(sc, { type: 'capteur', t: 4.5, fermee: true }); voir(sc, 5, 5, rien);
  chk(sc.e.phase === 'ouverture' && actions(sc) === 'journal fermer ouvrir journal', 'cage : fermeture manquée, rouverte');
  sc = debut(); voir(sc, 1, 4, frelon); jouer(sc, { type: 'capteur', t: 4.5, fermee: true }); voir(sc, 5, 5, { ...frelon, autres: 1 });
  chk(sc.e.phase === 'ouverture', 'cage : un autre insecte sous la jupe, rouverte tout de suite');
  sc = debut(); voir(sc, 1, 4, frelon); jouer(sc, { type: 'capteur', t: 4.5, fermee: true }); voir(sc, 5, 60, frelon); voir(sc, 61, 64, { ...frelon, confiance: 0.3 }); voir(sc, 65, 65, frelon); voir(sc, 66, 70, { ...frelon, confiance: 0.3 });
  chk(sc.e.phase === 'retenu', 'cage : un doute de moins de 5 s ne relâche pas');
  voir(sc, 71, 71, { ...frelon, confiance: 0.3 });
  chk(sc.e.phase === 'ouverture' && actions(sc).endsWith('ouvrir alerte!'), 'cage : doute de 5 s sur l\'espèce, relâché');
  // mécanique : la jupe ne descend pas, ou ne remonte pas ; l'utilisateur se déclare indisponible ; six fermetures par jour
  sc = debut(); voir(sc, 1, 8, frelon);
  chk(sc.e.phase === 'defaut' && actions(sc) === 'journal fermer ouvrir alerte', 'cage : descente non confirmée, défaut, cage ouverte');
  voir(sc, 9, 100, frelon); jouer(sc, { type: 'disponible', t: 101, jusqua: 9000 }); voir(sc, 102, 110, frelon);
  chk(sc.e.phase === 'defaut', 'cage : en défaut, plus de fermeture');
  jouer(sc, { type: 'fait', t: 111 });
  chk(sc.e.phase === 'repos', 'cage : défaut acquitté par l\'utilisateur');
  sc = debut(); voir(sc, 1, 4, frelon); jouer(sc, { type: 'capteur', t: 4.5, fermee: true }); voir(sc, 5, 6, frelon); jouer(sc, { type: 'fait', t: 7 }); voir(sc, 8, 11, rien);
  chk(sc.e.phase === 'defaut' && actions(sc).endsWith('ouvrir alerte!'), 'cage : remontée non confirmée, alerte urgente');
  sc = debut(); voir(sc, 1, 4, frelon); jouer(sc, { type: 'capteur', t: 4.5, fermee: true }); voir(sc, 5, 6, frelon); jouer(sc, { type: 'indisponible', t: 7 });
  chk(sc.e.phase === 'ouverture' && sc.e.jusqua === 7, 'cage : utilisateur indisponible, frelon relâché');
  sc = debut(); sc.e.fermetures = 6; voir(sc, 1, 10, frelon);
  chk(sc.e.phase === 'armee', 'cage : six fermetures par jour au plus');
  jouer(sc, { type: 'minuit', t: 11 }); voir(sc, 12, 15, frelon);
  chk(sc.e.phase === 'fermeture' && sc.e.fermetures === 1, 'cage : compte remis à zéro à minuit');
}
// deux appâts côte à côte (calc/comparaisonAppats.ts)
{
  const six = [{ a: 62, b: 31, aGauche: true }, { a: 40, b: 28, aGauche: false }, { a: 75, b: 30, aGauche: true }, { a: 51, b: 33, aGauche: false }, { a: 58, b: 22, aGauche: true }, { a: 37, b: 25, aGauche: false }];
  const c = comparerAppats(six), inv = comparerAppats(six.map((j) => ({ a: j.b, b: j.a, aGauche: !j.aGauche })));
  chk(!!c && Math.abs(c.rapport - 1.86) < 0.01 && Math.abs(c.place - 1.26) < 0.01 && c.verdict === 'A' && c.bas > 1.6 && c.haut < 2.1 && c.jours === 6
    && !!inv && Math.abs(inv.rapport * c.rapport - 1) < 1e-9 && inv.verdict === 'B' && Math.abs(inv.place - c.place) < 1e-9, `appâts : A attire ${c?.rapport.toFixed(2)} fois plus, place ${c?.place.toFixed(2)}`);
  // appâts égaux, mais la place de gauche attire deux fois plus : pas de verdict, et la place est vue
  const egal = comparerAppats([{ a: 60, b: 30, aGauche: true }, { a: 28, b: 61, aGauche: false }, { a: 55, b: 26, aGauche: true }, { a: 33, b: 58, aGauche: false }]);
  chk(!!egal && egal.verdict === 'indécis' && Math.abs(egal.rapport - 1) < 0.15 && egal.place > 1.8, `appâts : égaux, place de gauche ${egal?.place.toFixed(2)} fois plus`);
  chk(comparerAppats(six.slice(0, 3)) === null && comparerAppats([...six.slice(0, 3), { a: 2, b: 1, aGauche: false }]) === null, 'appâts : trop peu de journées, journées presque vides ignorées');
  chk(joursNecessaires(2, 0.35) === 6 && joursNecessaires(1.5, 0.35) === 10 && joursNecessaires(1.25, 0.35) === 22 && joursNecessaires(0.5, 0.35) === 6 && joursNecessaires(1, 0.35) === Infinity, 'appâts : journées nécessaires');
}
console.log(ok ? 'OK' : 'ÉCHEC');
if (!ok) process.exit(1);
// la compilation GitHub ne lance que ce script : il enchaîne sur les tests des services
import('./test_services');
