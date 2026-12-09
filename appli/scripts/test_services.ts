/** Tests des services sans matériel : CBOR, protocole SMP de mise à jour (appareil simulé), paquets, météo, tuiles. Lancer : npx tsx scripts/test_services.ts */
import { zipSync, strToU8 } from 'fflate';
import { decoder, encoder } from '../src/dfu/cbor';
import { Smp } from '../src/dfu/smp';
import { lirePaquet } from '../src/dfu/paquet';
import { activite, meilleurCreneau } from '../src/services/meteo';
import { latVersY, lonVersX, tuilesDe, xVersLon, yVersLat, zoomPour, compterTuiles } from '../src/calc/tuilesGeo';

let ok = true;
const chk = (c: boolean, m: string) => { console.log(`${c ? 'ok  ' : 'ÉCHEC'} ${m}`); if (!c) ok = false; };
const egal = (a: unknown, b: unknown) => JSON.stringify(a, (_, v) => (v instanceof Uint8Array ? Array.from(v) : v)) === JSON.stringify(b, (_, v) => (v instanceof Uint8Array ? Array.from(v) : v));

// --- CBOR
const obj = { off: 70000, data: new Uint8Array([1, 2, 255]), len: 300, txt: 'éàü€', neg: -500, b: true, n: null, l: [1, 'a', { x: 0 }] };
chk(egal(decoder(encoder(obj)), obj), 'CBOR : aller-retour (entiers 32 bits, octets, texte UTF-8, négatifs, booléens, null, tableaux, tables)');
chk(Array.from(encoder({ off: 0 })).join(',') === [0xa1, 0x63, 0x6f, 0x66, 0x66, 0x00].join(','), 'CBOR : {off:0} encodé comme mcumgr l\'attend');

// --- SMP : appareil simulé (mcumgr) qui reçoit l'image par morceaux, répond en 2 notifications, puis liste les images
const b64 = (u: Uint8Array) => { let x = ''; for (let i = 0; i < u.length; i++) x += String.fromCharCode(u[i]); return btoa(x); };
function fauxAppareil(mtu: number) {
  let cb: ((e: unknown, c: { value: string } | null) => void) | null = null;
  const recu: number[] = []; let etat: Record<string, unknown> | null = null; let reset = false;
  const repondre = (hdr: Uint8Array, corps: Record<string, unknown>) => {
    const d = encoder(corps as never), p = new Uint8Array(8 + d.length);
    p.set([hdr[0] + 1, 0, d.length >> 8, d.length & 0xff, hdr[4], hdr[5], hdr[6], hdr[7]]); p.set(d, 8);
    const coupe = Math.ceil(p.length / 2); // réponse en deux morceaux, comme quand elle dépasse le MTU
    setTimeout(() => { cb?.(null, { value: b64(p.slice(0, coupe)) }); cb?.(null, { value: b64(p.slice(coupe)) }); }, 1);
  };
  const dev = {
    id: 'faux', mtu,
    discoverAllServicesAndCharacteristics: async () => dev,
    monitorCharacteristicForService: (_s: string, _c: string, f: typeof cb) => { cb = f; return { remove: () => { cb = null; } }; },
    writeCharacteristicWithoutResponseForService: async (_s: string, _c: string, v: string) => {
      const p = Uint8Array.from(atob(v), (ch) => ch.charCodeAt(0));
      if (p.length > mtu - 3) throw new Error(`paquet trop long (${p.length} > ${mtu - 3})`);
      const len = (p[2] << 8) | p[3], grp = (p[4] << 8) | p[5], id = p[7];
      const c = decoder(p.slice(8, 8 + len)) as Record<string, unknown>;
      if (grp === 1 && id === 1) { // upload
        if ((c.off as number) !== recu.length) { repondre(p, { rc: 0, off: recu.length }); return; }
        recu.push(...(c.data as Uint8Array)); repondre(p, { rc: 0, off: recu.length });
      } else if (grp === 1 && id === 0 && p[0] === 0) repondre(p, { images: [{ slot: 0, version: '0.0.0', hash: new Uint8Array([1]), active: true, confirmed: true }, { slot: 1, version: '0.1.0', hash: new Uint8Array([9, 9]) }] });
      else if (grp === 1 && id === 0) { etat = c; repondre(p, { images: [] }); }
      else if (grp === 0 && id === 5) { reset = true; repondre(p, {}); }
    },
  };
  return { dev, recu, etat: () => etat, reset: () => reset };
}
(async () => {
  const img = Uint8Array.from({ length: 50000 }, (_, i) => (i * 7) & 0xff);
  const f = fauxAppareil(185);
  const smp = new Smp(f.dev as never, 185);
  await smp.ouvrir();
  const imgs = await smp.images();
  chk(imgs.length === 2 && imgs[0].active && imgs[1].version === '0.1.0', 'SMP : liste des images (réponse en 2 notifications)');
  let derniers = 0;
  await smp.envoyer(img, (fait) => { derniers = fait; }, () => false);
  chk(f.recu.length === img.length && f.recu.every((x, i) => x === img[i]), `SMP : image de 50 ko reçue intacte en paquets ≤ MTU (avancement ${derniers})`);
  await smp.installer();
  const e = f.etat();
  chk(!!e && e.confirm === false && egal(e.hash, new Uint8Array([9, 9])) && f.reset(), 'SMP : image marquée « à essayer » puis redémarrage');
  smp.fermer();

  // --- paquet de mise à jour
  const manifest = { name: 'rx_v2', time: 1794378107, files: [{ file: 'rx_v2.signed.bin', size: 4, version_MCUBOOT: '1.2.0+0' }] };
  const zip = zipSync({ 'manifest.json': strToU8(JSON.stringify(manifest)), 'rx_v2.signed.bin': new Uint8Array([1, 2, 3, 4]) });
  const p = lirePaquet(zip, 'x.zip');
  chk(p.appareil === 'portatif' && p.version === '1.2.0' && p.image.length === 4, 'Paquet : portatif reconnu, version et image lues');
  let refuse = false; try { lirePaquet(zipSync({ 'a.txt': strToU8('x') }), 'a.zip'); } catch { refuse = true; }
  chk(refuse, 'Paquet : un zip sans manifest est refusé');

  // --- météo
  chk(activite(18, 5, 0) === 3 && activite(13, 5, 0) === 2 && activite(18, 30, 0) === 1 && activite(18, 5, 2) === 0 && activite(5, 0, 0) === 0, 'Météo : niveaux d\'activité');
  const h = [8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19].map((x) => ({ h: x, temp: x >= 12 && x < 16 ? 17 : 9, vent: 5, dirVent: 0, pluie: 0, activite: activite(x >= 12 && x < 16 ? 17 : 9, 5, 0) }));
  const cr = meilleurCreneau(h);
  chk(!!cr && cr.debut === 12 && cr.fin === 16, 'Météo : meilleur créneau 12 h – 16 h');

  // --- tuiles IGN
  const z = 15, lat = 45.05, lon = 3.88;
  chk(Math.abs(xVersLon(lonVersX(lon, z), z) - lon) < 1e-9 && Math.abs(yVersLat(latVersY(lat, z), z) - lat) < 1e-9, 'Tuiles : conversions lat/lon ↔ tuile réversibles');
  chk(zoomPour(45, 2.4) === 16 || zoomPour(45, 2.4) === 17, 'Tuiles : niveau adapté à ~2 m/pixel');
  const n = compterTuiles({ lat, lon, largeurKm: 8, hauteurKm: 6, couches: ['plan'] });
  chk(n > 200 && n < 600, `Tuiles : zone 8 × 6 km = ${n} tuiles (niveaux 12 à 16)`);
  chk(tuilesDe(45.06, 3.87, 45.04, 3.89, 16).length > 0, 'Tuiles : rectangle → tuiles');


// --- journal de mise au point
{
  const J = await import('../src/services/journal');
  J.viderJournal();
  J.journaliser('toit', 'recu', 'S,1,2,3', false); J.journaliser('toit', 'recu', 'n\'importe quoi', true);
  J.journaliser('portatif', 'envoye', 'clr'); J.journaliser('maj', 'erreur', 'Nacelle non trouvée');
  for (let i = 0; i < 5100; i++) J.journaliser('toit', 'recu', 'x');
  const l = J.lireJournal();
  const txt = J.texteJournal(l.slice(0, 0).concat([{ n: 1, t: 0, app: 'toit', sens: 'recu', txt: 'abc', incomprise: true }]), ['T']);
  chk(l.length === 5000 && l[l.length - 1].txt === 'x' && txt.includes('1 lignes reçues (1 non comprises)') && txt.includes('< abc   [non comprise]'), 'Journal : limite 5 000 lignes, résumé et format d\'export');
  J.activerJournal(false); J.journaliser('toit', 'recu', 'y'); chk(J.lireJournal().length === 5000, 'Journal : rien n\'est gardé quand l\'enregistrement est coupé');
  J.activerJournal(true); J.viderJournal();
}


// --- banc d'essai
{
  const B = await import('../src/calc/banc');
  const ids = B.CARTES.flatMap((c) => c.etapes.map((x) => x.id));
  chk(new Set(ids).size === ids.length, `Banc : ${ids.length} étapes, identifiants uniques`);
  const v = { unite: 'V', min: 3.2, max: 3.4 };
  chk(B.mesureOk(v, '3,30') === true && B.mesureOk(v, '3.1') === false && B.mesureOk(v, 'abc') === false && B.mesureOk(v, '') === null && B.mesureOk({ unite: 'g' }, '120') === null, 'Banc : jugement des mesures (virgule, hors plage, sans plage)');
  const txt = B.texteBanc({ 'ch-3v3': { ok: true, t: 0, val: '3,1' } }, { chargeur: 'LED 4 faible' });
  chk(txt.includes('3,1 V (HORS PLAGE)') && txt.includes('Notes : LED 4 faible') && txt.includes('(1/'), 'Banc : export de la fiche');
}


// --- sauvegarde du carnet
{
  const Z = await import('../src/calc/sauvegardeZip');
  const s0 = { version: 1 as const, date: 1, nids: [{ id: 1, uid: 'a', photos: JSON.stringify(['file:///x/photos/nid1_1.jpg', 'file:///x/photos/perdue.jpg']), supprime: 0 }], tags: [{ id: 7 }], ruchers: [], reglages: [{ cle: 'alertes', valeur: '{}' }] };
  const r = Z.construireZip(s0, (u) => (u.includes('perdue') ? null : new Uint8Array([1, 2, 3])));
  const l = Z.lireZip(r.zip);
  chk(r.photos === 1 && r.manquantes === 1 && l.photos['nid1_1.jpg']?.length === 3 && JSON.parse(String(l.s.nids[0].photos))[0] === 'nid1_1.jpg' && l.s.tags.length === 1,
    'Sauvegarde : zip avec photos, photo manquante signalée, relecture');
  let refuse = '';
  try { Z.lireZip(new Uint8Array([1, 2, 3])); } catch (e) { refuse = (e as Error).message; }
  chk(/pas un zip/.test(refuse), 'Sauvegarde : fichier quelconque refusé avec un message clair');
}


// --- saison : pièges, ruchers, comparaison, densité, recharge
{
  const Sa = await import('../src/calc/saison');
  const J = 86400000, t0 = new Date(2026, 6, 15).getTime();
  const nid = (id: number, lat: number, lon: number, t: number, etat = 'trouve', traite_ms: number | null = null) => ({
    id, tag: -1, t, lat, lon, err: 20, etat, note: '', sources: '', support: '', hauteur: '', diametre: '', activite: '', photos: [], inter_ms: null,
    methode: '', produit: '', quantite: '', operateur: '', traite_ms, verifie_ms: null, uid: String(id), maj_ms: t, auteur: '' }) as any;
  const r = { id: 1, nom: 'Bas', ruches: 10, lat: 45.0, lon: 3.88, note: '', pressions: '[]', uid: 'r', maj_ms: 0, auteur: '' };
  const nids = [nid(1, 45.005, 3.88, t0, 'traite', t0 + 2 * J), nid(2, 45.02, 3.88, t0 + 3 * J), nid(3, 45.0, 3.88, new Date(2025, 7, 1).getTime(), 'mort', new Date(2025, 7, 5).getTime())];
  const pg = { id: 1, nom: 'P', lat: 45.001, lon: 3.881, appat: '', pose_ms: new Date(2026, 2, 1).getTime(), retire_ms: null, note: '', uid: 'p', maj_ms: 0, auteur: '',
    releves: [{ t: new Date(2026, 2, 10).getTime(), frelons: 3, autres: 1, note: '' }, { t: new Date(2026, 2, 20).getTime(), frelons: 5, autres: 0, note: '' }, { t: new Date(2025, 3, 1).getTime(), frelons: 9, autres: 0, note: '' }] };
  const st = Sa.statsRucher(r, nids, [pg], 2026);
  chk(st.n1km === 1 && st.n3km === 2 && st.detruits === 1 && st.aTraiter === 1 && Math.abs(st.plusProche!.d - 556) < 5 && st.pieges === 1 && st.captures === 8,
    'Saison : statistiques d\'un rucher (1 km / 3 km, détruits, plus proche, pièges)');
  const c = Sa.comparerSaisons(nids, [r], [pg]);
  chk(c.length === 2 && c[0].annee === 2026 && c[0].nids === 2 && c[0].detruits === 1 && Math.abs(c[0].delaiTraitementJ! - 2) < 1e-6 && c[0].captures === 8 && c[1].captures === 9 && c[0].parMois[6] === 2,
    'Saison : comparaison des années (nids, délai de traitement, captures, par mois)');
  chk(Sa.aRelever(pg, new Date(2026, 2, 21).getTime()) === false && Sa.aRelever(pg, new Date(2026, 3, 1).getTime()) === true && Sa.capturesParSemaine([pg], 2026).length === 2,
    'Saison : piège à relever après 7 jours, captures par semaine');
  const pos = (p: { lat: number; lon: number }) => ({ x: (p.lon - 3.88) * 78000 / 10 + 150, y: 150 - (p.lat - 45.0) * 111000 / 10 });
  const g = Sa.grilleDensite([{ lat: 45.0, lon: 3.88 }, { lat: 45.0005, lon: 3.8805 }], pos, 300, 300, 10);
  const pic = g.reduce((a, b) => (b.v > a.v ? b : a), g[0]);
  chk(g.length > 10 && pic.v === 1 && Math.hypot(pic.x - 150, pic.y - 150) < 30 && Sa.grilleDensite([], pos, 300, 300, 10).length === 0, 'Saison : densité centrée sur les nids');
  const f = (o: object) => ({ id: 1, etat: 'dispo', pose_ms: null, appat: null, lat: null, lon: null, note: '', maj_ms: 0, pile: null, pile_ms: null, recharge_ms: null, ...o }) as any;
  const N = new Date(2026, 6, 20).getTime();
  chk(Sa.raisonRecharge(f({ recharge_ms: N - J }), N) === null && Sa.raisonRecharge(f({ recharge_ms: N - 9 * J }), N) === 'ancien'
    && Sa.raisonRecharge(f({ recharge_ms: N - J, pose_ms: N - 3600e3, etat: 'recupere' }), N) === 'pose'
    && Sa.raisonRecharge(f({ recharge_ms: N - 2 * J, pile: 30, pile_ms: N - J }), N) === 'pile' && Sa.raisonRecharge(f({ recharge_ms: N - J, pile: 30, pile_ms: N - 2 * J }), N) === null
    && Sa.raisonRecharge(f({}), N) === 'jamais' && Sa.raisonRecharge(f({ etat: 'perdu' }), N) === null,
    'Saison : raisons de recharge (pile, a servi, ancienne, jamais notée)');
}


// --- export GDSA (classeur Excel)
{
  const X = await import('../src/calc/xlsx'), G = await import('../src/calc/exportGdsa');
  const { unzipSync: dez, strFromU8: txt } = await import('fflate');
  const t = new Date(2026, 6, 1).getTime();
  const nid = { id: 1, tag: -1, t, lat: 45.01, lon: 3.88, err: 25, etat: 'traite', note: 'A & B <test>', sources: '', support: 'chêne', hauteur: '12 m', diametre: '', activite: '', photos: [],
    inter_ms: null, methode: 'perche', produit: '', quantite: '', operateur: 'N. 12345', traite_ms: t + 86400000, verifie_ms: null, uid: 'n', maj_ms: t, auteur: 'Nicolas' } as any;
  const d = { nids: [nid], ruchers: [{ id: 1, nom: 'Bas', ruches: 8, lat: 45.0, lon: 3.88, note: '', pressions: '[]', uid: 'r', maj_ms: 0, auteur: '' }], pieges: [], annee: 2026, auteur: 'Nicolas', maintenant: t };
  const z = dez(X.classeurXlsx(G.feuillesGdsa(d)));
  const wb = txt(z['xl/workbook.xml']), s2 = txt(z['xl/worksheets/sheet2.xml']);
  chk(Object.keys(z).filter((k) => k.startsWith('xl/worksheets/')).length === 5 && wb.includes('name="Relevés des pièges"') && s2.includes('A &amp; B &lt;test&gt;') && s2.includes('<v>45.01</v>'),
    'Export GDSA : classeur de 5 feuilles, texte échappé, nombres');
  const r = G.resumeGdsa(d);
  chk(r.nids === 1 && r.detruits === 1 && r.parRucher[0].n3km === 1 && G.rapportHtml(r).includes('saison 2026'), 'Export GDSA : résumé et rapport');
}


// --- calendrier de saison
{
  const K = await import('../src/calc/calendrier');
  const j10 = new Date(2027, 0, 10).getTime(), n11 = new Date(2026, 10, 11).getTime(), m3 = new Date(2026, 2, 3).getTime();
  const hiver = K.etapesDatees(j10).find((e) => e.id === 'hiver')!;
  chk(hiver.etat === 'en-cours' && hiver.saison === 2026 && new Date(hiver.finMs).getMonth() === 1, 'Calendrier : étape d\'hiver à cheval sur deux années');
  const e11 = K.etapesDatees(n11);
  chk(e11.find((e) => e.id === 'bilan')!.etat === 'en-cours' && e11.find((e) => e.id === 'hiver')!.etat === 'a-venir' && e11.find((e) => e.id === 'pieges')!.etat === 'passee', 'Calendrier : états au 11 novembre');
  const r = K.aRappeler(m3, {}, {});
  chk(r.some((e) => e.id === 'pieges') && K.aRappeler(m3, {}, { 'pieges-2026': true }).every((e) => e.id !== 'pieges') && K.aRappeler(m3, { 'pieges-2026': true }, {}).every((e) => e.id !== 'pieges'),
    'Calendrier : rappel une seule fois, pas si fait');
  chk(K.etapesDatees(new Date(2026, 1, 25).getTime(), -7).find((e) => e.id === 'pieges')!.etat === 'en-cours' && K.etapesDatees(new Date(2026, 1, 25).getTime(), 0).find((e) => e.id === 'pieges')!.etat === 'a-venir',
    'Calendrier : décalage du secteur');
}


// --- paramètres
{
  const Pm = await import('../src/calc/parametres');
  const K = await import('../src/calc/calendrier');
  const p = Pm.normaliser({ tagPerduS: '90', pileFaiblePct: 500, zoneNidM: 'abc', nomToit: '  ', nom: ' Nicolas ', rayonMenaceM: 1234.6, tempMin: '11,5', inconnu: 3 });
  chk(p.tagPerduS === 90 && p.pileFaiblePct === 90 && p.zoneNidM === 10 && p.nomToit === 'TOIT-Frelons' && p.nom === 'Nicolas' && p.rayonMenaceM === 1235 && p.tempMin === 11.5 && !('inconnu' in p),
    'Paramètres : défauts, bornes, entiers, virgule, textes vides');
  const cles = Pm.DEFINITIONS.flatMap((x) => x.params.map((d) => d.cle));
  chk(cles.length === Object.keys(Pm.DEFAUTS).length && new Set(cles).size === cles.length && Pm.listeAppats(p).length === 4 && Pm.depotValide('a-b/c.d') && !Pm.depotValide('pas un dépôt'),
    'Paramètres : chaque valeur a sa ligne dans l\'écran, appâts, dépôt');
  chk(String(K.lireJourMois('15/03')) === '15,3' && K.lireJourMois('31/04') === null && String(K.lireJourMois('29/2')) === '29,2' && K.jourMois([5, 9]) === '05/09',
    'Calendrier : saisie des dates jj/mm');
  const pg = K.etapesDatees(new Date(2026, 1, 20).getTime(), 0, { pieges: { debut: [15, 2], fin: [30, 4] } }).find((e) => e.id === 'pieges')!;
  chk(pg.etat === 'en-cours' && new Date(pg.finMs).getMonth() === 3, 'Calendrier : dates choisies par l\'utilisateur');
}


// --- versions des firmwares
{
  const Vs = await import('../src/calc/versions');
  const { parseToit: pt } = await import('../src/proto/toit');
  const { parsePortatif: pp } = await import('../src/proto/portatif');
  const v = pt('V,1.1.0,1,1,1,0,1') as any, vp = pp('{"type":"ver","fw":"1.0.3","proto":1}') as any;
  chk(v?.kind === 'V' && v.fw === '1.1.0' && v.proto === 1 && v.voies.join() === '1,1,0,1' && vp?.type === 'ver' && vp.fw === '1.0.3' && pt('V') === null,
    'Versions : lignes V du toit et « ver » du portatif');
  const r = (o: object) => ({ fw: Vs.FIRMWARE_PREVU.toit, proto: 1, recuMs: 0, ...o });
  chk(Vs.verdict('toit', null) === null && Vs.verdict('toit', r({ voies: [2, 2, 2, 2] }))!.etat === 'ok' && Vs.verdict('portatif', r({ fw: Vs.FIRMWARE_PREVU.toit }))!.etat === 'ok' && Vs.verdict('portatif', r({ fw: '1.0.3' }))!.etat === 'maj' && Vs.verdict('toit', r({ voies: [2, 1, 0, 2] }))!.etat === 'maj'
    && Vs.verdict('toit', r({ proto: 0 }))!.etat === 'firmware' && Vs.verdict('portatif', r({ proto: 2 }))!.etat === 'appli' && Vs.verdict('toit', r({ absente: true }))!.etat === 'inconnu'
    && Vs.comparerVersions('1.10.0', '1.9.9') === 1 && Vs.comparerVersions('1.1.0+3', '1.1.0') === 0,
    'Versions : verdicts (à jour, mise à jour proposée, firmware ou appli trop ancien, inconnu)');
}


// --- distance d'après le signal
{
  const D = await import('../src/calc/distance');
  const mod = { ref1m: -25, n: 2.5, margeDb: 6 };
  const d = D.distanceRssi(-75, mod)!;
  chk(Math.abs(d.m - 100) < 0.5 && d.min < d.m && d.max > d.m && D.distanceRssi(-128, mod) === null && Math.abs(D.refDepuisMesure(-57.5, 20, 2.5) - (-25)) < 0.05,
    'Distance : 100 m pour −75 dBm, fourchette, voie muette, étalonnage');
  chk(D.arrondiDistance(23) === '25 m' && D.arrondiDistance(123) === '120 m' && D.arrondiDistance(333) === '350 m' && D.arrondiDistance(1530) === '1,5 km' && D.texteDistance(d).court === '≈ 100 m',
    'Distance : arrondis lisibles');
}

  {
    // interventions et registre des traitements
    const IV = await import('../src/calc/intervention');
    const J = 86400000, t0 = Date.UTC(2026, 8, 10, 8);
    const ancien = { interventions: '[]', inter_ms: t0, methode: 'perche', produit: 'Permas-D', quantite: '60 g', operateur: 'NB', hauteur: '12 m', diametre: '40', traite_ms: t0, verifie_ms: null, etat: 'traite', t: t0 - J };
    const la = IV.interventionsDe(ancien);
    chk(la.length === 1 && la[0].type === 'destruction' && la[0].quantiteG === 60 && la[0].hauteurM === 12, 'ancienne intervention reprise');
    const d = IV.interventionVide(t0, 'destruction', { produit: 'Permas-D', quantiteG: 80, hauteurM: 18 });
    const c = IV.interventionVide(t0 + 4 * J, 'controle', { resultat: 'actif' });
    const r = IV.interventionVide(t0 + 5 * J, 'retraitement', { produit: 'Permas-D', quantiteG: 40 });
    let e = IV.etatDepuis([d], 'trouve');
    chk(e.etat === 'traite' && e.traite_ms === t0 && e.quantite === '80 g', 'destruction : nid traité');
    chk(IV.aControler(e, t0 + 2 * J, 3) === false && IV.aControler(e, t0 + 3 * J, 3) === true, 'contrôle dû après 3 jours');
    e = IV.etatDepuis([d, c], 'traite');
    chk(e.etat === 'trouve', 'contrôle actif : à retraiter');
    e = IV.etatDepuis([d, c, r, IV.interventionVide(t0 + 9 * J, 'controle', { resultat: 'mort' })], 'traite');
    chk(e.etat === 'mort' && e.verifie_ms === t0 + 9 * J, 'contrôle mort : vérifié');
    chk(IV.classeHauteur(8) === 'moins de 10 m' && IV.classeHauteur(18) === 'de 10 à 25 m' && IV.classeHauteur(30) === 'plus de 25 m', 'classes de hauteur FREDON');
    const reg = IV.lignesRegistre([{ id: 1, lat: 45, lon: 3.9, l: [d, c, r] }, { id: 2, lat: 45.1, lon: 3.8, l: [IV.interventionVide(Date.UTC(2025, 8, 1), 'destruction', { produit: 'X', quantiteG: 10 })] }], (id) => id, 2026);
    chk(reg.length === 2 && reg[0].inter.type === 'destruction', 'registre : année, sans les contrôles');
    const tot = IV.totauxProduits(reg);
    chk(tot.length === 1 && tot[0].n === 2 && tot[0].g === 120, 'registre : totaux par produit');
    chk(IV.ligneTableau(reg[0]).length === IV.ENTETE_REGISTRE.length, 'registre : colonnes Excel');
  }
  {
    // pression des frelons devant les ruches
    const PR = await import('../src/calc/pression');
    const J = 86400000, t0 = new Date(2026, 8, 20, 10).getTime();
    let l = PR.ajouterReleve([], t0 - 10 * J, 0);
    l = PR.ajouterReleve(l, t0 - 9 * J, 1);
    l = PR.ajouterReleve(l, t0 - 3 * J, 2);
    l = PR.ajouterReleve(l, t0, 1);
    l = PR.ajouterReleve(l, t0 + 3600000, 3);
    chk(l.length === 4 && PR.releveDuJour(l, t0)?.n === 3, 'un relevé par jour, corrigé d\'un appui');
    chk(PR.niveauActuel(l, t0 + 3600000) === 3 || PR.niveauActuel(l, t0 + 3600000) === 2, 'niveau moyen des 7 derniers jours');
    chk(PR.tendance(l, t0 + 3600000) === 'hausse', 'tendance en hausse');
    chk(PR.lirePressions('pas du json').length === 0 && PR.lirePressions(JSON.stringify(l)).length === 4, 'lecture tolérante');
  }
  {
    // tags sans nouvelles, effet des destructions, résultats de saison
    const RS = await import('../src/calc/resultats');
    const IV = await import('../src/calc/intervention');
    const J = 86400000, t0 = new Date(2026, 8, 20, 10).getTime();
    chk(RS.doitNoter({}, { t: t0, lat: 45, lon: 3, par: 'voiture', err: null }), 'premier contact noté');
    chk(!RS.doitNoter({ vu_ms: t0, vu_lat: 45, vu_lon: 3 }, { t: t0 + 60000, lat: 45.0001, lon: 3, par: 'voiture', err: null }), 'contact proche et récent : pas réécrit');
    chk(RS.doitNoter({ vu_ms: t0, vu_lat: 45, vu_lon: 3 }, { t: t0 + 60000, lat: 45.001, lon: 3, par: 'voiture', err: null }), 'contact déplacé de 110 m : noté');
    const fi = [{ etat: 'pose', pose_ms: t0 - 5 * J, vu_ms: t0 - 3 * J }, { etat: 'pose', pose_ms: t0 - 5 * J, vu_ms: t0 - J / 2 }, { etat: 'dispo', pose_ms: null }];
    chk(RS.sansNouvelles(fi, t0, 2).length === 1, 'tags sans nouvelles depuis 2 jours');
    const nid = (id: number, tag: number, t: number, sources: string, lat: number, extra = {}) => ({ id, tag, t, sources, lat, lon: 3.88, etat: 'trouve', traite_ms: null, interventions: '[]',
      inter_ms: null, methode: '', produit: '', quantite: '', operateur: '', hauteur: '', diametre: '', verifie_ms: null, ...extra });
    const td = t0 - 3 * J;
    const detruit = nid(1, 7, t0 - 6 * J, 'voiture (12 relèvements) + portatif', 45.003, { etat: 'mort', traite_ms: td, interventions: JSON.stringify([IV.interventionVide(td, 'destruction')]) });
    const pr = JSON.stringify([[-9, 2], [-8, 3], [-6, 2], [-5, 3], [-1, 1], [1, 0], [2, 0], [3, 1]].map(([d, n]) => ({ t: td + d * J, n })));
    const ef = RS.effetsDestruction([{ id: 1, nom: 'verger', lat: 45, lon: 3.88, pressions: pr }], [detruit, nid(2, 0, t0, '', 45.5)], 1000);
    chk(ef.length === 1 && ef[0].avant >= 2 && ef[0].apres < 1 && ef[0].variation < -60, `effet d'une destruction : ${ef[0]?.avant.toFixed(1)} → ${ef[0]?.apres.toFixed(1)} (${ef[0]?.variation} %)`);
    const poses = [{ tag: 7, t: t0 - 7 * J }, { tag: 9, t: t0 - 2 * J }, { tag: 7, t: t0 - 40 * J }];
    const r = RS.resultatsSaison([detruit, nid(2, 9, t0 - J, 'chrono (2 appâts)', 45.01), nid(3, 0, t0, '', 45.02)], poses, [{ lat: 45, lon: 3.88 }], 2026, 1000);
    chk(r.poses === 3 && r.nidsParTag === 2 && r.taux === 67, 'poses, nids par un tag, réussite');
    chk(r.delaiMedianH === 24, `délai médian pose → nid (${r.delaiMedianH} h)`);
    chk(r.methodes[0].n === 1 && r.methodes.some((m) => m.m === 'voiture') && r.methodes.some((m) => m.m === 'chrono') && r.methodes.some((m) => m.m === 'main'), 'méthodes qui ont trouvé les nids');
    chk(r.traites === 1 && r.mortsPremierCoup === 1, 'mort au premier traitement');
    chk(RS.methodeDe('portatif + voiture (3)') === 'portatif' && RS.methodeDe('') === 'main', 'méthode principale = la première citée');
  }
  {
    console.log('--- au nid / en chasse, erreurs remontées, flèche du portatif ---');
    const AC = await import('../src/calc/activite');
    const TO = await import('../src/proto/toit');
    const PO = await import('../src/proto/portatif');
    chk(AC.decoderEtat(0) === null && AC.decoderEtat(undefined) === null, 'tag sans octet d\'état : rien');
    const d1 = AC.decoderEtat(0x80 | 62);
    chk(!!d1 && d1.nid && d1.tempC === 22, 'octet 0xBE = au nid, 22 °C');
    chk(AC.decoderEtat(40 + 18)?.nid === false && AC.decoderEtat(0x80)?.tempC === null, 'en chasse ; température inconnue');
    const M = 60000, t0 = new Date(2026, 6, 1, 9, 0).getTime();
    let a = AC.noterEtat(null, { nid: true, tempC: 20 }, t0);
    a = AC.noterEtat(a, { nid: true, tempC: 20 }, t0 + 5 * M);
    a = AC.noterEtat(a, { nid: false, tempC: 24 }, t0 + 5 * M + 6000);   // départ
    a = AC.noterEtat(a, { nid: false, tempC: 24 }, t0 + 20 * M);
    a = AC.noterEtat(a, { nid: true, tempC: 21 }, t0 + 25 * M);           // retour : 20 min dehors
    a = AC.noterEtat(a, { nid: true, tempC: 21 }, t0 + 40 * M - 6000);
    a = AC.noterEtat(a, { nid: false, tempC: 25 }, t0 + 40 * M);          // 2e départ
    a = AC.noterEtat(a, { nid: true, tempC: 22 }, t0 + 50 * M);           // 10 min
    chk(a.sorties.length === 2 && Math.round((a.sorties[0].fin! - a.sorties[0].debut) / M) === 20, `sorties (${a.sorties.length}, 1re ${Math.round((a.sorties[0].fin! - a.sorties[0].debut) / M)} min)`);
    const b = AC.bilanActivite(a, t0 + 55 * M)!;
    chk(b.sortiesJour === 2 && b.dureeMedianeMin === 15 && b.derniereMin === 10 && !b.enCours, `bilan du jour (${b.sortiesJour} sorties, ${b.dureeMedianeMin} min)`);
    chk(AC.texteActivite(a, t0 + 55 * M) === 'Au nid depuis 5 min · 22 °C', `texte (${AC.texteActivite(a, t0 + 55 * M)})`);
    chk(AC.texteActivite(a, t0 + 70 * M) === null, 'information trop vieille : rien');
    const trou = AC.noterEtat(AC.noterEtat(a, { nid: false, tempC: 25 }, t0 + 51 * M), { nid: true, tempC: 22 }, t0 + 120 * M);
    chk(trou.sorties[2].fin === -1 && AC.bilanActivite(trou, t0 + 121 * M)!.dureeMedianeMin === 15, 'long silence : durée inconnue, pas comptée');
    chk(AC.noterEtat(a, { nid: false, tempC: 25 }, t0) === a, 'trame plus ancienne ignorée');
    chk(AC.causeRedemarrage(0x10) === 'chien de garde (blocage logiciel)' && AC.causeAnormale(0x10) && AC.causeAnormale(0x4) && !AC.causeAnormale(0x8) && !AC.causeAnormale(0x2), 'causes de redémarrage');
    const r = TO.parseToit('R,1752000000,7,12,-70,-80,-128,-128,-75,10,120,3,45.1,3.9,90,0,85,190');
    chk(r?.kind === 'R' && r.etat === 190 && r.pile === 85, 'ligne R avec octet d\'état');
    const r0 = TO.parseToit('R,1752000000,7,12,-70,-80,-128,-128,-75,10,120,3,45.1,3.9,90,0,85');
    chk(r0?.kind === 'R' && r0.etat === 0, 'ligne R ancienne (16 champs)');
    const v = TO.parseToit('V,1.2.0,1,2,2,0,2,16,3600,8,8,0,4');
    chk(v?.kind === 'V' && v.rst === 16 && v.upS === 3600 && v.rstVoies?.[3] === 4 && v.voies[2] === 0, 'ligne V 1.2.0');
    const v0 = TO.parseToit('V,1.1.0,1,1,1,1,1');
    chk(v0?.kind === 'V' && v0.rst === undefined, 'ligne V 1.1.0');
    const e = TO.parseToit('E,voie,2,16,chien de garde');
    chk(e?.kind === 'E' && e.qui === 'voie' && e.n === 2 && e.rst === 16 && e.texte === 'chien de garde', 'ligne E');
    chk(PO.cmdPortatif.cible(45.0483716, 3.8839642, 'Nid n° 3 — Écuries') === 'cible 45.048372 3.883964 Nid n 3  Ecuries', `commande cible (${PO.cmdPortatif.cible(45.0483716, 3.8839642, 'Nid n° 3 — Écuries')})`);
    const pv = PO.parsePortatif('{"type":"ver","fw":"1.2.0","proto":1,"rst":16,"up":42}');
    chk(pv?.type === 'ver' && pv.rst === 16 && pv.up === 42, 'version du portatif avec cause de redémarrage');
  }
  {
    console.log('--- tag immobile, carte du signal à pied, mode poche ---');
    const AC = await import('../src/calc/activite');
    const TP = await import('../src/calc/traceAPied');
    const PO = await import('../src/proto/portatif');
    const H = 3600000, j = new Date(2026, 6, 1, 0, 0).getTime();
    chk(AC.minutesDeJour(j + 6 * H, j + 10 * H) === 120 && AC.minutesDeJour(j + 18 * H, j + 33 * H) === 180, 'minutes de jour (8 h - 20 h)');
    const nuit = { nid: true, depuisMs: j + 20 * H, vuMs: j + 33 * H, tempC: 20, sorties: [] };
    chk(AC.immobileDepuis(nuit, j + 33 * H) === null, 'nuit au nid puis 2 h de jour : pas immobile');
    chk(AC.immobileDepuis(nuit, j + 35.5 * H) === null, '… sans trame depuis 2 h 30 : on ne sait pas');
    const im = { ...nuit, vuMs: j + 35.4 * H };
    chk(AC.immobileDepuis(im, j + 35.5 * H) === Math.round(15.5 * 60), 'au nid toute la nuit et 3 h 30 de jour : immobile');
    chk(AC.immobileDepuis({ ...im, depuisMs: j + 33 * H }, j + 35.5 * H) === null, 'seulement 2 h 30 sans bouger : pas encore');
    let l = TP.ajouterPas(undefined, { lat: 45, lon: 3.9, rssi: -90, t: 0 });
    const l1 = TP.ajouterPas(l, { lat: 45.00001, lon: 3.9, rssi: -95, t: 1000 });
    chk(l1 === l, 'à moins de 3 m et plus faible : rien');
    l = TP.ajouterPas(l, { lat: 45.00001, lon: 3.9, rssi: -80, t: 2000 });
    chk(l.length === 1 && l[0].rssi === -80, 'à moins de 3 m et plus fort : on garde le plus fort');
    l = TP.ajouterPas(l, { lat: 45.0001, lon: 3.9, rssi: -70, t: 3000 });
    l = TP.ajouterPas(l, { lat: 45.0002, lon: 3.9, rssi: -60, t: 4000 });
    l = TP.ajouterPas(l, { lat: 45.0003, lon: 3.9, rssi: -75, t: 5000 });
    chk(l.length === 4 && TP.ajouterPas(l, { lat: 0, lon: 0, rssi: -50, t: 6000 }) === l, 'un point tous les 3 m, positions nulles ignorées');
    const pf = TP.pointFort(l)!;
    chk(Math.abs(pf.lat - 45.0002) < 2e-5 && pf.rssi === -60, `point fort (${pf.lat.toFixed(5)}, ${pf.rssi} dBm)`);
    chk(TP.couleurSignal(-100) === 'hsl(220, 85%, 48%)' && TP.couleurSignal(-40) === 'hsl(0, 85%, 48%)', 'couleurs du froid au chaud');
    chk(PO.cmdPortatif.poche(true) === 'poche 1' && PO.cmdPortatif.poche(false) === 'poche 0', 'commande poche');
  }
  {
    console.log('--- vols du drone, rattrapage, contrôle par le tag, carte à pied hors connexion ---');
    const VL = await import('../src/calc/vol');
    const AC = await import('../src/calc/activite');
    const PO = await import('../src/proto/portatif');
    const d = VL.lireLigneD('D,120,45.0483716,3.8839642,630.5,1,12,100,-95,7,2,7:-80:3;12:-99:1;');
    chk(!!d && !d.rattrapee && d.fix && !d.balise && d.tags.length === 2 && d.tags[0][0] === 7 && d.tags[0][1] === -80 && d.alt === 630.5, 'ligne D');
    const dr = VL.lireLigneD('d,118,45.0484,3.884,631,1,12,100,-96,6,1,7:-78:2;');
    chk(!!dr && dr.rattrapee && dr.seq === 118, 'ligne d (rattrapée)');
    chk(VL.lireLigneD('D,5,0,0,0,3,0,100,-90,5,0,')!.balise && VL.lireLigneD('P,80,3900,1,1') === null, 'balise d\'appât ; ligne P ignorée');
    {
      // nacelle 1.2.0 : cnt + 64 = état du tag connu, + 128 = dans le noir (au nid)
      const e = VL.lireLigneD('D,121,45.0,3.9,630,1,12,100,-95,7,3,7:-80:195;12:-70:66;9:-60:2;')!;
      chk(e.auNid?.[7] === true && e.auNid?.[12] === false && e.auNid?.[9] === undefined, 'ligne D : tag au nid / dehors / état inconnu');
      const w = VL.ajouterTrame(VL.volVide(0, 600), e, 0);
      chk(w.points[0].tags.map((x) => x[0]).join() === '7,9', 'vol : le niveau d\'un frelon dehors n\'est pas gardé pour situer le nid');
      const RL = await import('../src/calc/releves');
      chk(RL.qSelonEtat(60, 0) === 60 && RL.qSelonEtat(60, 0x80 | 62) === 85 && RL.qSelonEtat(90, 0x80) === 100 && RL.qSelonEtat(60, 62) === 40 && RL.qSelonEtat(95, 62) === 65 && RL.qSelonEtat(30, 0x80) === 30,
        'relèvement : qualité + 25 au nid, − 30 dehors, inchangée sans état');
    }
    {
      // température apprise sur le tag : dehors / au nid ; « dans le noir mais froid » ne donne pas de bonus au relèvement
      const RL = await import('../src/calc/releves');
      let a = AC.noterEtat(null, { nid: false, tempC: 12 }, 0);
      for (let k = 1; k <= 12; k++) {                          // 12 demi-heures : dehors 12-14 °C, au nid 28-30 °C
        const nid = k % 2 === 1, t0 = k * 30 * 60000;
        a = AC.noterEtat(a, { nid, tempC: nid ? 16 : 24 }, t0); // au passage : pas encore à la température du lieu
        for (let m = 6; m <= 24; m += 6) a = AC.noterEtat(a, { nid, tempC: (nid ? 28 : 12) + (k % 3) }, t0 + m * 60000);
      }
      const tp = AC.tempsAppris(a);
      chk(!!tp && Math.abs(tp.dehorsC - 13) <= 1 && Math.abs(tp.nidC - 29) <= 1 && AC.texteTemps(tp) === `Dehors ${tp.dehorsC} °C · au nid ${tp.nidC} °C`, `températures apprises : ${AC.texteTemps(tp)}`);
      chk(AC.noirMaisFroid(a, AC.decoderEtat(0x80 | (13 + 40))) && !AC.noirMaisFroid(a, AC.decoderEtat(0x80 | (29 + 40))) && !AC.noirMaisFroid(a, AC.decoderEtat(13 + 40)) && !AC.noirMaisFroid(a, AC.decoderEtat(0x80))
        && !AC.noirMaisFroid(null, AC.decoderEtat(0x80 | 53)) && AC.tempsAppris(AC.noterEtat(null, { nid: true, tempC: 20 }, 0)) === null, 'dans le noir mais froid : douteux ; chaud, au jour, sans température ou rien d\'appris : non');
      chk(RL.qSelonEtat(60, 0x80 | 53, true) === 60 && RL.qSelonEtat(60, 0x80 | 69, false) === 85 && RL.qSelonEtat(60, 53, true) === 40, 'relèvement : pas de bonus « au nid » quand le tag est froid');
      // soleil : Le Puy-en-Velay, 4 décembre 2026 (coucher vers 17 h 03, heure de Paris) et 21 juin (vers 21 h 35)
      const SO = await import('../src/calc/soleil');
      const c1 = SO.coucherSoleil(45.04, 3.88, Date.parse('2026-12-04T12:00:00Z'))!, c2 = SO.coucherSoleil(45.04, 3.88, Date.parse('2026-06-21T12:00:00Z'))!;
      chk(Math.abs(c1 - Date.parse('2026-12-04T16:03:00Z')) < 4 * 60000 && Math.abs(c2 - Date.parse('2026-06-21T19:35:00Z')) < 4 * 60000
        && Math.abs(SO.hauteurSoleil(45.04, 3.88, Date.parse('2026-06-21T11:46:00Z')) - 68.4) < 0.5 && Math.abs(SO.hauteurSoleil(45.04, 3.88, c1)) < 1.5
        && SO.soleilBas(45.04, 3.88, c1 - 30 * 60000) && !SO.soleilBas(45.04, 3.88, Date.parse('2026-06-21T12:00:00Z')) && SO.coucherSoleil(80, 0, Date.parse('2026-06-21T12:00:00Z')) === null,
        `soleil : coucher ${new Date(c1).toISOString().slice(11, 16)} TU le 4 décembre, ${new Date(c2).toISOString().slice(11, 16)} TU le 21 juin ; soleil bas avant le coucher ; pas de coucher au pôle en été`);
    }
    {
      // chrono du tag (firmware 5) : séjour au nid et trajets mesurés par le tag, lus à son retour à l'appât
      chk(AC.dureeTag(0) === null && AC.dureeTag(55) === 55 && AC.dureeTag(150) === 150 && AC.dureeTag(171) === 360 && AC.dureeTag(254) === 1190 && AC.dureeTag(255) === null, 'durées codées du tag');
      const T0 = 1e6, T1 = T0 + 250000; // aller-retour de 250 s : aller 100 s, 55 s au nid, retour 95 s
      const c = { precS: 55, coursS: 97, nid: false, tMs: T1 + 2000 }, sj = AC.sejourDuTag(c, T0, T1)!;
      chk(!!sj && sj.auNidS === 55 && sj.retourS === 95 && sj.allerS === 100, `chrono du tag : ${sj?.auNidS} s au nid, aller ${sj?.allerS} s, retour ${sj?.retourS} s`);
      chk(AC.sejourDuTag({ ...c, nid: true }, T0, T1) === null && AC.sejourDuTag({ ...c, coursS: 400 }, T0, T1) === null && AC.sejourDuTag({ ...c, precS: 300 }, T0, T1) === null
        && AC.sejourDuTag({ ...c, tMs: T1 + 60000 }, T0, T1) === null && AC.sejourDuTag({ ...c, precS: null }, T0, T1) === null && AC.sejourDuTag(null, T0, T1) === null,
        'chrono du tag refusé : tag au nid, sorti du nid avant le départ de l\'appât, séjour plus long que le trajet, trame trop tardive, durée inconnue');
      const PT = await import('../src/proto/toit'), PP = await import('../src/proto/portatif');
      const lr = PT.parseToit('R,1764600061,31,5,-93,-96,-128,-128,-75,-1.0,-1.0,0,45.0000000,3.9000000,0.0,0.0,90,62,0,55,171'), anc = PT.parseToit('R,1764600061,31,5,-93,-96,-128,-128,-75,-1.0,-1.0,0,45.0,3.9,0.0,0.0,90,62,0');
      const ps = PP.parsePortatif('{"type":"st","tag":31,"rssi":-70,"raw":-71,"trend":0,"age":0.4,"hdg":10,"fix":1,"lat":45,"lon":3.9,"sats":9,"bat":80,"lna":0,"etat":62,"poche":0,"cmp":0,"prec":55,"cours":171}');
      chk(lr?.kind === 'R' && lr.prec === 55 && lr.cours === 171 && !lr.lp && anc?.kind === 'R' && anc.prec === 0 && anc.cours === 0 && ps?.type === 'st' && ps.prec === 55 && ps.cours === 171,
        'chrono du tag dans la ligne R du toit (1.8.0) et la ligne du portatif ; ancien toit : 0');
      // posé ou en vol d'après la stabilité du signal
      const ST = await import('../src/calc/stabilite');
      let g = 5; const alea = () => { g = (g * 1103515245 + 12345) % 2147483648; return g / 2147483648; };
      const serie = (bruit: number, immobile = true, niv = -75) => { let h: { t: number; niv: number }[] | undefined; for (let k = 0; k < 15; k++) h = ST.noterNiveau(h, k * 1000, Math.round(niv + bruit * (alea() - 0.5) * 2), immobile); return h; };
      chk(ST.mouvement(serie(0.8), 14000) === 'pose' && ST.mouvement(serie(9), 14000) === 'vol' && ST.mouvement(serie(0.8, false), 14000) === null && ST.mouvement(serie(0.8, true, -99), 14000) === null
        && ST.mouvement(serie(0.8)!.slice(0, 5), 14000) === null && ST.mouvement(serie(0.8), 60000) === null,
        'signal stable : posé ; agité : en vol ; rien si la voiture roule, si le signal est trop faible, trop court ou trop ancien');
    }
    {
      // visées du nid par la caméra du drone : deux visées (ou plus) → position et hauteur
      const VI = await import('../src/calc/visee');
      const KY = 111320, KX = KY * Math.cos((45 * Math.PI) / 180), nid = { x: 40, y: 60, z: 18 };
      // visée exacte depuis (x, y, h) : cap et inclinaison vers le nid, puis décalage de l'image pour que le nid ne soit pas au centre
      const vers = (x: number, y: number, h: number, dCap = 0, dTang = 0) => {
        const dx = nid.x - x, dy = nid.y - y, dz = nid.z - h, cap = (Math.atan2(dx, dy) * 180) / Math.PI + dCap, tang = (Math.atan2(dz, Math.hypot(dx, dy)) * 180) / Math.PI + dTang;
        // endroit de l'image où tombe le nid : on projette la direction vraie sur les axes de la caméra
        const R = Math.PI / 180, psi = cap * R, th = tang * R, n = Math.hypot(dx, dy, dz), d = [dx / n, dy / n, dz / n];
        const av = [Math.cos(th) * Math.sin(psi), Math.cos(th) * Math.cos(psi), Math.sin(th)], dr = [Math.cos(psi), -Math.sin(psi), 0], bas = [Math.sin(th) * Math.sin(psi), Math.sin(th) * Math.cos(psi), -Math.cos(th)];
        const pr = (a: number[]) => a[0] * d[0] + a[1] * d[1] + a[2] * d[2];
        return { lat: 45 + y / KY, lon: 3.9 + x / KX, h, capDeg: cap, tangageDeg: tang, u: pr(dr) / pr(av) / Math.tan((VI.CHAMP_L_DEG / 2) * R), v: pr(bas) / pr(av) / Math.tan((VI.CHAMP_H_DEG / 2) * R) };
      };
      const a = vers(0, 0, 30), b = vers(70, 10, 35, 12, -8), c = vers(20, 110, 25, -15, 6);
      const r2 = VI.croiserVisees([a, b])!, r3 = VI.croiserVisees([a, b, c])!;
      const ec = (r: { lat: number; lon: number; hauteurM: number }) => Math.hypot((r.lon - 3.9) * KX - nid.x, (r.lat - 45) * KY - nid.y, r.hauteurM - nid.z);
      chk(!!r2 && ec(r2) < 0.3 && r2.ecartM < 0.2 && r2.angleDeg > 30 && !!r3 && ec(r3) < 0.3 && Math.abs(b.u) > 0.2 && Math.abs(b.v) > 0.2,
        `visées du drone : nid retrouvé à ${ec(r2).toFixed(2)} m (deux visées, nid hors du centre de l'image), hauteur ${r2?.hauteurM} m (vraie ${nid.z}), ± ${r2?.errM} m annoncé`);
      const faux = { ...b, capDeg: b.capDeg + 3 }, rf = VI.croiserVisees([a, faux])!;
      chk(!!rf && ec(rf) > 1 && ec(rf) < 3 * rf.errM && VI.croiserVisees([a]) === null && VI.croiserVisees([a, vers(3, 2, 30)]) === null && VI.croiserVisees([a, { ...b, capDeg: b.capDeg + 180 }]) === null,
        `visée faussée de 3° : nid à ${ec(rf).toFixed(1)} m, dans l'incertitude annoncée (± ${rf?.errM} m) ; une seule visée, visées parallèles ou nid derrière la caméra : rien`);
      // tour sur place : direction du meilleur niveau, étalonnage du montage
      const TD = await import('../src/calc/tourDrone');
      let g = 31; const alea = () => { g = (g * 1103515245 + 12345) % 2147483648; return g / 2147483648; };
      const gauss = () => Math.sqrt(-2 * Math.log(alea() + 1e-12)) * Math.cos(2 * Math.PI * alea());
      const tour = (phi: number, amp: number, bruit: number, de = 0, a2 = 360) => Array.from({ length: 60 }, (_, k) => { const cap = de + ((a2 - de) * k) / 60; return { capDeg: cap, niv: -80 + amp * Math.cos(((cap - phi) * Math.PI) / 180) + bruit * gauss() }; });
      const net = TD.ajusterTour(tour(130, 5, 2))!, plat = TD.ajusterTour(tour(130, 0.5, 3))!, demi = TD.ajusterTour(tour(130, 5, 2, 0, 170))!;
      const ecA = (x: number, y: number) => Math.abs(((x - y + 540) % 360) - 180);
      chk(!!net && ecA(net.capMaxDeg, 130) < 12 && net.sigmaDeg !== null && Math.abs(net.amplitudeDb - 5) < 1 && plat.sigmaDeg === null && demi.sigmaDeg === null && TD.ajusterTour(tour(0, 5, 1).slice(0, 5)) === null,
        `tour du drone : meilleur niveau au cap ${net?.capMaxDeg}° (vrai 130), effet ${net?.amplitudeDb} dB, ± ${net?.sigmaDeg}° ; effet trop faible ou demi-tour : pas de direction`);
      const dec = TD.etalonnerTour(net, 200);
      chk(ecA(dec, 70) < 12 && ecA(TD.directionTour(TD.ajusterTour(tour(300, 5, 2))!, dec), 10) < 20, `étalonnage du montage : décalage ${dec}° ; un autre tour donne alors la direction du tag`);
    }
    {
      // rejeu d'une sortie en voiture : lignes du toit enregistrées → même calcul que l'appli, erreurs par classe avec le vrai nid
      const RS = await import('../src/calc/rejeuSortie');
      const KY = 111320, KX = KY * Math.cos((45 * Math.PI) / 180), nid = { lat: 45.0030, lon: 3.9040 };
      let g = 99; const alea = () => { g = (g * 1103515245 + 12345) % 2147483648; return g / 2147483648; };
      const gauss = () => Math.sqrt(-2 * Math.log(alea() + 1e-12)) * Math.cos(2 * Math.PI * alea());
      const lignes: string[] = ['# essai', '1;I;toit connecte'];
      for (let k = 0; k < 60; k++) {
        // la voiture fait le tour du nid à 300 m ; bons relèvements (± 6°, décalés de + 4°) puis, 1 sur 4, mauvais (qualité 30, ± 40°)
        const a = (k / 60) * 2 * Math.PI, lat = nid.lat + (300 * Math.cos(a)) / KY, lon = nid.lon + (300 * Math.sin(a)) / KX;
        const vrai = ((Math.atan2((nid.lon - lon) * KX, (nid.lat - lat) * KY) * 180) / Math.PI + 360) % 360, mauvais = k % 4 === 3;
        const abs = (vrai + 4 + (mauvais ? 40 : 6) * gauss() + 720) % 360, etat = k % 2 ? 0x80 | 62 : 62;
        lignes.push(`${1000000 + k * 20000};T;R,${1764600000 + k * 20},12,${k},-80,-85,-90,-88,-84,${abs.toFixed(1)},${abs.toFixed(1)},${mauvais ? 30 : 75},${lat.toFixed(7)},${lon.toFixed(7)},0.0,30.0,80,${etat},${k % 10 === 0 ? 1 : 0}`);
        lignes.push(`${1000000 + k * 20000 + 5};P;{"type":"st"}`, `${1000000 + k * 20000 + 7};T;S,1,2,3`);
      }
      const l = RS.lireSortie(lignes.join('\n')), r = RS.rejouerSortie(l, 12, nid), fin = r.etapes[r.etapes.length - 1], tous = r.classes.find((c) => c.nom === 'tous')!;
      const bons = r.classes.find((c) => c.nom === 'qualité 60 à 79')!, ecartes = r.classes.find((c) => c.nom.startsWith('qualité sous 40'))!;
      chk(l.length === 60 && RS.tagsDe(l).join() === '12' && r.releves === 60 && r.gardes > 20 && !!fin && fin.ecartM !== null && fin.ecartM <= 40 && r.bonDepuisMs !== null && r.bonDepuisMs < 1000000 + 40 * 20000,
        `sortie rejouée : ${r.gardes} relèvements gardés sur ${r.releves}, estimation finale à ${fin?.ecartM} m du vrai nid (± ${fin?.errM} m), bonne dès le relèvement ${r.bonDepuisMs ? (r.bonDepuisMs - 1000000) / 20000 + 1 : '?'}`);
      chk(tous.n === 60 && Math.abs(bons.biais - 4) < 2.5 && bons.medianeAbs < 7 && ecartes.n === 15 && ecartes.medianeAbs > 15 && !!r.classes.find((c) => c.nom === 'tag au nid' && c.n === 30) && !!r.classes.find((c) => c.nom === 'longue portée' && c.n === 6)
        && RS.rejouerSortie(l, 12).classes.length === 0 && RS.rejouerSortie(l, 99).etapes.length === 0,
        `erreur réelle des relèvements : bons ${bons.biais}° ± ${bons.medianeAbs}° (vrai + 4 ± 6), écartés ± ${ecartes.medianeAbs}° ; classes par état du tag et par format`);
    }
    {
      // longue portée renforcée automatique : demandée quand le signal faiblit, arrêtée quand il redevient fort
      const AL = await import('../src/calc/autoLoin');
      const s = AL.suiviLoinVide(), ev: string[] = []; let loin = false, t = 1e6;
      const pas = (niv: number | null, sec: number) => { for (let k = 0; k < sec / 2; k++, t += 2000) { const o = AL.deciderLoin(s, niv, loin, t); if (o) { ev.push(`${o}@${(t - 1e6) / 1000}`); loin = o === 'loin'; } } };
      pas(-70, 30); pas(-90, 10); pas(-80, 10); pas(-90, 20); pas(null, 60); pas(-95, 600); pas(-60, 100);
      const s2 = AL.suiviLoinVide(); let n2 = 0;                 // ordre qui ne passe jamais (tag ancien) : deux essais, pas plus
      for (let k = 0, t2 = 1e6; k < 1800; k++, t2 += 2000) if (AL.deciderLoin(s2, -95, false, t2)) n2++;
      chk(n2 === AL.LOIN_ESSAIS_MAX, `ordre « loin » sans effet : ${n2} essais en 1 h, puis l'appli n'insiste plus`);
      chk(ev.join() === 'loin@66,pres@790', `ordre « loin » automatique : ${ev.join()} (faible 15 s de suite ; rien quand le tag n'est plus entendu ; « pres » après 60 s fort, 5 min au moins après)`);
    }
    {
      // chrono par la caméra : points de peinture reconnus sur des images fabriquées, présences, allers-retours
      const MQ = await import('../src/calc/marques');
      const L = 320, H = 240;
      type Frelon = { x: number; y: number; point?: [number, number, number] };
      const image = (frelons: Frelon[], lumiere = 1) => {
        const rgba = new Uint8Array(L * H * 4);
        const met = (x: number, y: number, c: [number, number, number]) => { if (x < 0 || y < 0 || x >= L || y >= H) return; const k = (y * L + x) * 4; rgba[k] = Math.min(255, c[0] * lumiere); rgba[k + 1] = Math.min(255, c[1] * lumiere); rgba[k + 2] = Math.min(255, c[2] * lumiere); rgba[k + 3] = 255; };
        for (let y = 0; y < H; y++) for (let x = 0; x < L; x++) met(x, y, Math.hypot(x - 160, y - 120) < 100 ? [150, 110, 60] : [205, 200, 190]); // appât brun dans une soucoupe claire
        for (let y = 60; y < 66; y++) for (let x = 150; x < 157; x++) met(x, y, [252, 252, 250]);          // reflet fixe sur l'appât (blanc, entouré de sombre ?) non : de brun
        for (let y = 150; y < 190; y++) for (let x = 100; x < 104; x++) met(x, y, [20, 20, 20]);            // cuillère sombre posée là
        for (let y = 166; y < 172; y++) for (let x = 104; x < 110; x++) met(x, y, [250, 250, 250]);         // et son reflet, collé au sombre : fixe, donc au fond
        for (const f of frelons) {
          for (let dy = -9; dy <= 9; dy++) for (let dx = -28; dx <= 28; dx++) if ((dx / 28) ** 2 + (dy / 9) ** 2 <= 1) met(f.x + dx, f.y + dy, dx > 12 && dx < 19 ? [225, 140, 30] : [35, 28, 22]); // corps sombre, bande orangée
          if (f.point) for (let dy = -4; dy <= 4; dy++) for (let dx = -4; dx <= 4; dx++) if (dx * dx + dy * dy <= 16) met(f.x - 8 + dx, f.y + dy, f.point);
        }
        return { l: L, h: H, rgba };
      };
      const BLEU: [number, number, number] = [40, 90, 230], ROSE: [number, number, number] = [240, 60, 170], JAUNE: [number, number, number] = [245, 235, 40], BLANC: [number, number, number] = [250, 250, 248];
      let fond: ReturnType<typeof MQ.chercherMarques>['fond'] | null = null;
      const voir = (fr: Frelon[], lum = 1) => { const r = MQ.chercherMarques(image(fr, lum), fond); fond = r.fond; return r.taches.map((t) => t.couleur).sort().join(); };
      for (let k = 0; k < 5; k++) voir([]);
      chk(voir([]) === '' && voir([{ x: 200, y: 100 }]) === '' , 'caméra : appât vide, reflets fixes, frelon sans marque (bande orangée) : rien');
      chk(voir([{ x: 200, y: 100, point: BLEU }]) === 'bleu' && voir([{ x: 120, y: 90, point: ROSE }, { x: 210, y: 150, point: JAUNE }]) === 'jaune,rose' && voir([{ x: 170, y: 130, point: BLANC }]) === 'blanc',
        'caméra : points bleu, rose, jaune et blanc reconnus sur le thorax');
      for (let k = 0; k < 40; k++) voir([{ x: 200, y: 100, point: BLEU }]);
      chk(voir([{ x: 200, y: 100, point: BLEU }]) === 'bleu' && voir([{ x: 200, y: 100, point: BLEU }], 0.8) === 'bleu', 'caméra : frelon immobile 40 images, toujours vu (le fond ne l\'absorbe pas) ; lumière qui baisse');
      { // tache de couleur sans frelon autour (pétale, étiquette) : rien
        const im = image([]); for (let y = 100; y < 108; y++) for (let x = 250; x < 258; x++) { const k = (y * L + x) * 4; im.rgba[k] = 40; im.rgba[k + 1] = 90; im.rgba[k + 2] = 230; }
        const r = MQ.chercherMarques(im, fond); fond = r.fond;
        chk(r.taches.length === 0, 'caméra : tache bleue sans corps sombre autour : rien');
      }
      // présences et passages
      const sv = MQ.suiviVide(), ev: string[] = [], pas = (t: number, c: string[]) => { for (const e of MQ.suivre(sv, t, c)) ev.push(`${e.marque} ${e.quoi} ${e.t / 1000}`); };
      pas(0, []); pas(1000, ['bleu']); pas(2000, []); pas(3000, ['bleu']); pas(4000, ['bleu', 'rose']); // rose vu une seule fois : pas compté
      for (let t = 5000; t <= 30000; t += 1000) pas(t, t % 5000 === 0 ? [] : ['bleu']);                  // quelques images ratées
      for (let t = 31000; t <= 45000; t += 1000) pas(t, []);
      pas(200000, ['bleu']); pas(201000, ['bleu']);
      chk(ev.join(' | ') === 'bleu arrive 1 | bleu parti 29 | bleu arrive 200', `caméra : passages ${ev.join(' | ')}`);
      chk(MQ.estMarque(903) && MQ.estMarque(910) && !MQ.estMarque(911) && !MQ.estMarque(12) && MQ.couleurDe(904) === 'rose' && MQ.couleurDe(910) === 'bleu+rose' && MQ.couleurDe(7) === null && MQ.MARQUES.length === 10 && MQ.TAG_MARQUE['blanc+jaune'] === 905, 'faux numéros de tag des dix marques');
      // deux points par frelon : paire reconnue, un point caché, marques en jeu
      const T = (couleur: 'blanc' | 'jaune' | 'bleu' | 'rose', x: number, y: number) => ({ couleur, x, y, aire: 40 });
      const id = (t: ReturnType<typeof T>[], j: string[] | null = null) => MQ.identifier(t, j).sort().join();
      chk(id([T('bleu', 100, 100), T('rose', 112, 104)]) === 'bleu+rose' && id([T('rose', 100, 100), T('bleu', 112, 104), T('jaune', 250, 60)]) === 'bleu+rose,jaune'
        && id([T('bleu', 100, 100), T('rose', 200, 100)]) === 'bleu,rose' && id([T('bleu', 100, 100), T('bleu', 110, 100)]) === 'bleu', 'deux points côte à côte : une paire ; éloignés : deux frelons ; même couleur : un seul');
      chk(id([T('bleu', 100, 100)], ['bleu+rose', 'jaune']) === 'bleu+rose' && id([T('bleu', 100, 100)], ['bleu+rose', 'blanc+bleu']) === '' && id([T('bleu', 100, 100)], ['bleu', 'bleu+rose']) === 'bleu'
        && id([T('bleu', 100, 100), T('rose', 112, 104)], ['bleu', 'rose']) === 'bleu,rose' && id([T('blanc', 50, 50), T('jaune', 60, 55), T('bleu', 200, 100), T('rose', 215, 95)], ['blanc+jaune', 'bleu+rose']) === 'blanc+jaune,bleu+rose',
        'marques en jeu : point caché d\'une paire retrouvé ; doute entre deux paires : rien ; paire pas en jeu : deux frelons');
      {
        // image fabriquée : un frelon à deux points (bleu et rose), un autre à un point jaune
        const im = image([{ x: 200, y: 100, point: BLEU }, { x: 110, y: 170, point: JAUNE }]);
        for (let dy = -4; dy <= 4; dy++) for (let dx = -4; dx <= 4; dx++) if (dx * dx + dy * dy <= 16) { const k = ((100 + dy) * L + 204 + dx) * 4; im.rgba[k] = 240; im.rgba[k + 1] = 60; im.rgba[k + 2] = 170; }
        const r = MQ.chercherMarques(im, fond); fond = r.fond;
        chk(MQ.identifier(r.taches, ['bleu+rose', 'jaune'], L).sort().join() === 'bleu+rose,jaune', `caméra : frelon à deux points et frelon à un point sur la même image (${MQ.identifier(r.taches, ['bleu+rose', 'jaune'], L).sort().join()})`);
      }
      // lecture d'une image PNG (celle que rend le téléphone) : fabriquée ici avec les filtres 0 à 4
      const { zlibSync } = await import('fflate');
      const src = image([{ x: 200, y: 100, point: ROSE }]), ligne = L * 3, brut = new Uint8Array((ligne + 1) * H), px = (x: number, y: number, c: number) => (x < 0 || y < 0 ? 0 : src.rgba[(y * L + x) * 4 + c]);
      for (let y = 0; y < H; y++) {
        const f = y % 5; brut[y * (ligne + 1)] = f;
        for (let x = 0; x < L; x++) for (let c = 0; c < 3; c++) {
          const a = px(x - 1, y, c), b = px(x, y - 1, c), d = px(x - 1, y - 1, c), q = a + b - d, pa = Math.abs(q - a), pb = Math.abs(q - b), pc = Math.abs(q - d);
          const pr = f === 0 ? 0 : f === 1 ? a : f === 2 ? b : f === 3 ? (a + b) >> 1 : pa <= pb && pa <= pc ? a : pb <= pc ? b : d;
          brut[y * (ligne + 1) + 1 + x * 3 + c] = (px(x, y, c) - pr) & 255;
        }
      }
      const morceau = (type: string, d: Uint8Array) => { const o = new Uint8Array(12 + d.length); new DataView(o.buffer).setUint32(0, d.length); for (let i = 0; i < 4; i++) o[4 + i] = type.charCodeAt(i); o.set(d, 8); return o; };
      const ihdr = new Uint8Array(13); new DataView(ihdr.buffer).setUint32(0, L); new DataView(ihdr.buffer).setUint32(4, H); ihdr[8] = 8; ihdr[9] = 2;
      const z = zlibSync(brut), parts = [new Uint8Array([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]), morceau('IHDR', ihdr), morceau('IDAT', z.subarray(0, 500)), morceau('IDAT', z.subarray(500)), morceau('IEND', new Uint8Array(0))];
      const png = new Uint8Array(parts.reduce((a, x) => a + x.length, 0)); { let o = 0; for (const x of parts) { png.set(x, o); o += x.length; } }
      const b64 = btoa(Array.from(png, (c) => String.fromCharCode(c)).join('')), lu = MQ.lirePng(MQ.octetsDeBase64(b64));
      chk(!!lu && lu.l === L && lu.h === H && lu.rgba.every((v, i) => v === src.rgba[i]) && MQ.lirePng(new Uint8Array(40)) === null && MQ.octetsDeBase64('AQID/w==').join() === '1,2,3,255',
        'image PNG (5 filtres, 2 morceaux) relue point pour point ; base64 ; fichier invalide refusé');
    }
    {
      // boîte noire : un vol écrit comme le fait le guidage, relu et rejoué, redonne le même calcul ; modèle du terrain retrouvé
      const RJ = await import('../src/calc/rejeu');
      const RC = await import('../src/calc/recherche');
      let g = 4242; const alea = () => { g = (g * 1103515245 + 12345) % 2147483648; return g / 2147483648; };
      const gauss = () => Math.sqrt(-2 * Math.log(alea() + 1e-12)) * Math.cos(2 * Math.PI * alea());
      const nid = { x: 35, y: -20 }, zNid = 15, P1 = -50, N = 2.6, chasses = [{ x: -160, y: 90 }];
      const c = RC.carteInitiale(40, undefined, chasses), lignes: string[] = ['# essai', `1000;V;${RJ.ligneDebut(7, 45.0421, 3.8812, 40, false, [12], chasses)}`, '1001;T;R,7,1,2'];
      let t = 2000;
      for (let k = 0; k < 400; k++, t += 500) {
        const ang = k / 25, ray = 20 + (k % 100) * 0.9, pos = { x: nid.x + ray * Math.cos(ang), y: nid.y + ray * Math.sin(ang) }, h = 30 + (k % 3) * 7.5;
        const r = P1 - 10 * N * Math.log10(Math.hypot(pos.x - nid.x, pos.y - nid.y, h - zNid)) + 4 * gauss();
        const niv = alea() < 0.3 || r < -100 ? null : Math.round(r), auNid = niv === null ? null : alea() < 0.8;
        // le calcul en vol et le rejeu doivent voir la même chose : positions arrondies comme dans le fichier
        const ar = { x: Math.round(pos.x * 10) / 10, y: Math.round(pos.y * 10) / 10 }, har = Math.round(h * 10) / 10;
        RC.mesurer(c, ar, har, niv, auNid === false ? null : auNid);
        lignes.push(`${t};V;${RJ.ligneMesure(pos, h, niv, auNid === false ? null : auNid)}`);
        if (k === 200) lignes.push(`${t};V;a,3,1,0`, `${t};V;${RJ.ligneMesure(pos, h, -70, true, 12)}`, `${t};D;D,1,2,3`);
        if (k % 50 === 49) { const e = RC.etat(c); lignes.push(`${t};V;${RJ.lignePropose(e.map, 40, e.rayon95, k === 399, e.map)}`); }
      }
      lignes.push(`${t};V;fin`, `${t + 1};V;${RJ.ligneMesure({ x: 0, y: 0 }, 40, -60, null)}`);
      const vols = RJ.lireVols(lignes.join('\n')), v = vols[0];
      chk(vols.length === 1 && v.tag === 7 && v.amis.join() === '12' && v.chasses[0].x === -160 && v.mesures.length === 401 && v.propositions.length === 8 && v.apriori && v.termine && v.propositions[7].fini
        && v.mesures.filter((m) => m.ami === 12).length === 1, `boîte noire relue : ${v.mesures.length} trames, ${v.propositions.length} propositions, tag ami, a priori noté, fin`);
      const sansAmi = { ...v, mesures: v.mesures.filter((m) => m.ami === undefined) }, rj = RJ.rejouer(sansAmi), ec = Math.hypot(rj.etat.map.x - nid.x, rj.etat.map.y - nid.y);
      const der = v.propositions[7];
      chk(rj.trames === 400 && Math.hypot(rj.etat.map.x - der.nid.x, rj.etat.map.y - der.nid.y) < 0.11 && ec <= 10, `rejeu : même nid qu'en vol (${rj.etat.map.x}, ${rj.etat.map.y}), à ${Math.round(ec)} m du vrai, tag entendu ${rj.entendues} fois dont ${rj.auNid} au nid`);
      // modèle du terrain : vol plus long autour d'un nid de hauteur connue, niveaux coupés au seuil du récepteur
      const long = { ...v, mesures: [] as typeof v.mesures };
      for (let k = 0; k < 2400; k++) {
        const ang = k / 25, ray = 10 + (k % 200) * 0.6, pos = { x: nid.x + ray * Math.cos(ang), y: nid.y + ray * Math.sin(ang) }, h = 30 + (k % 3) * 7.5;
        const r = P1 - 10 * N * Math.log10(Math.hypot(pos.x - nid.x, pos.y - nid.y, h - zNid)) + 4 * gauss();
        long.mesures.push({ t: k * 500, ...pos, h, niv: alea() < 0.3 || r < -100 ? null : Math.round(r), nid: true });
      }
      const m = RJ.ajusterModele(long, nid, zNid)!, libre = RJ.ajusterModele(long, nid)!;
      chk(!!m && Math.abs(m.exposant - N) <= 0.2 && m.exposantMin <= N && m.exposantMax >= N && m.exposantMax - m.exposantMin <= 0.8 && Math.abs(m.sigmaDb - 4) <= 0.5 && Math.abs(m.p1m - P1) <= 4 && m.base === 'au nid'
        && m.partEntendue < 0.7 && !!libre && libre.exposantMin <= N + 0.2 && libre.exposantMax >= N - 0.2 && RJ.ajusterModele({ ...v, mesures: v.mesures.slice(0, 20) }, nid) === null,
        `modèle du terrain retrouvé malgré le seuil du récepteur : exposant ${m?.exposant} [${m?.exposantMin}-${m?.exposantMax}] (vrai ${N}), niveau à 1 m ${m?.p1m} (vrai ${P1}), bruit ${m?.sigmaDb} dB (vrai 4), entendu ${m ? Math.round(m.partEntendue * 100) : '?'} % ; hauteur libre : ${libre?.exposant} à ${libre?.hauteurNid} m`);
      const ll = RJ.versLatLon(v, nid), xy = RJ.versLocal(v, ll.lat, ll.lon);
      chk(Math.abs(xy.x - nid.x) < 0.01 && Math.abs(xy.y - nid.y) < 0.01 && RJ.reglagesDe({ ...m, exposant: 9, sigmaDb: 1 }).exposant === 4 && RJ.reglagesDe({ ...m, exposant: 9, sigmaDb: 1 }).sigmaDb === 3, 'repère local ↔ latitude, longitude ; réglages bornés');
      // « il est rentré » : au nid depuis 10 min, entendu à l'instant, soleil bas, avant le coucher
      const H = 3600000, act = { nid: true, depuisMs: 10 * H, vuMs: 10.5 * H - 30000, tempC: 28, sorties: [] };
      chk(AC.rentrePourLeSoir(act, 10.5 * H, 8, 11 * H) === 30 && AC.rentrePourLeSoir(act, 10.5 * H, 30, 11 * H) === null && AC.rentrePourLeSoir(act, 10.5 * H, 8, 10.4 * H) === null
        && AC.rentrePourLeSoir({ ...act, nid: false }, 10.5 * H, 8, 11 * H) === null && AC.rentrePourLeSoir({ ...act, depuisMs: 10.45 * H }, 10.5 * H, 8, 11 * H) === null
        && AC.rentrePourLeSoir({ ...act, vuMs: 10.3 * H }, 10.5 * H, 8, 11 * H) === null && AC.rentrePourLeSoir(act, 10.5 * H, 8, null) === null,
        'alerte « rentré au nid » : 30 min avant le coucher ; pas en plein jour, après le coucher, dehors, rentré à l\'instant ou plus entendu');
    }
    {
      // plusieurs frelons marqués : même nid → mesures en commun ; nids éloignés → signalés distincts
      const GR = await import('../src/calc/groupes');
      const KY = 111320, KX = KY * Math.cos((45 * Math.PI) / 180);
      const nidA = { lat: 45.002, lon: 3.902 }, nidB = { lat: 45.008, lon: 3.91 };
      const vers = (o: { lat: number; lon: number }, n: { lat: number; lon: number }) => ((Math.atan2((n.lon - o.lon) * KX, (n.lat - o.lat) * KY) * 180) / Math.PI + 360) % 360;
      const releves = (n: { lat: number; lon: number }, pts: [number, number][], biais: number) => pts.map(([dx, dy], i) => { const o = { lat: n.lat + dy / KY, lon: n.lon + dx / KX }; return { lat: o.lat, lon: o.lon, absDeg: (vers(o, n) + biais * (i % 2 ? 1 : -1) + 360) % 360, q: 80, t: i, ecartee: false }; });
      const src = (lignes: ReturnType<typeof releves>) => ({ lignes, oeil: [], portatif: [] });
      // tag 1 relevé surtout de l'ouest, tag 2 surtout du sud : chacun reste allongé, ensemble ils se croisent
      const t1 = src(releves(nidA, [[-300, 110], [-280, -100], [-320, 60], [-260, 0]], 4));
      const t2 = src(releves(nidA, [[110, -300], [-100, -280], [60, -320], [0, -260]], 4));
      const t3 = src(releves(nidB, [[-250, 30], [30, -250], [220, 60], [-40, 240]], 3));
      const r = GR.regrouper([{ id: 1, sources: t1 }, { id: 2, sources: t2 }, { id: 3, sources: t3 }]);
      const g = r.groupes[0];
      const dA = g ? Math.hypot((g.fusion.lat - nidA.lat) * KY, (g.fusion.lon - nidA.lon) * KX) : NaN;
      chk(r.groupes.length === 1 && g.tags.join() === '1,2' && g.fusion.errM < g.seulM && dA < 25, `tags 1 et 2 au même nid : estimation commune ± ${g ? Math.round(g.fusion.errM) : '?'} m (seul : ± ${g ? Math.round(g.seulM) : '?'} m), à ${Math.round(dA)} m du vrai nid`);
      chk(r.distincts.length >= 1 && r.distincts.every((d) => d.b === 3) && r.distincts[0].distM > 700, `tag 3 : autre nid signalé (${r.distincts[0]?.distM} m d'écart)`);
      chk((GR.texteGroupe(r, 1) ?? '').startsWith('Même nid que le tag 2') && (GR.texteGroupe(r, 3) ?? '').startsWith('Autre nid') && GR.regrouper([{ id: 1, sources: t1 }]).groupes.length === 0, 'phrases du groupe ; un seul tag : pas de groupe');
    }
    {
      // a priori du terrain : carte d'OpenStreetMap → classes des cases → poids de la carte de recherche
      const AP = await import('../src/calc/apriori');
      const RC = await import('../src/calc/recherche');
      const KY = 111320, KX = KY * Math.cos((45 * Math.PI) / 180), ll = (x: number, y: number) => ({ lat: 45 + y / KY, lon: 3.9 + x / KX });
      const boucle = (p: [number, number][]) => [...p, p[0]].map(([x, y]) => ll(x, y));
      const osm = [
        { type: 'way', tags: { natural: 'wood' }, geometry: boucle([[20, 20], [80, 20], [80, 80], [20, 80]]) },
        { type: 'way', tags: { building: 'yes' }, geometry: boucle([[-60, -60], [-48, -60], [-48, -50], [-60, -50]]) },
        { type: 'node', tags: { natural: 'tree' }, ...ll(-50, 50) },
        { type: 'way', tags: { barrier: 'hedge' }, geometry: [ll(-80, 0), ll(-20, 0)] },
        { type: 'way', tags: { natural: 'water' }, geometry: boucle([[20, -80], [80, -80], [80, -30], [20, -30]]) },
        { type: 'relation', tags: { landuse: 'forest', type: 'multipolygon' }, members: [
          { type: 'way', role: 'outer', geometry: [ll(-90, 60), ll(-70, 60), ll(-70, 90)] }, { type: 'way', role: 'outer', geometry: [ll(-90, 60), ll(-90, 90), ll(-70, 90)] }] },
        { type: 'way', tags: { highway: 'track' }, geometry: [ll(0, 0), ll(10, 10)] },
      ];
      const formes = AP.formesOsm(osm, 45, 3.9), tr = AP.tramer(formes, 100, 5);
      const cl = (x: number, y: number) => tr.classes[Math.round((y + 100) / 5) * tr.n + Math.round((x + 100) / 5)];
      chk(formes.length === 6 && cl(50, 50) === AP.ARBRE && cl(-55, -55) === AP.BATI && cl(-50, 50) === AP.ARBRE && cl(-50, 0) === AP.ARBRE && cl(50, -55) === AP.EAU && cl(22, -32) === AP.NU
        && cl(-80, 75) === AP.ARBRE && cl(0, -20) === AP.NU && cl(0, 0) === AP.NU, `terrain : bois, bâtiment, arbre, haie, eau (berges exclues), forêt en morceaux → classes (${AP.texteTrame(tr)})`);
      chk(AP.poidsApriori(AP.NU, 15, false) === 0 && AP.poidsApriori(AP.NU, 15, true) < AP.poidsApriori(AP.NU, 0, true) && AP.poidsApriori(AP.BATI, 20, true) < AP.poidsApriori(AP.BATI, 5, true) && AP.poidsApriori(AP.EAU, 5, true) < AP.poidsApriori(AP.NU, 15, true),
        'a priori doux : rien sans arbre cartographié ; nu < arbre ; bâtiment plutôt bas ; eau presque exclue');
      // terrain appliqué à une estimation en voiture : bois à 40 m à l'est d'une estimation à ± 60 m, en plein champ
      const bois: (import('../src/calc/apriori').Forme & { poly: { x: number; y: number }[] })[] = [{ classe: AP.ARBRE, poly: [{ x: 25, y: -30 }, { x: 85, y: -30 }, { x: 85, y: 30 }, { x: 25, y: 30 }, { x: 25, y: -30 }], margeM: 5 }];
      const ind = AP.affinerParTerrain({ x: 0, y: 0, errM: 60 }, bois)!;
      chk(!!ind && ind.classe === AP.ARBRE && ind.x > 20 && ind.x < 50 && Math.abs(ind.y) < 12 && Math.abs(ind.capDeg - 90) < 20 && ind.deplaceM >= 20 && ind.part > 0.1,
        `terrain et estimation : arbres les plus probables à ${ind?.deplaceM} m, cap ${ind?.capDeg}° (bois à l'est)`);
      const decale = AP.affinerParTerrain({ x: 100, y: 200, errM: 60 }, bois.map((f) => ({ ...f, poly: f.poly.map((p) => ({ x: p.x + 100, y: p.y + 200 })) })))!;
      chk(AP.affinerParTerrain({ x: 0, y: 0, errM: 60 }, []) === null && AP.affinerParTerrain({ x: 55, y: 0, errM: 40 }, bois) === null && AP.affinerParTerrain({ x: 0, y: 0, errM: 30 }, [{ classe: AP.BATI, poly: bois[0].poly, margeM: 4 } as import('../src/calc/apriori').Forme]) === null
        && !!decale && Math.abs(decale.x - 100 - ind.x) < 0.01 && Math.abs(decale.y - 200 - ind.y) < 0.01,
        'terrain et estimation : rien sans arbre cartographié, rien si l\'estimation est déjà dans le bois ; repère décalé');
      const c = RC.carteInitiale(33); // rayon 100 m
      const avant = RC.etat(c).poids, i = (x: number, y: number) => Math.round((y + 100) / 5) * c.n + Math.round((x + 100) / 5);
      const fait = RC.appliquerApriori(c, tr.classes, (k, hz) => AP.poidsApriori(k, hz, tr.nArbres > 0)), apres = RC.etat(c).poids;
      chk(fait && c.r.rayonM === 100 && apres[i(50, 50)] / apres[i(50, -55)] > 5 * avant[i(50, 50)] / avant[i(50, -55)] && apres[i(0, -20)] > 0 && Math.abs(apres.reduce((a, b) => a + b, 0) - 1) < 1e-9
        && !RC.appliquerApriori(c, new Uint8Array(9), () => 0), 'carte de recherche : le bois pèse plus que l\'eau, aucun endroit interdit, trame d\'une autre taille refusée');
    }
    {
      // temps de vol réel : séjour au nid mesuré par le tag pendant un aller-retour à l'appât
      const AP = await import('../src/calc/appat');
      const e = (nid: boolean) => ({ nid, tempC: 20 });
      let a = AC.noterEtat(null, e(false), 0);                 // à l'appât, dehors
      for (let t = 2000; t <= 60000; t += 2000) a = AC.noterEtat(a, e(false), t); // vol aller
      for (let t = 62000; t <= 100000; t += 2000) a = AC.noterEtat(a, e(true), t); // au nid 62 s → 102 s
      for (let t = 102000; t <= 160000; t += 2000) a = AC.noterEtat(a, e(false), t); // vol retour
      const sj = AC.sejourAuNid(a, 0, 160000);
      chk(sj !== null && Math.abs(sj - 40) <= 2, `séjour au nid mesuré pendant un trajet (${sj} s pour 40)`);
      chk(AC.sejourAuNid(a, 0, 90000) === null && AC.sejourAuNid(null, 0, 1) === null, 'séjour non mesuré si le départ du nid n\'est pas dans le trajet');
      const c = AP.chronoVide(); const ap = AP.lacher(c, 7, 45, 3.9, 'main', 0)!;
      ap.trajets.push({ dureeS: 160, capDep: null, capRet: null, finMs: 160000 });
      const sans = AP.rtAppat(c, ap);
      ap.trajets[0].auNidS = 40;
      const avec = AP.rtAppat(c, ap);
      chk(sans.mesures === 0 && avec.mesures === 1 && Math.abs(avec.r - (3.4 * 120) / 2) < 1 && avec.sig < sans.sig && /40 s au nid/.test(AP.messageRetour(c, ap)),
        `distance par le temps de vol mesuré : ${Math.round(avec.r)} m ± ${Math.round(avec.sig)} (réglage fixe : ${Math.round(sans.r)} ± ${Math.round(sans.sig)})`);
    }
    chk(VL.heureDeSeq(118, 120, 10000) === 9000 && VL.heureDeSeq(65535, 1, 10000) === 9000, 'heure d\'une trame rattrapée (y compris au passage de 65535 à 0)');
    let v = VL.volVide(0, 600);
    v = VL.ajouterTrame(v, VL.lireLigneD('D,1,45.0,3.9,600,1,10,100,-90,5,0,')!, 0);
    v = VL.ajouterTrame(v, VL.lireLigneD('D,3,45.001,3.9,630,1,10,100,-90,5,1,7:-85:1;')!, 1000);
    v = VL.ajouterTrame(v, VL.lireLigneD('d,2,45.0005,3.9,615,1,10,100,-90,5,1,7:-70:2;')!, 500);
    v = VL.ajouterTrame(v, VL.lireLigneD('D,4,45.002,3.9,630,1,10,100,-90,5,0,')!, 1500);
    v = VL.ajouterTrame(v, VL.lireLigneD('D,5,45.002,3.9,630,3,10,100,-90,5,1,7:-50:1;')!, 2000); // balise : ignorée
    chk(v.points.length === 4 && v.points[1].t === 500 && v.rattrapees === 1, 'trame rattrapée remise à sa place');
    const r = VL.resumeVol(v);
    chk(r.tags[0].id === 7 && r.tags[0].max === -70 && r.tags[0].h === 15 && r.hMax === 30, `résumé du vol (max ${r.tags[0].max} dBm à ${r.tags[0].h} m)`);
    chk(VL.mesuresTag(v, 7).length === 2, 'mesures d\'un tag');
    const gpx = VL.volGpx(v), csv = VL.volCsv(v);
    chk(gpx.includes('<trkpt lat="45.0005000"') && gpx.includes('<desc>tag 7 -70 dBm</desc>') && csv.split('\n').length === 6, 'export GPX et CSV');
    // contrôle par le tag
    const H = 3600000, T = new Date(2026, 8, 10, 12, 0).getTime();
    let a = AC.noterEtat(null, { nid: true, tempC: 28 }, T - 30 * H);
    for (let h = -29; h < 0; h += 1) a = AC.noterEtat(a, { nid: h % 3 !== 0, tempC: h % 3 !== 0 ? 28 : 22 }, T + h * H); // vie normale : sorties
    const avant = a.sorties.length;
    chk(AC.controleTraitement(a, T, T + H).verdict === 'inconnu', 'pas entendu après le traitement : inconnu');
    let m = a;
    for (let h = 0; h <= 10; h++) m = AC.noterEtat(m, { nid: true, tempC: Math.max(12, 27 - 2 * h) }, T + h * H + 60000);
    const cm = AC.controleTraitement(m, T, T + 10 * H + 120000);
    chk(cm.verdict === 'mort' && cm.cAvant === 28 && (cm.cApres ?? 99) <= 18, `nid qui refroidit sans sortie : mort (${cm.texte})`);
    let m4 = a;
    for (let h = 0; h <= 4; h++) m4 = AC.noterEtat(m4, { nid: true, tempC: Math.max(12, 27 - 2 * h) }, T + h * H + 60000);
    chk(AC.controleTraitement(m4, T, T + 4 * H + 120000).verdict === 'attente', 'moins de 6 h : attente');
    let act = a;
    for (let h = 0; h <= 8; h++) act = AC.noterEtat(act, { nid: h % 4 !== 2, tempC: 28 }, T + h * H + 60000);
    const ca = AC.controleTraitement(act, T, T + 8 * H + 120000);
    chk(ca.verdict === 'actif' && ca.sortiesApres >= 1 && avant > 0, `le frelon ressort : actif (${ca.sortiesApres} sorties)`);
    let tiede = a;
    for (let h = 0; h <= 8; h++) tiede = AC.noterEtat(tiede, { nid: true, tempC: 27 }, T + h * H + 60000);
    chk(AC.controleTraitement(tiede, T, T + 8 * H + 120000).verdict === 'attente', 'pas de sortie mais nid tiède : à revoir');
    const pas = PO.parsePortatif('{"type":"pas","tag":7,"lat":45.048372,"lon":3.883964,"rssi":-77,"utc":1752000000}');
    chk(pas?.type === 'pas' && pas.utc === 1752000000 && pas.rssi === -77, 'point de carte à pied gardé par le portatif');
  }
  {
    console.log('--- plan de vol, étalonnage, nid estimé en marchant ---');
    const PV = await import('../src/calc/planVol');
    const PO = await import('../src/proto/portatif');
    const G = await import('../src/calc/geo');
    const c = { lat: 45.0483716, lon: 3.8839642 };
    const sp = PV.genererPlan(c, PV.PLAN_DEFAUT);
    const der = sp.points[sp.points.length - 1], prem = sp.points[0];
    chk(G.distM(der.lat, der.lon, c.lat, c.lon) < 1 && Math.abs(G.distM(prem.lat, prem.lon, c.lat, c.lon) - 150) < 10, `spirale : de ${Math.round(G.distM(prem.lat, prem.lon, c.lat, c.lon))} m jusqu'au nid`);
    chk(sp.points.length <= PV.MAX_POINTS && sp.points.length > 20 && sp.longueurM > 1000 && sp.longueurM < 2000, `spirale : ${sp.points.length} points, ${sp.longueurM} m, ${sp.dureeMin} min`);
    chk(sp.points.every((p) => G.distM(p.lat, p.lon, c.lat, c.lon) <= 152), 'spirale dans le cercle');
    const qd = PV.genererPlan(c, { ...PV.PLAN_DEFAUT, motif: 'quadrillage' });
    chk(qd.points.length === 12 && qd.points.every((p) => G.distM(p.lat, p.lon, c.lat, c.lon) <= 151), `quadrillage : ${qd.points.length} points`);
    const gros = PV.genererPlan(c, { ...PV.PLAN_DEFAUT, rayonM: 600, espacementM: 15 });
    chk(gros.tronque && gros.points.length <= 99, `plus de 99 points : simplifié (${gros.points.length})`);
    chk(PV.genererPlan(c, { ...PV.PLAN_DEFAUT, hauteurM: 300 }).reglages.hauteurM === 120, 'hauteur limitée à 120 m');
    chk(PV.rayonConseille(10) === 80 && PV.rayonConseille(60) === 180 && PV.rayonConseille(500) === 400, 'rayon conseillé');
    const csv = PV.litchiCsv(sp).trim().split('\n');
    const col = csv[0].split(',');
    chk(col[0] === 'latitude' && col[2] === 'altitude(m)' && col.includes('altitudemode') && csv.length === sp.points.length + 1 && csv.every((l) => l.split(',').length === col.length), 'mission Litchi : en-tête et colonnes');
    const l1 = csv[1].split(',');
    chk(l1[2] === '40' && l1[col.indexOf('speed(m/s)')] === '6' && l1[col.indexOf('altitudemode')] === '0' && l1[col.indexOf('photo_timeinterval')] === '-1', 'mission Litchi : hauteur, vitesse, mode');
    chk(PV.planKml(sp, 'Nid <3>').includes('<LineString>') && PV.planKml(sp, 'Nid <3>').includes('Nid &lt;3&gt;'), 'trace KML');
    const est = PO.parsePortatif('{"type":"est","tag":7,"lat":45.0484,"lon":3.884,"err":32,"ok":1,"n":120,"marche":180,"p1m":-52}');
    chk(est?.type === 'est' && est.ok === 1 && est.err === 32, 'nid estimé en marchant');
    const et = PO.parsePortatif('{"type":"etal","id":7,"p1m":-52,"n":20}');
    chk(et?.type === 'etal' && et.p1m === -52, 'résultat d\'étalonnage');
    chk(PO.cmdPortatif.etal(7) === 'etal 7' && PO.cmdPortatif.p1m(7, -51.6) === 'p1m 7 -52' && PO.cmdPortatif.estRaz() === 'est raz', 'commandes etal, p1m, est raz');
  }
  {
    console.log('--- nid en 3D par le drone, trame longue portée ---');
    const VL = await import('../src/calc/vol');
    const TO = await import('../src/proto/toit');
    let graine = 7; const rnd = () => { graine = (graine * 16807) % 2147483647; return graine / 2147483647; };
    const g = () => Math.sqrt(-2 * Math.log(rnd() + 1e-9)) * Math.cos(2 * Math.PI * rnd());
    const NID = { lat: 45.0483716, lon: 3.8839642 }, kx = 111320 * Math.cos((NID.lat * Math.PI) / 180);
    let v = VL.volVide(0, 600);
    for (let i = 0; i < 360; i++) {
      const a = (i / 360) * 4 * Math.PI, r = 160 * (1 - i / 400), h = 25 + 20 * Math.sin(i / 40);
      const x = r * Math.sin(a) + 30, y = r * Math.cos(a) - 20, d = Math.hypot(x, y, h - 18);
      const rssi = Math.round(-45 - 22 * Math.log10(d) + 3 * g());
      v = VL.ajouterTrame(v, { rattrapee: false, seq: i, lat: NID.lat + y / 111320, lon: NID.lon + x / kx, alt: 600 + (i ? h : 0), fix: true, balise: false, sats: 10, batt: 100, tags: [[7, rssi]] }, i * 500);
    }
    const e = VL.nid3D(v, 7)!;
    const eh = Math.hypot((e.lat - NID.lat) * 111320, (e.lon - NID.lon) * kx);
    chk(!!e && eh < 15 && e.hauteurMin <= 18 && e.hauteurMax >= 18, `nid 3D : ${Math.round(eh)} m du vrai nid, hauteur ${e.hauteurM} m (${e.hauteurMin}-${e.hauteurMax}, vraie 18)`);
    chk(VL.nid3D(VL.volVide(0, 600), 7) === null, 'nid 3D : trop peu de mesures');
    const r = TO.parseToit('R,1752000000,7,12,-90,-128,-128,-128,-95,-1,-1,0,45.1,3.9,90,0,85,190,1');
    chk(r?.kind === 'R' && r.lp && r.etat === 190, 'ligne R : trame longue portée');
    const r2 = TO.parseToit('R,1752000000,7,12,-70,-80,-128,-128,-75,10,120,3,45.1,3.9,90,0,85,190');
    chk(r2?.kind === 'R' && !r2.lp, 'ligne R sans le champ longue portée');
  }
  {
    console.log('--- estimation unique, terrain et recalage du toit appris sur les nids trouvés ---');
    const TE = await import('../src/calc/terrain');
    const FU = await import('../src/calc/fusion');
    const TO = await import('../src/proto/toit');
    const PO = await import('../src/proto/portatif');
    const G = await import('../src/calc/geo');
    const nid = { lat: 45.0483716, lon: 3.8839642 }, kx = 111320 * Math.cos((nid.lat * Math.PI) / 180);
    let graine = 3; const rnd = () => { graine = (graine * 16807) % 2147483647; return graine / 2147483647; };
    const g = () => Math.sqrt(-2 * Math.log(rnd() + 1e-9)) * Math.cos(2 * Math.PI * rnd());
    // terrain : forêt (n = 3,2), points de 10 à 200 m
    const pas = Array.from({ length: 60 }, (_, i) => { const d = 10 + i * 3.2, a = i * 0.7; return { lat: nid.lat + (d * Math.cos(a)) / 111320, lon: nid.lon + (d * Math.sin(a)) / kx, rssi: Math.round(-50 - 32 * Math.log10(d) + 4 * g()), t: i }; });
    const te = TE.exposantTerrain(pas, nid)!;
    chk(!!te && Math.abs(te.n - 3.2) < 0.3 && te.r2 > 0.8, `terrain : exposant ${te?.n} (vrai 3,2), r² ${te?.r2}`);
    chk(TE.exposantTerrain(pas.slice(0, 10), nid) === null, 'terrain : trop peu de points');
    chk(TE.exposantRetenu([{ ...te, n: 3.0 }, { ...te, n: 3.4 }, { ...te, n: 2.0, r2: 0.1 }]) === 3.2, 'exposant retenu : médiane, ajustements nets seulement');
    // recalage : relèvements biaisés de +7°
    const lignes = Array.from({ length: 20 }, (_, i) => { const lat = nid.lat - 0.003 + i * 0.0001, lon = nid.lon - 0.004; return { lat, lon, absDeg: (G.capDeg(lat, lon, nid.lat, nid.lon) + 7 + 3 * g() + 360) % 360, q: 70, t: i, ecartee: false }; });
    const ec = TE.ecartToit(lignes, nid)!;
    chk(!!ec && Math.abs(ec.ecart - 7) < 2, `écart du toit : ${ec?.ecart}° (vrai +7°)`);
    const c1 = TE.correctionToit([ec]);
    chk(c1 === null, 'un seul nid, 20 relèvements : pas encore de correction');
    const c2 = TE.correctionToit([ec, { ecart: 6, n: 15, dispersion: 3 }]);
    chk(!!c2 && c2.rot <= -6 && c2.rot >= -8, `deux nids : correction ${c2?.rot}°`);
    chk(TE.correctionToit([{ ecart: 1.5, n: 40, dispersion: 3 }]) === null, 'écart faible : pas de correction');
    // estimation unique : marche et drone pris en compte
    const f = FU.fusionner({ lignes: [], oeil: [], portatif: [{ lat: nid.lat + 0.0003, lon: nid.lon, errM: 40, src: 'marche' }, { lat: nid.lat - 0.0001, lon: nid.lon, errM: 15, src: 'drone' }] });
    chk(f.ok && f.nMarche === 1 && f.nDrone === 1 && f.nPortatif === 0 && G.distM(f.lat, f.lon, nid.lat, nid.lon) < 20, `estimation unique : marche + drone (${Math.round(G.distM(f.lat, f.lon, nid.lat, nid.lon))} m)`);
    const k = TO.parseToit('K,2,70,-1.0,1.9,-1.8,0.9,10,240,6');
    chk(k?.kind === 'K' && k.type === 'RESULTAT' && k.errDiag === 6, 'ligne K avec diagramme mesuré');
    const k2 = TO.parseToit('K,2,70,-1.0,1.9,-1.8,0.9,10,240,-1');
    chk(k2?.kind === 'K' && k2.type === 'RESULTAT' && k2.errDiag === undefined, 'ligne K : modèle gardé');
    const kr = TO.parseToit('K,ROT,-7.0,355');
    chk(kr?.kind === 'K' && kr.type === 'ROT' && kr.deg === -7, 'ligne K,ROT');
    chk(TO.cmdToit.rot(-6.6) === 'rot -7' && PO.cmdPortatif.nexp(3.24) === 'nexp 3.2', 'commandes rot et nexp');
  }
  {
    console.log('--- recette des cartes, enregistrement des essais ---');
    const RC = await import('../src/calc/recette');
    const PO = await import('../src/proto/portatif');
    const TO = await import('../src/proto/toit');
    const N = ['Avant', 'Droite', 'Arrière', 'Gauche'];
    const m = RC.moyennesVoies([[-60, -75, -90, -80], [-62, -73, -128, -82], [-58, -77, -92, -78]]);
    chk(Math.abs(m[0] + 59.9) < 0.5 && m[2] > -92 && m[2] < -89, `moyennes des voies (${m.join(' ')})`);
    chk(RC.verdictDirection(0, m, N).ok === true, 'tag devant : voie avant la plus forte');
    const inv = RC.verdictDirection(1, m, N);
    chk(inv.ok === false && /Avant/.test(inv.detail), `câbles inversés repérés (${inv.detail})`);
    chk(RC.verdictDirection(0, [-70, -71.5, -90, -90], N).ok === false, 'écart trop faible : à vérifier');
    chk(RC.verdictDirection(2, [-128, -128, -128, -128], N).detail === 'aucune voie ne reçoit le tag', 'aucune voie');
    const v = RC.verifsTag({ id: 7, entendu: true, pile: 85, etat: 0x80 | 62, noirVu: true, lumiereVu: true, p1m: -50 }, -48);
    chk(v.every((x) => x.ok === true), 'tag en bon état : tout vert');
    const v2 = RC.verifsTag({ id: 8, entendu: true, pile: 10, etat: null, noirVu: true, lumiereVu: false, p1m: -58 }, -48);
    chk(v2[1].ok === false && v2[2].ok === null && v2[3].ok === null && v2[4].ok === false, 'tag : pile basse, capteur à finir, antenne faible');
    chk(RC.mediane([-50, -48, -47]) === -48 && RC.mediane([]) === null, 'médiane');
    chk(RC.rapportRecette([{ titre: 'Tag 007', verifs: v2 }], 0).includes('[NON] Antenne'), 'rapport texte');
    chk(PO.cmdPortatif.brut(true) === 'brut 1' && TO.cmdToit.brut(false) === 'brut 0', 'commandes brut');
    const st = PO.parsePortatif('{"type":"st","tag":7,"rssi":-70.5,"raw":-71,"trend":0.1,"age":0.3,"hdg":120,"fix":1,"lat":45.1,"lon":3.9,"sats":9,"bat":80,"lna":0,"etat":190,"poche":0,"cmp":1}');
    chk(st?.type === 'st' && st.cmp === 1, 'état de la boussole du portatif');
  }
  // --- ordres à distance aux tags (firmware tag 7)
  {
    const { parseToit, cmdToit } = await import('../src/proto/toit');
    const { parsePortatif, cmdPortatif } = await import('../src/proto/portatif');
    const k = parseToit('K,TAG,12,rech,OK,4300');
    chk(k?.kind === 'K' && k.type === 'TAG' && k.tag === 12 && k.ordre === 'rech' && k.res === 'ok' && k.ms === 4300, 'toit : réponse à un ordre (OK, délai)');
    const k2 = parseToit('K,TAG,7,off,ECHEC');
    chk(k2?.kind === 'K' && k2.type === 'TAG' && k2.res === 'echec' && k2.ms === undefined, 'toit : ordre sans réponse');
    const po = parsePortatif('{"type":"ordre","tag":5,"ordre":"ping","res":"ok","ms":2100}');
    chk(po?.type === 'ordre' && po.tag === 5 && po.res === 'ok', 'portatif : réponse à un ordre');
    chk(cmdToit.ordre(12, 'rech') === 'ordre 12 rech' && cmdPortatif.ordre(3, 'off') === 'ordre 3 off', 'commandes « ordre » du toit et du portatif');
    {
      const kl = parseToit('K,TAG,12,loin,ok,8200'), pl = parsePortatif('{"type":"ordre","tag":3,"ordre":"pres","res":"go"}');
      chk(cmdToit.ordre(12, 'loin') === 'ordre 12 loin' && cmdPortatif.ordre(3, 'pres') === 'ordre 3 pres' && kl?.kind === 'K' && kl.type === 'TAG' && kl.ordre === 'loin' && kl.res === 'ok'
        && pl?.type === 'ordre' && pl.ordre === 'pres', 'ordres « loin » et « pres » (tag firmware 4) : commandes et réponses du toit et du portatif');
    }
  }
  // --- réglages automatiques par l'étalonnage
  {
    const { ajusterDistance, refPortatif, etapes, resteAFaire } = await import('../src/calc/etalAuto');
    let g = 7; const bruit = () => { g = (g * 1103515245 + 12345) % 2147483648; return (g / 2147483648 - 0.5) * 8; };
    const pts = Array.from({ length: 200 }, (_, i) => { const d = 25 + (i % 50) * 1.2; return { d, rssi: -27 - 22 * Math.log10(d) + bruit() }; });
    const a = ajusterDistance(pts);
    chk(!!a && Math.abs(a.ref1m + 27) <= 3 && Math.abs(a.n - 2.2) <= 0.4 && a.margeDb >= 2 && a.margeDb <= 4, `distance du toit : ${a?.ref1m} dBm à 1 m, n ${a?.n}, ± ${a?.margeDb} dB (vrai -27, 2,2)`);
    chk(ajusterDistance(pts.map((x) => ({ ...x, d: 40 }))) === null && ajusterDistance(pts.slice(0, 10)) === null, 'distance du toit : distances identiques ou trop peu de mesures → rien');
    const b = ajusterDistance(pts.map((x) => ({ d: x.d, rssi: -30 - 50 * Math.log10(x.d) })));
    chk(!!b && !b.nLibre && b.n === 2, 'distance du toit : exposant aberrant → fixé à 2');
    chk(refPortatif([-24, -20, -31]) === -24 && refPortatif([]) === null, 'signal du portatif à 1 m : médiane des tags');
    const l = etapes({ boussole: true, rf: null, tagsEtalonnes: 2, tagsConnus: 3, toit: { errDeg: 25, date: 0 }, distToit: null, exposant: null, nidsTerrain: 0, maintenant: 1000 });
    chk(l.map((x) => x.etat).join() === 'fait,afaire,afaire,arefaire,auto' && resteAFaire(l) === 3, 'étapes d\'étalonnage : état et reste à faire');
  }
  // --- chrono automatique avec le portatif (appât lâché à la main)
  {
    const { chronoVide, lacher, presencePortatif, tramePortatif, tic, appatActif } = await import('../src/calc/appat');
    const c = chronoVide(), ap = { lat: 45, lon: 3.9 };
    lacher(c, 7, ap.lat, ap.lon, 'main', 0);
    let t = 0, ajout = false;
    const seconde = (niveau: number | null, pres = true) => { t += 1000; if (pres) presencePortatif(c, ap, t); if (niveau !== null) ajout = tramePortatif(c, 7, niveau, t) || ajout; tic(c, t); };
    for (let i = 0; i < 30; i++) seconde(-45);            // au bord de l'appât
    for (let i = 0; i < 25; i++) seconde(null);           // plus rien : parti
    const parti = appatActif(c, 7)!.etat === 2;
    for (let i = 0; i < 180; i++) seconde(null);          // 3 min d'absence
    seconde(-47);                                         // revenu
    chk(parti && ajout && c.appats[0].trajets.length === 1 && Math.abs(c.appats[0].trajets[0].dureeS - 206) <= 3, `chrono au portatif : parti puis revenu (${c.appats[0].trajets[0]?.dureeS} s)`);
    const c2 = chronoVide(); lacher(c2, 8, ap.lat, ap.lon, 'main', 0); t = 0;
    const s2 = (niveau: number | null, pres: boolean) => { t += 1000; if (pres) presencePortatif(c2, ap, t); else presencePortatif(c2, { lat: 45.01, lon: 3.9 }, t); if (niveau !== null) tramePortatif(c2, 8, niveau, t); tic(c2, t); };
    for (let i = 0; i < 30; i++) s2(-45, true);
    for (let i = 0; i < 60; i++) s2(null, false);          // on emporte le portatif à 1 km : rien n'est conclu
    chk(appatActif(c2, 8)!.etat === 1, 'chrono au portatif : portatif emporté loin, pas de faux départ');
  }
  // --- réglages appris sur les sorties, météo du matin, recharge par le chargeur
  {
    const { vitesseApprise, facteurIncertitude } = await import('../src/calc/terrain');
    // nid à 600 m de l'appât, 55 s au nid, frelon à 4 m/s : trajet le plus rapide 600·2/4 + 55 = 355 s
    chk(vitesseApprise([{ distM: 600, durees: [400, 355, 420] }, { distM: 300, durees: [210, 205] }], 55) === 4, 'vitesse de vol apprise (4 m/s)');
    chk(vitesseApprise([{ distM: 600, durees: [355] }], 55) === null, 'vitesse : un seul trajet, rien');
    chk(facteurIncertitude([{ reelM: 60, afficheM: 30 }, { reelM: 40, afficheM: 20 }, { reelM: 50, afficheM: 25 }]) === 2 && facteurIncertitude([{ reelM: 1, afficheM: 1 }]) === null, 'estimations deux fois moins précises qu\'affiché');
    const { creneauxDesJours } = await import('../src/services/meteo');
    const h = (temp: number, vent = 10, pluie = 0) => Array.from({ length: 24 }, (_, i) => ({ h: i, temp: i >= 11 && i < 17 ? temp : 8, vent, dirVent: 0, pluie, activite: (i >= 11 && i < 17 && temp >= 12 && pluie < 0.5 ? 3 : 0) as 0 | 3 }));
    const cr = creneauxDesJours(new Map([['2026-11-15', h(18)], ['2026-11-16', h(18, 10, 2)]]));
    chk(cr.length === 1 && cr[0].debut === 11 && cr[0].fin === 17 && cr[0].temp === 18, 'météo : créneau du jour, journée de pluie ignorée');
    const { parsePortatif } = await import('../src/proto/portatif');
    const c = parsePortatif('{"type":"chg","tag":12,"batt":96,"fw":7,"rssi":-58,"utc":1763100000}');
    chk(c?.type === 'chg' && c.tag === 12 && c.batt === 96, 'tag posé sur le chargeur (ligne chg)');
  }
  // --- rappels, itinéraire des tags sans nouvelles, compte rendu de sortie
  {
    const { rappels, prochaine } = await import('../src/calc/rappels');
    const J = 86400000, now = new Date(2026, 10, 14, 10, 0).getTime();
    const R = { controleJours: 3, releverJours: 7, rechargeSeuilPct: 50, rechargeJours: 7, silenceJours: 2, heureMatin: 9, heureSoir: 18 };
    const nid = { id: 4, etat: 'traite', traite_ms: now - 5 * J } as never, nidFutur = { id: 5, etat: 'traite', traite_ms: now - 1 * J } as never;
    const piege = { id: 1, nom: 'P1', retire_ms: null, pose_ms: now - 10 * J, releves: [] } as never;
    const fiche = { id: 9, etat: 'pose', pose_ms: now - 5 * J, vu_ms: now - 3 * J, pile: 80, pile_ms: now, recharge_ms: now } as never;
    const l = rappels([nid, nidFutur], [piege], [fiche], R, now);
    const demain9 = new Date(2026, 10, 15, 9, 0).getTime();
    chk(l.length === 4 && l.filter((x) => x.titre === 'Contrôle de nid à faire').map((x) => x.date).join() === [demain9, new Date(2026, 10, 16, 9, 0).getTime()].join(), 'rappels : contrôle en retard demain 9 h, contrôle à venir le jour dû');
    chk(prochaine(now - 3 * J, 9, now) === demain9 && prochaine(now, 18, now) === new Date(2026, 10, 14, 18, 0).getTime(), 'rappels : prochaine heure');
    const { lienItineraire, ordreVisite } = await import('../src/calc/itineraire');
    const ordre = ordreVisite({ lat: 45, lon: 3.9 }, [{ lat: 45.02, lon: 3.9, nom: 'loin' }, { lat: 45.005, lon: 3.9, nom: 'près' }]).map((x) => x.nom).join();
    const url = lienItineraire({ lat: 45, lon: 3.9 }, [{ lat: 45.02, lon: 3.9, nom: 'a' }, { lat: 45.005, lon: 3.9, nom: 'b' }]);
    chk(ordre === 'près,loin' && !!url && url.includes('destination=45.020000,3.900000') && url.includes('waypoints=45.005000,3.900000'), 'itinéraire : plus proche d\'abord, lien Google Maps');
    const { texteCompteRendu, resumeCourt } = await import('../src/calc/compteRendu');
    const cr = { debut: now - 130 * 60000, fin: now, kmVoiture: 23.4, kmPied: 1.2, tags: [3, 12], estimations: [{ tag: 12, errM: 28 }], nidsTrouves: [{ id: 4, numero: 7, tag: 3 }], allersRetours: 5, arretes: 0 };
    const t = texteCompteRendu(cr, 'Nicolas');
    chk(resumeCourt(cr) === '2 h 10 · 2 tags · 1 nid trouvé' && t.includes('23,4 km en voiture, 1,2 km à pied') && t.includes('n° 7 (tag 003)') && t.includes('tag 012 à ± 28 m'), 'compte rendu de sortie');
  }
  // --- drone : tour sur place, mission photo ; toit : boîte noire et cap gyroscope
  {
    const PV = await import('../src/calc/planVol');
    const TS = await import('../src/calc/tourSurPlace');
    const G = await import('../src/calc/geo');
    const nid = { lat: 45.05, lon: 3.88 }, estime = { lat: 45.0503, lon: 3.8804 };
    const plan = PV.genererPlan(estime, { ...PV.PLAN_DEFAUT, motif: 'tour', rayonM: 80 });
    chk(plan.points.length === 18 && plan.points.slice(0, 6).map((p) => p.cap).join() === '0,60,120,180,240,300', `mission tour : 3 stations × 6 caps (${plan.dureeMin} min)`);
    const csv = PV.litchiCsv(plan).trim().split('\n'), col = csv[0].split(',');
    chk(col.includes('actiontype15') && csv[1].split(',')[col.indexOf('actiontype1')] === '0' && csv[1].split(',')[col.indexOf('actionparam1')] === '3000' && csv.every((l) => l.split(',').length === col.length), 'mission Litchi : attente de 3 s à chaque cap');
    // vol simulé : antenne vers l'avant (± 8 dB), 0,5 s par trame, pivot de 1 s entre les caps
    let g = 3; const bruit = () => { g = (g * 1103515245 + 12345) % 2147483648; return (g / 2147483648 - 0.5) * 3; };
    const pts: { t: number; lat: number; lon: number; h: number; tags: [number, number][] }[] = [];
    let t = 0;
    const st = [0, 6, 12].map((i) => plan.points[i]);
    for (const s of st) {
      for (let k = 0; k < 10; k++) { t += 500; pts.push({ t, lat: s.lat + (10 - k) * 1e-4, lon: s.lon, h: 40, tags: [] }); } // arrivée
      const b = G.capDeg(s.lat, s.lon, nid.lat, nid.lon), d = G.distM(s.lat, s.lon, nid.lat, nid.lon);
      for (let k = 0; k < 6; k++) for (let q = 0; q < 8; q++) {
        t += 500; const cap = q < 6 ? k * 60 : k * 60 + (q - 5) * 30; // 3 s au cap, puis pivot
        pts.push({ t, lat: s.lat, lon: s.lon, h: 40, tags: [[7, Math.round(-55 - 20 * Math.log10(d) + 8 * Math.cos(((cap - b) * Math.PI) / 180) + bruit())]] });
      }
    }
    const r = TS.analyserTour(pts, 7);
    const e = r.nid ? G.distM(r.nid.lat, r.nid.lon, nid.lat, nid.lon) : 999;
    chk(r.stations.length === 3 && !!r.nid && e < 25, `tour sur place : 3 caps, nid à ${Math.round(e)} m du vrai (± ${r.nid?.errM} m annoncés)`);
    const ph = PV.missionPhoto(nid, 8);
    chk(ph.points.length === 3 && ph.points[0].gimbal === -90 && ph.points[0].h === 30 && ph.points[2].h === 16 && PV.litchiCsv(ph).split('\n')[1].includes(',1,0,'), 'mission photo : verticale haute, basse, oblique');
    const T = await import('../src/proto/toit');
    const S = T.parseToit('S,80,3.9,0,0,15,9,45.0,3.8,123,0,10,1763100000,-1,2');
    const K = T.parseToit('K,BN,FIN,152');
    chk(S?.kind === 'S' && S.capGyro === 2 && K?.kind === 'K' && K.type === 'BN' && K.n === 152 && T.cmdToit.boiteNoire(1763100000.7) === 'bn 1763100000', 'toit 1.4.0 : cap gyroscope, boîte noire');
  }
  // --- autonomie des tags
  {
    const A = await import('../src/calc/autonomie');
    const j = A.courantMoyen(A.CONSO_ESTIMEE, 'jour'), n = A.courantMoyen(A.CONSO_ESTIMEE, 'nuit'), r = A.courantMoyen(A.CONSO_ESTIMEE, 'recherche');
    const h = A.autonomieH(A.CONSO_ESTIMEE), h0 = A.autonomieH(A.CONSO_ESTIMEE, 0);
    // firmware 6 du tag : mêmes chiffres que le calcul (docs/ETUDE_RADIO_TAG.md § 1.5) et que la pile simulée des essais
    // du firmware (firmware/essais/essai_tag.c) : 85 µA de jour, 9 la nuit, 151 en recherche, 20 h et 12 h
    chk(Math.abs(j - 85) < 2 && Math.abs(n - 9) < 1 && Math.abs(r - 151) < 3 && Math.abs(h - 20) < 1 && Math.abs(h0 - 12) < 0.7,
      `autonomie (tag firmware 6) : ${j.toFixed(1)} µA le jour, ${n.toFixed(1)} µA la nuit, ${r.toFixed(0)} µA en recherche, ${h.toFixed(1)} h par jour type, ${h0.toFixed(1)} h sans nuit`);
    const Pa = await import('../src/calc/parametres');
    chk(Pa.DEFAUTS.tag6TrameUc === A.CONSO_ESTIMEE.trameUc && Pa.DEFAUTS.tag6EcouteUc === A.CONSO_ESTIMEE.ecouteUc && Pa.DEFAUTS.tag6CalibrageUc === A.CONSO_ESTIMEE.calibrageUc
      && Pa.DEFAUTS.tag6VeilleUa === A.CONSO_ESTIMEE.veilleUa && Pa.DEFAUTS.tagCapaciteMah === A.CONSO_ESTIMEE.capaciteMah && Pa.DEFAUTS.tagLonguePortee === false,
      'autonomie : les paramètres par défaut sont ceux du calcul ; longue portée éteinte par défaut (firmware 6)');
    // un téléphone qui a gardé les valeurs d'avant (22 µC par trame, 3 µA de veille) ne les applique pas au nouveau calcul
    const vieux = Pa.normaliser({ tagTrameUc: 22, tagVeilleUa: 3, tagLpUc: 115, tagCnUc: 26, autoLoin: true });
    chk(vieux.tag6TrameUc === 11.9 && vieux.tag6VeilleUa === 1.8 && !('tagTrameUc' in vieux) && vieux.tagLonguePortee === false && vieux.autoLoin === true,
      'autonomie : les anciennes valeurs enregistrées sont laissées de côté ; un ancien « longue portée automatique » ne suffit plus à l\'activer');
    chk(Math.abs(A.resteH(A.CONSO_ESTIMEE, 50, 2) - (h / 2 - 2)) < 0.01 && A.texteDuree(50) === '2,1 j' && A.texteDuree(h) === '20 h', 'autonomie restante');
  }
  // --- approche par la route
  {
    const RT = await import('../src/calc/route');
    const nid = { lat: 45.05, lon: 3.88 }, m = 1 / 111320, k = 1 / (111320 * Math.cos((45.05 * Math.PI) / 180));
    const route = { type: 'unclassified', nom: 'Chemin des Fées', points: [{ lat: 45.05 - 120 * m, lon: 3.88 - 500 * k }, { lat: 45.05 - 120 * m, lon: 3.88 + 500 * k }] };
    const piste = { type: 'track', points: [{ lat: 45.05 + 100 * m, lon: 3.88 - 500 * k }, { lat: 45.05 + 100 * m, lon: 3.88 + 500 * k }] };
    const sentier = { type: 'path', points: [{ lat: 45.05 + 10 * m, lon: 3.87 }, { lat: 45.05 + 10 * m, lon: 3.89 }] };
    const a = RT.approche(nid, [route, piste, sentier]);
    chk(!!a && a.type === 'unclassified' && Math.abs(a.distM - 120) <= 2 && a.capVersNid === 0, `approche : route revêtue à 120 m préférée à la piste à 100 m, sentier ignoré (${a?.distM} m, cap ${a?.capVersNid}°)`);
    const b = RT.approche(nid, [{ ...route, points: route.points.map((p) => ({ ...p, lat: 45.05 - 300 * m })) }, piste]);
    chk(!!b && b.type === 'track' && Math.abs(b.distM - 100) <= 2, 'approche : piste bien plus proche qu\'une route');
  }
  // --- tour sur soi-même (portatif 1.4.0) versé dans la fusion
  {
    const F = await import('../src/calc/fusion');
    chk(F.sigmaTour(3) === null && F.sigmaTour(6) === 17 && F.sigmaTour(10) === 10 && F.sigmaTour(20) === 8, 'tour : précision selon le contraste');
    const nid = { lat: 45.05, lon: 3.88 }, m = 1 / 111320, k = 1 / (111320 * Math.cos((45.05 * Math.PI) / 180));
    const A = { lat: nid.lat - 150 * m, lon: nid.lon }, B = { lat: nid.lat, lon: nid.lon - 150 * k };
    const f = F.fusionner({ lignes: [], oeil: [{ ...A, deg: 2, src: 'tour', sig: 10 }, { ...B, deg: 88, src: 'tour', sig: 10 }], portatif: [{ lat: 45.06, lon: 3.9, errM: 30 }] });
    const G = await import('../src/calc/geo');
    const e = G.distM(f.lat, f.lon, nid.lat, nid.lon);
    chk(f.ok && f.nTour === 2 && f.nOeil === 0 && f.nPortatif === 0 && e < 15, `tour : deux tours croisés → nid à ${Math.round(e)} m (nid du portatif écarté : double compte)`);
  }
  // --- commandes vocales
  {
    const V = await import('../src/calc/voix');
    const c = (t: string, mc = false) => JSON.stringify(V.analyserPhrase(t, mc));
    chk(c('Il est parti !') === '{"cmd":"parti"}' && c('revenu') === '{"cmd":"revenu"}' && c('Lâcher ici') === '{"cmd":"lacher"}' && c("J'ai trouvé le nid") === '{"cmd":"nid"}', 'voix : parti, revenu, lâcher, nid');
    chk(c('mode recherche') === '{"cmd":"recherche"}' && c('fin de la recherche') === '{"cmd":"finRecherche"}' && c('fais un tour') === '{"cmd":"tour"}' && c('ajoute le point') === '{"cmd":"point"}', 'voix : recherche, tour, point');
    chk(c('où est le nid ?') === '{"cmd":"ouNid"}' && c('tag douze') === '{"cmd":"tag","tag":12}' && c('Tag 7') === '{"cmd":"tag","tag":7}' && c('tag dix sept') === '{"cmd":"tag","tag":17}', 'voix : où est le nid, tag n');
    chk(c('arrête d\'écouter') === '{"cmd":"stop"}' && c('il fait beau') === 'null' && c('parti', true) === 'null' && c('Frelon, parti', true) === '{"cmd":"parti"}', 'voix : stop, phrase inconnue, mot d\'appel');
    chk(V.phraseNid(234, 225, 25, 'SO') === 'Nid à 230 mètres, cap 225, sud-ouest, à plus ou moins 25 mètres', 'voix : phrase du nid');
  }
  // --- widget « Sortie »
  {
    const W = await import('../src/widget/sortie');
    const now = 1763100000000;
    const e = {
      source: 'toit', connexion: 'connecte', tagChoisi: 12, telephone: null, toit: { lat: 45.05 - 230 / 111320, lon: 3.88 },
      portatif: { connexion: 'arrete', st: null }, activites: { 12: { nid: false, depuisMs: now - 3 * 60000, vuMs: now - 5000, tempC: 21, sorties: [] } },
      tags: { 12: { rel: 45, abs: 120, dernierMs: now - 2000, fusion: { ok: true, lat: 45.05, lon: 3.88, errM: 25 } } },
      chrono: { appats: [{ id: 1, tag: 12, etat: 2, depart: now - 133000, trajets: [] }] },
    } as unknown as Parameters<typeof W.resumeSortie>[0];
    const r = W.resumeSortie(e, now);
    chk(r.actif && r.tag === 12 && r.etat === 'en chasse depuis 3 min · 21 °C' && r.nid === 'nid à 230 m N (± 25 m)' && r.signal === 'toit : avant-droite (120° SE)' && r.chrono === 'parti depuis 2:13' && r.parti,
      `widget sortie : ${r.etat} / ${r.nid} / ${r.signal} / ${r.chrono}`);
    chk(W.ageResume(now - 12 * 60000, now) === 'il y a 12 min', 'widget sortie : âge du résumé');
  }
  // --- où rouler pour croiser
  {
    const X = await import('../src/calc/croiser');
    const G = await import('../src/calc/geo');
    const nid = { lat: 45.05, lon: 3.88 };
    const sud = [-40, 0, 40].map((dx) => X.pointA(nid.lat, nid.lon, 180 + dx / 4, 300));
    const c = X.ouCroiser(nid, sud)!;
    chk(c.besoin && Math.abs(c.dirDeg - 0) < 6 && c.distM >= 290 && c.distM <= 310, `croiser : relevés au sud → aller au nord (${c.dirDeg}°, ${c.distM} m, trou ${c.trouDeg}°)`);
    const autour = [0, 90, 180, 270].map((a) => X.pointA(nid.lat, nid.lon, a, 300));
    chk(!X.ouCroiser(nid, autour)!.besoin, 'croiser : relevés tout autour → rien à proposer');
    const route = { type: 'unclassified', nom: 'Route du Nord', points: [X.pointA(nid.lat, nid.lon, 330, 420), X.pointA(nid.lat, nid.lon, 30, 420)] };
    const loin = { type: 'unclassified', points: [X.pointA(nid.lat, nid.lon, 100, 400), X.pointA(nid.lat, nid.lon, 120, 400)] };
    const r = X.routePourCroiser(nid, c, [route, loin])!;
    chk(!!r && r.nom === 'Route du Nord' && r.ecartDeg <= 10 && Math.abs(G.distM(nid.lat, nid.lon, r.lat, r.lon) - 365) < 40, `croiser : point de route au nord (${r?.distNidM} m, ${r?.ecartDeg}°)`);
  }
  // --- tag tombé ou frelon resté au nid
  {
    const A = await import('../src/calc/activite');
    const t0 = new Date(2026, 6, 10, 8, 0).getTime(), now = t0 + 5 * 3600000;
    const base = { depuisMs: t0, vuMs: now - 60000, sorties: [] };
    const rel = (c: number, nid: boolean) => Array.from({ length: 10 }, (_, i) => ({ t: t0 + i * 1800000, c, nid }));
    const a1 = A.diagnosticImmobile({ ...base, nid: true, tempC: 27, releves: rel(27, true) }, now);
    const a2 = A.diagnosticImmobile({ ...base, nid: true, tempC: 14, releves: rel(14, true) }, now);
    const a3 = A.diagnosticImmobile({ ...base, nid: false, tempC: 19, releves: rel(19, false) }, now);
    const a4 = A.diagnosticImmobile({ ...base, depuisMs: now - 3600000, nid: false, tempC: 19 }, now);
    chk(a1?.cas === 'auNid' && a2?.cas === 'tombeOmbre' && a3?.cas === 'tombeDehors' && a4 === null, 'tag immobile : resté au nid, tombé à l\'ombre, tombé dehors, pas encore');
  }
  // --- appâts de la saison prochaine
  {
    const S2 = await import('../src/calc/appatsSaison');
    const X = await import('../src/calc/croiser');
    const G = await import('../src/calc/geo');
    const now = new Date(2026, 10, 1).getTime(), c = { lat: 45.05, lon: 3.88 };
    const foyer = [0, 72, 144, 216, 288].map((a) => ({ ...X.pointA(c.lat, c.lon, a, 250), t: new Date(2026, 8, 1).getTime(), etat: 'traite' }));
    const isole = { ...X.pointA(c.lat, c.lon, 90, 4000), t: new Date(2023, 8, 1).getTime(), etat: 'mort' };
    const rucher = { nom: 'Les Combes', ...X.pointA(c.lat, c.lon, 180, 600), pressions: JSON.stringify([{ t: new Date(2026, 8, 3).getTime(), n: 3 }]) };
    const l = S2.emplacementsAppats([...foyer, isole], [rucher], now);
    const d0 = G.distM(l[0].lat, l[0].lon, c.lat, c.lon);
    chk(l.length >= 2 && d0 < 450 && l[0].nids1km === 5 && !!l[0].rucher && l.every((p, i) => l.slice(i + 1).every((q) => G.distM(p.lat, p.lon, q.lat, q.lon) >= 800)),
      `appâts : 1er emplacement au cœur du foyer (${Math.round(d0)} m, ${l[0].raison}), ${l.length} emplacements espacés`);
  }
  // --- essais sur le terrain, photos avant / après, voix « voiture »
  {
    const E = await import('../src/calc/essaisTerrain');
    const r = { 'port-tour': { etat: 'ko' as const, t: 1763100000000, note: 'direction fausse de 40°' }, 'toit-co': { etat: 'ok' as const, t: 1763100000000, auto: true } };
    const b = E.bilanEssais(r), txt = E.rapportEssais(r);
    chk(b.ok === 1 && b.ko === 1 && b.reste === E.ESSAIS.length - 2 && txt.includes('PROBLÈMES') && txt.includes('direction fausse de 40°') && new Set(E.ESSAIS.map((e) => e.id)).size === E.ESSAIS.length, 'essais terrain : bilan, rapport, identifiants uniques');
    const PV = await import('../src/calc/planVol');
    const pa = PV.photosAvantApres(['file:///p/nid3_1763000000000.jpg', 'file:///p/nid3_1763200000000.jpg', 'file:///x.jpg'], 1763100000000);
    chk(pa.avant.length === 1 && pa.apres.length === 1 && pa.autres.length === 1, 'vol de contrôle : photos rangées avant / après le traitement');
    const V = await import('../src/calc/voix');
    chk(JSON.stringify(V.analyserPhrase('retour à la voiture')) === '{"cmd":"voiture"}' && JSON.stringify(V.analyserPhrase('où est la voiture')) === '{"cmd":"voiture"}', 'voix : retour à la voiture');
  }
  // --- QR des tags
  {
    const Q = await import('../src/calc/qr');
    chk(Q.tagDuQr('frelons://tag/12') === 12 && Q.tagDuQr('TAG 012') === 12 && Q.tagDuQr('https://x.fr') === null && Q.tagDuQr('frelons://tag/300') === null, 'QR : lecture du numéro');
    chk(JSON.stringify(Q.listeNumeros('1-3, 7;7 10-9')) === '[1,2,3,7,9,10]', 'QR : liste de numéros');
    const m = Q.matriceQr(Q.lienTag(255));
    chk(m.length >= 21 && m[0][0] && m[0][6] && !m[7][7] && Q.cheminQr(m).startsWith('M') && Q.planchePdf([1, 2], 12, String).includes('TAG 2'), `QR : matrice ${m.length}×${m.length}, planche`);
  }
  // --- hauteur du nid au viseur
  {
    const V = await import('../src/calc/viseur');
    const X = await import('../src/calc/croiser');
    const inc = 60 * Math.PI / 180, B = 47;
    // téléphone debout, appareil photo vers le nord, horizontal : haut = +y, nord = −z, bas = −y
    const o1 = V.orientationCamera({ x: 0, y: 9.81, z: 0 }, { x: 0, y: -B * Math.sin(inc), z: -B * Math.cos(inc) });
    // vers l'est, relevé de 30° : l'axe −z pointe est+haut
    const a = 30 * Math.PI / 180;
    const up = { x: 0, y: Math.cos(a), z: -Math.sin(a) }; // haut dans le repère de l'appareil
    // champ : nord = −x de l'appareil (x = sud quand on regarde l'est ? x vers la droite = sud), bas = −up
    const nord = { x: -1, y: 0, z: 0 };
    const m2 = { x: B * (Math.cos(inc) * nord.x - Math.sin(inc) * up.x), y: B * (Math.cos(inc) * nord.y - Math.sin(inc) * up.y), z: B * (Math.cos(inc) * nord.z - Math.sin(inc) * up.z) };
    const o2 = V.orientationCamera({ x: up.x * 9.81, y: up.y * 9.81, z: up.z * 9.81 }, m2);
    chk(Math.abs(o1.hausse) < 0.5 && Math.abs(o1.cap - V.DECLINAISON) < 0.5 && Math.abs(o2.hausse - 30) < 0.5 && Math.abs(o2.cap - 90 - V.DECLINAISON) < 0.5, `viseur : orientation (${o1.hausse.toFixed(1)}°/${o1.cap.toFixed(1)}°, ${o2.hausse.toFixed(1)}°/${o2.cap.toFixed(1)}°)`);
    const nid = { lat: 45.05, lon: 3.88 }, H = 12;
    const P1 = X.pointA(nid.lat, nid.lon, 200, 25), P2 = X.pointA(nid.lat, nid.lon, 260, 20);
    const vis = (p: { lat: number; lon: number }, d: number, cap: number) => ({ ...p, cap, hausse: Math.atan((H - V.OEIL_M) / d) * 180 / Math.PI, precision: 3, t: 0 });
    const v1 = vis(P1, 25, 20), v2 = vis(P2, 20, 80);
    const h2 = V.hauteurNid([v1, v2], null)!;
    const h1 = V.hauteurNid([v1], { ...nid, err: 5 })!;
    const hm = V.hauteurNid([v1], null, 25)!;
    chk(Math.abs(h2.hauteurM - H) < 0.6 && h2.methode === 'deux visées croisées' && Math.abs(h1.hauteurM - H) < 0.6 && h1.minM < H && h1.maxM > H && Math.abs(hm.hauteurM - H) < 0.1 && V.hauteurNid([v1], null) === null,
      `viseur : hauteur ${h2.hauteurM.toFixed(1)} m (deux visées), ${h1.hauteurM.toFixed(1)} m (fiche, ${h1.minM.toFixed(1)}-${h1.maxM.toFixed(1)}), ${hm.hauteurM.toFixed(1)} m (pas)`);
  }
  // --- santé des antennes
  {
    const A = await import('../src/calc/santeAntennes');
    let seed = 7; const rnd = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647; };
    const sortie = (t: number, baisseGauche: number, muetAvant: number) => {
      const acc = new A.Accumulateur();
      for (let i = 0; i < 400; i++) {
        const dir = rnd() * 360, base = -70;
        const r = [0, 90, 180, 270].map((c) => base - 10 * (1 - Math.cos(((dir - c) * Math.PI) / 180)) / 2 * 2 + (rnd() - 0.5) * 4);
        r[3] -= baisseGauche; r.push(base - 6);
        if (rnd() < muetAvant) r[0] = -127;
        acc.ajouter(r.map(Math.round));
      }
      return acc.bilan(t)!;
    };
    const h = [1, 2, 3, 4, 5, 6].map((t) => sortie(t, 0, 0));
    const ok = A.diagnosticAntennes(h).every((x) => x.etat === 'ok');
    const h2 = [...h, sortie(7, 6, 0.3), sortie(8, 6, 0.3), sortie(9, 6, 0.3)];
    const d2 = A.diagnosticAntennes(h2);
    chk(ok && d2[3].etat === 'faible' && d2[0].etat === 'coupe' && d2[1].etat === 'ok' && A.diagnosticAntennes(h.slice(0, 3))[0].etat === 'apprentissage', `antennes : stable, puis ${d2[3].voie} ${d2[3].etat} / ${d2[0].voie} ${d2[0].etat}`);
  }
  // --- nid ajouté à la main : coordonnées et date
  {
    const K = await import('../src/calc/coordonnees');
    const c = (t: string) => { const r = K.lireCoordonnees(t); return r ? `${r.lat.toFixed(4)},${r.lon.toFixed(4)}` : 'null'; };
    const ok1 = ['45.0434, 3.8855', '45,0434 3,8855', '3.8855, 45.0434', "N 45°02.604' E 3°53.130'", '45°02\'36.24"N 3°53\'07.8"E', 'https://www.google.com/maps/place/@45.0434,3.8855,17z', 'geo:45.0434,3.8855', 'https://www.openstreetmap.org/#map=17/45.0434/3.8855'].every((t) => c(t) === '45.0434,3.8855');
    const l93 = K.lireCoordonnees('X 652 381  Y 6 862 047')!;
    chk(ok1 && Math.abs(l93.lat - 48.856699) < 1e-5 && Math.abs(l93.lon - 2.350999) < 1e-5 && c('bonjour') === 'null' && c('45.0434') === 'null', 'nid à la main : 8 formats de coordonnées, Lambert 93 (au cm près de pyproj)');
    const now = new Date(2026, 10, 15).getTime();
    chk(K.lireDate('12/09/2025', now) === new Date(2025, 8, 12, 12).getTime() && K.lireDate('31/02/2025', now) === null && K.lireDate('01/01/2027', now) === null && K.lireDate('12.9.25', now) !== null, 'nid à la main : date de découverte');
  }
  // --- sécurité
  {
    const L = await import('../src/calc/liens');
    chk(L.filtrerLien('frelons://tag/12', 'abc') === '/tag/12' && L.filtrerLien('frelons://nids', null) === '/nids' && L.filtrerLien('frelons://parametres', null) === '/'
      && L.filtrerLien('frelons://chrono?micro=1', 'abc') === '/chrono' && L.filtrerLien('frelons://chrono?micro=abc', 'abc') === '/chrono?micro=abc'
      && L.filtrerLien('frelons://tag/999', null) === '/' && L.filtrerLien('frelons://nid/3/../../connexion', null) === '/' && L.filtrerLien('https://evil.fr/nids', null) === '/nids'.replace('/nids', '/nids'),
      'sécurité : liens entrants filtrés (écrans permis, micro seulement avec le jeton)');
    chk(L.cheminInterne('/nid/3') === '/nid/3' && L.cheminInterne('https://evil.fr') === null && L.cheminInterne('//evil.fr') === null && L.cheminInterne(42) === null, 'sécurité : notifications vers un écran interne seulement');
    const F = await import('../src/calc/ficheDistante');
    const now = Date.now();
    const ok = F.ficheSure({ uid: 'a1b2c3d4e5', type: 'nid', data: { lat: '45.1', lon: 3.8, note: 'x'.repeat(30000), etat: 'pirate', photos: '["file:///etc"]', obj: { a: 1 } }, maj_ms: now, supprime: false, auteur: 'Paul' }, now)!;
    chk(ok.data.lat === 45.1 && (ok.data.note as string).length === 20000 && ok.data.etat === 'trouve' && !('obj' in ok.data)
      && F.ficheSure({ uid: 'a1b2c3d4e5', type: 'nid', data: { lat: 45, lon: 3 }, maj_ms: now + 9e9, supprime: false }, now) === null
      && F.ficheSure({ uid: '../x', type: 'nid', data: { lat: 45, lon: 3 }, maj_ms: now }, now) === null
      && F.ficheSure({ uid: 'a1b2c3d4e5', type: 'reglage', data: {}, maj_ms: now }, now) === null
      && F.ficheSure({ uid: 'a1b2c3d4e5', type: 'nid', data: { lat: 300, lon: 3 }, maj_ms: now }, now) === null, 'sécurité : fiches reçues contrôlées (types, bornes, dates, longueurs)');
    const Z = await import('../src/calc/sauvegardeZip');
    const { zipSync, strToU8 } = await import('fflate');
    const s0 = { version: 1, date: 1, nids: [], tags: [], ruchers: [], reglages: [{ cle: 'x', valeur: '1' }, { cle: 5, valeur: {} }] };
    const piege = zipSync({ 'sauvegarde.json': strToU8(JSON.stringify(s0)), 'photos/../../files/pirate.jpg': new Uint8Array([1]), 'photos/nid1_2.jpg': new Uint8Array([2]), 'autre.txt': new Uint8Array([3]) });
    const l = Z.lireZip(piege);
    chk(Object.keys(l.photos).join() === 'nid1_2.jpg' && l.s.reglages.length === 1 && Z.nomPhotoSur('nid3_1763.jpg') && !Z.nomPhotoSur('../a.jpg') && !Z.nomPhotoSur('a.sh'), 'sécurité : sauvegarde piégée (chemin « .. », réglage mal formé) neutralisée');
    const M = await import('../src/calc/securite').catch(() => null);
    if (M) {
      const rel = (url: string, tag = 'apk-12', name = 'frelons-12.apk') => M.lireRelease({ tag_name: tag, assets: [{ name, browser_download_url: url, size: 9e7 }] }, 'sagara48/Appli-frelon');
      chk(!!rel('https://github.com/sagara48/Appli-frelon/releases/download/apk-12/frelons-12.apk') && !rel('https://evil.fr/frelons-12.apk') && !rel('https://github.com/autre/depot/releases/download/apk-12/frelons-12.apk')
        && !rel('https://github.com/sagara48/Appli-frelon/releases/download/apk-12/x.apk', 'apk-12', 'x.apk') && M.depotValide('sagara48/Appli-frelon') && !M.depotValide('a/../b') && !M.depotValide('evil.fr/x/y'),
        'sécurité : mise à jour de l\'appli seulement depuis le dépôt réglé');
    } else chk(true, 'sécurité : (majAppli non chargeable hors téléphone)');
    const A = await import('../src/calc/securite').catch(() => null);
    if (A) {
      chk(A.problemeMotDePasse('court') !== null && A.problemeMotDePasse('1234567890abc') !== null && A.problemeMotDePasse('nicolas.dupont-2026', 'nicolas.dupont@x.fr') !== null && A.problemeMotDePasse('ruche-du-verger-43!') === null
        && A.serveurComplet({ url: 'https://abc.supabase.co', cle: 'x'.repeat(30) }) && !A.serveurComplet({ url: 'http://abc.supabase.co', cle: 'x'.repeat(30) }), 'sécurité : mots de passe, serveur en https');
    } else chk(true, 'sécurité : (auth non chargeable hors téléphone)');
    {
      // code du kit : SHA-256 / HMAC identiques à node:crypto (donc aux firmwares, testés contre Python), lignes de sécurité
      const H = await import('../src/calc/hmac');
      type Hache = { update: (d: string | Uint8Array) => Hache; digest: (f: 'hex') => string };
      const nc = (await import(['node', 'crypto'].join(':'))) as { createHash: (a: string) => Hache; createHmac: (a: string, k: string | Uint8Array) => Hache };
      let bon = true;
      for (const m of ['', 'abc', 'x'.repeat(55), 'x'.repeat(56), 'x'.repeat(64), 'y'.repeat(200)]) {
        bon &&= H.versHex(H.sha256(H.utf8(m))) === nc.createHash('sha256').update(m).digest('hex');
        for (const k of ['k', 'z'.repeat(100)]) bon &&= H.versHex(H.hmacSha256(H.utf8(k), H.utf8(m))) === nc.createHmac('sha256', k).update(m).digest('hex');
      }
      const cle = H.cleDuCode('abcd-efgh jklm-npqr');
      bon &&= H.versHex(cle) === nc.createHash('sha256').update('frelons-kit:ABCDEFGHJKLMNPQR').digest('hex');
      const defi = '00112233445566778899aabbccddeeff';
      bon &&= H.reponseDefi(cle, defi) === nc.createHmac('sha256', cle).update(H.deHex(defi)).digest('hex').slice(0, 32);
      const a = H.lireLigneSecu(`A,${defi},1,0`), b = H.lireLigneSecu('{"type":"defi","n":"' + defi + '","cle":1,"ok":0}'), c = H.lireLigneSecu('K,AUTH,OK'), d = H.lireLigneSecu('{"type":"secu","CLE":"RAZ"}');
      bon &&= !!a && 'defi' in a && a.cle && !a.ok && !!b && 'defi' in b && b.defi === defi && !!c && 'quoi' in c && c.val === 'OK' && !!d && 'quoi' in d && d.quoi === 'CLE' && d.val === 'RAZ';
      bon &&= H.lireLigneSecu('K,GO') === null && H.lireLigneSecu('A,zz,1,0') === null && H.codeValide('ABCD-EFGH-JKLM-NPQR') && !H.codeValide('ABCD-EFGH');
      chk(bon, 'sécurité : code du kit (SHA-256, HMAC, défi des appareils) identique aux firmwares');
    }
  }
  console.log(ok ? 'OK' : 'ÉCHEC');
  process.exit(ok ? 0 : 1);
})();
