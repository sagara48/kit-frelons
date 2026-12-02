/** Rapport de diagnostic en un fichier : versions, état des appareils, paquets gardés, réglages modifiés (sans les
 *  informations personnelles du profil et du compte rendu) et journal complet. À envoyer pour la mise au point. */
import Constants from 'expo-constants';
import { Platform } from 'react-native';
import { DEFAUTS, type Cle } from '../calc/parametres';
import { PROTO_PORTATIF, PROTO_TOIT, type VersionAppareil } from '../calc/versions';
import { store } from '../store/store';
import { lireJournal, texteJournal } from './journal';
import { BUILD } from './majAppli';
import { lirePaquetsGardes } from './paquets';
import { param } from './parametres';
import { partager } from './exports';

/** réglages jamais mis dans le rapport : profil, entreprise, client */
const PERSONNELS = new Set<string>(['nom', 'operateur', 'certibiocide', 'structure', 'entreprise', 'adresseEntreprise', 'telEntreprise', 'consignes']);

const version = (v: VersionAppareil | null) => !v ? 'inconnue (pas connecté depuis le démarrage)'
  : v.absente ? 'firmware d\'avant 1.1.0'
    : `firmware ${v.fw}, protocole ${v.proto}${v.voies ? `, voies ${v.voies.join('/')}` : ''}${v.rst !== undefined ? `, dernier redémarrage cause ${v.rst} il y a ${Math.round((v.upS ?? 0) / 60)} min` : ''}${v.rstVoies ? `, causes des voies ${v.rstVoies.join('/')}` : ''}`;
const age = (ms: number) => (ms ? `il y a ${Math.round((Date.now() - ms) / 1000)} s` : 'jamais');

export function texteDiagnostic(): string {
  const e = store.get(), p = param(), d = new Date();
  const s = e.toit, c = e.config, st = e.portatif.st;
  const modifies = (Object.keys(DEFAUTS) as Cle[])
    .filter((k) => !PERSONNELS.has(k) && JSON.stringify(p[k]) !== JSON.stringify(DEFAUTS[k]))
    .map((k) => `  ${k} = ${JSON.stringify(p[k])} (par défaut ${JSON.stringify(DEFAUTS[k])})`);
  const paquets = Object.entries(lirePaquetsGardes()).map(([a, q]) => `${a} ${q!.version}`);
  const journal = lireJournal();
  const problemes = journal.filter((x) => x.sens === 'erreur' || x.incomprise).length;
  const entete = [
    'Rapport de diagnostic – Appli Frelons',
    `Fait le ${d.toLocaleString('fr-FR')}`,
    `Appli ${Constants.expoConfig?.version ?? '?'}${BUILD ? ` (n° ${BUILD})` : ''} · ${Platform.OS} ${String(Platform.Version)} · protocoles compris : toit ${PROTO_TOIT}, portatif ${PROTO_PORTATIF}`,
    '',
    `Toit : ${e.source === 'toit' ? e.connexion : `source ${e.source}`}${e.message ? ` (${e.message})` : ''}`,
    `  ${version(e.versionToit)}`,
    s ? `  batterie ${s.battPct} % (${s.vbat} V)${s.charge ? ', en charge' : ''}${s.usb ? ', USB' : ''} · voies OK ${s.voiesOk} · GPS ${s.sats} sat. · cap ${s.cap}° (${s.capGyro === 1 || s.capGyro === 2 ? 'gyroscope' : 'GPS'}) · ${s.nReleves} relevés` : '  pas de ligne d\'état reçue',
    c ? `  réglages : avant ${c.fwd}°, ouverture ${c.beam}°, gains ${c.gains.join('/')} dB, vitesse mini ${c.vmin} km/h` : '',
    `Portatif : ${e.portatif.source === 'ble' ? e.portatif.connexion : `source ${e.portatif.source}`}${e.portatif.message ? ` (${e.portatif.message})` : ''}, dernière ligne ${age(e.portatif.recuMs)}`,
    `  ${version(e.portatif.version)}`,
    st ? `  tag suivi ${st.tag} · ${st.rssi} dBm · batterie ${st.bat} % · GPS ${st.fix ? `${st.sats} sat.` : 'sans position'} · voie RF ${st.lna} · boussole ${st.cmp ?? '?'}` : '',
    `Paquets de mise à jour gardés : ${paquets.length ? paquets.join(', ') : 'aucun'}`,
    `Réglages modifiés (hors profil) : ${modifies.length ? '' : 'aucun'}`,
    ...modifies,
    `Journal : ${journal.length} lignes, ${problemes} problème(s)`,
    '',
  ].filter((l) => l !== '');
  return texteJournal(journal, entete);
}

export async function partagerDiagnostic() {
  const d = new Date();
  await partager(`diagnostic_frelons_${d.toISOString().slice(0, 16).replace(/[-:T]/g, '')}.txt`, texteDiagnostic(), 'text/plain');
}
