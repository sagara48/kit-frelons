/**
 * Compatibilité des protocoles Bluetooth : firmwares (toit = chef, portatif = rx_v2) ↔ appli (src/proto).
 * Les lignes envoyées par les firmwares sont extraites de leur code par firmware/essais/protocoles/extraire.py.
 *   python3 ../firmware/essais/protocoles/extraire.py /tmp/proto.json && npx tsx scripts/test_protocoles.ts /tmp/proto.json
 * Vérifie : 1) chaque ligne envoyée est lue par l'appli (ou par un service nommé ci-dessous), sans champ illisible ;
 * 2) les champs lus viennent du bon argument du firmware (un champ ajouté au milieu décalerait tout) ;
 * 3) chaque commande de l'appli est reconnue par le firmware.
 */
import { cmdToit, parseToit } from '../src/proto/toit';
import { cmdPortatif, parsePortatif, type LignePortatif } from '../src/proto/portatif';

type Ligne = { appareil: 'toit' | 'portatif'; source: string; format: string; args: string[]; echantillon: string };
type Donnees = { lignes: Ligne[]; commandes: Record<'toit' | 'portatif', string[]> };

async function principal() {
  // module de Node chargé à l'exécution (l'appli n'a pas les types de Node)
  const fs = (await import('node:' + 'fs')) as { readFileSync: (p: string, e: string) => string };
  const d = JSON.parse(fs.readFileSync(process.argv[2] ?? '/tmp/proto.json', 'utf8')) as Donnees;

  let echecs = 0, verifs = 0;
  const verif = (ok: boolean, msg: string) => { verifs++; if (!ok) { echecs++; console.log(`  ECHEC ${msg}`); } };

  /** lignes du portatif lues ailleurs que dans parsePortatif (ou gardées telles quelles) */
  const PORTATIF_AILLEURS: Record<string, string> = {
    cal: 'services/etalonnages.ts', voit: 'services/voiture.ts', f: 'enregistrement d\'essai brut (gardé tel quel)',
  };
  /** champs JSON indispensables à l'appli, par type (les noms sont vérifiés par TypeScript) */
  const REQUIS: { [K in LignePortatif['type']]: (keyof Extract<LignePortatif, { type: K }>)[] } = {
    st: ['tag', 'rssi', 'raw', 'trend', 'age', 'hdg', 'fix', 'lat', 'lon', 'sats', 'bat', 'lna'],
    sw: ['act', 'pct', 'ok', 'brg', 'nfix'], tag: ['id', 'rssi', 'age', 'lat', 'lon'], nest: ['lat', 'lon', 'err'],
    pas: ['tag', 'lat', 'lon', 'rssi', 'utc'], ver: ['fw', 'proto'], est: ['tag', 'lat', 'lon', 'err', 'ok', 'n', 'marche', 'p1m'],
    etal: ['id', 'p1m', 'n'], ordre: ['tag', 'ordre', 'res'], chg: ['tag', 'batt', 'fw', 'rssi', 'utc'],
    tour: ['tag', 'brg', 'ctr', 'n', 'fix', 'lat', 'lon', 'utc'],
  };
  /** origine des champs des lignes du toit : champ lu par l'appli → argument du firmware (expression C) */
  const ORIGINE: Record<string, [string, RegExp][]> = {
    R: [['utc', /^u$/], ['tag', /a->tag/], ['seq', /a->seq/], ['r.0', /a->r\[0\]/], ['r.1', /a->r\[1\]/], ['r.2', /a->r\[2\]/],
      ['r.3', /a->r\[3\]/], ['r.4', /a->r\[4\]/], ['rel', /\(double\)rel$/], ['abs', /\(double\)ab$/], ['q', /\(double\)q$/],
      ['lat', /\blat\b/], ['lon', /\blon\b/], ['cap', /cap_ok/], ['vitesse', /kmh/], ['pile', /pile/], ['etat', /etat/]],
    S: [['battPct', /\.pct$/], ['vbat', /vbat/], ['voiesOk', /voies_ok/], ['sats', /sats/], ['lat', /->lat\b/], ['lon', /->lon\b/],
      ['cap', /^\(double\)cap$/], ['vitesse', /kmh/], ['nReleves', /n_releves/], ['utc', /gps_utc/], ['calN', /calib_n/], ['capGyro', /^src$/]],
    C: [['fwd', /fwd/], ['beam', /beam/], ['gains.0', /gain\[0\]/], ['gains.1', /gain\[1\]/], ['gains.2', /gain\[2\]/], ['gains.3', /gain\[3\]/], ['vmin', /vmin/]],
    V: [['proto', /PROTO_TOIT/], ['voies.0', /voie_fw\[0\]/], ['voies.3', /voie_fw\[3\]/], ['rst', /cause_rst/], ['upS', /uptime/],
      ['rstVoies.0', /voie_rst\[0\]/], ['rstVoies.3', /voie_rst\[3\]/]],
    N: [['tag', /m\[4\]/], ['lat', /^la\b/], ['lon', /^lo\b/], ['errM', /^e$/]],
    KRESULTAT: [['fwd', /fwd/], ['beam', /beam/], ['gains.0', /gain\[0\]/], ['gains.3', /gain\[3\]/], ['errDeg', /\(double\)err$/], ['n', /^n$/], ['errDiag', /err_diag/]],
  };
  const lire = (o: unknown, chemin: string): unknown => chemin.split('.').reduce<unknown>((x, k) => (x as Record<string, unknown> | undefined)?.[k], o);
  const nanDans = (o: unknown, p = ''): string[] =>
    typeof o === 'number' ? (Number.isNaN(o) ? [p] : []) : o && typeof o === 'object' ? Object.entries(o).flatMap(([k, v]) => nanDans(v, p ? `${p}.${k}` : k)) : [];

  let nToit = 0, nPortatif = 0;
  for (const l of d.lignes) {
    const ou = `${l.source} « ${l.echantillon.slice(0, 70)} »`;
    if (l.appareil === 'toit') {
      nToit++;
      const p = parseToit(l.echantillon);
      verif(p !== null, `${ou} : ligne du toit non lue par l'appli`);
      if (!p) continue;
      const nan = nanDans(p).filter((k) => !(p.kind === 'K' && k === 'message'));
      verif(nan.length === 0, `${ou} : champ(s) illisible(s) ${nan.join(', ')}`);
      const cle = p.kind === 'K' ? `K${p.type}` : p.kind;
      for (const [champ, re] of ORIGINE[cle] ?? []) {
        const j = l.args.findIndex((a) => re.test(a));
        verif(j >= 0, `${ou} : argument ${re} introuvable pour « ${champ} »`);
        if (j >= 0) verif(lire(p, champ) === 1000 + j, `${ou} : « ${champ} » lu ${String(lire(p, champ))}, attendu l'argument ${j + 1} (${l.args[j]})`);
      }
    } else {
      nPortatif++;
      let o: { type?: string } | null = null;
      try { o = JSON.parse(l.echantillon); } catch { /* */ }
      verif(o !== null, `${ou} : JSON invalide`);
      if (!o) continue;
      if (o.type && o.type in PORTATIF_AILLEURS) continue;
      const p = parsePortatif(l.echantillon);
      verif(p !== null, `${ou} : type « ${o.type} » non lu par l'appli`);
      if (!p) continue;
      const manque = (REQUIS[p.type] as string[]).filter((k) => !(k in o!));
      verif(manque.length === 0, `${ou} : champ(s) attendu(s) par l'appli absent(s) : ${manque.join(', ')}`);
    }
  }

  // commandes : chaque commande de l'appli doit être reconnue par le firmware (premier mot)
  const exemples = (cmds: Record<string, (...a: never[]) => string>) =>
    Object.entries(cmds).map(([nom, f]) => { const a = [1, 2, 3, 4] as never[]; return [nom, (f as (...x: unknown[]) => string)(...(nom === 'nid' ? [44.9, 3.9, 30, 7] : nom === 'cible' ? [44.9, 3.9, 'nid'] : nom === 'ordre' ? [3, 'ping'] : nom === 'lna' ? ['auto'] : nom === 'gps' ? ['int'] : a))] as const; });
  for (const [app, cmds] of [['toit', cmdToit], ['portatif', cmdPortatif]] as const) {
    for (const [nom, c] of exemples(cmds as unknown as Record<string, (...a: never[]) => string>)) {
      const mot = c.split(' ')[0];
      verif(d.commandes[app].includes(mot), `commande ${app} « ${c} » (${nom}) : « ${mot} » inconnu du firmware`);
    }
  }

  verif(nToit >= 20 && nPortatif >= 15, `trop peu de lignes extraites (toit ${nToit}, portatif ${nPortatif}) : extraire.py à revoir`);
  console.log(`protocoles : ${nToit} lignes du toit, ${nPortatif} du portatif, ${verifs} vérifications, ${echecs} échec(s)`);
  process.exit(echecs ? 1 : 0);
}
principal().catch((e) => { console.log(e); process.exit(1); });
