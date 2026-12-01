/**
 * Liaison Bluetooth avec le toit (« TOIT-Frelons ») et le portatif (« RX-Frelons »), service UART Nordic.
 * Le module natif n'existe que dans l'APK (pas dans Expo Go) : il est chargé à la demande.
 */
import { PermissionsAndroid, Platform } from 'react-native';
import type { BleManager, Device, Subscription } from 'react-native-ble-plx';
import { recevoirLigneToit, store } from '../store/store';
import { parseToit } from '../proto/toit';
import { journaliser } from '../services/journal';
import { param } from '../services/parametres';
import { lireLigneSecu, reponseDefi, versHex, type LigneSecu } from '../calc/hmac';
import { cleKit } from '../services/codeKit';

/** Sécurité de la liaison (firmwares 1.5.0, secu.c) : ancien = firmware sans sécurité ; ouvert = pas de code du kit dans
 *  l'appareil ; protege = code du kit posé et connexion authentifiée ; code = appareil protégé mais pas de code dans
 *  l'appli ; refuse = le code de l'appli n'est pas celui de l'appareil. */
export type EtatSecu = 'inconnu' | 'ancien' | 'ouvert' | 'protege' | 'code' | 'refuse';

export const NUS = '6e400001-b5a3-f393-e0a9-e50e24dcca9e';
const NUS_RX = '6e400002-b5a3-f393-e0a9-e50e24dcca9e'; // écriture vers l'appareil
const NUS_TX = '6e400003-b5a3-f393-e0a9-e50e24dcca9e'; // notifications de l'appareil
/** Noms Bluetooth par défaut (réglables dans Paramètres → Bluetooth). */
export const NOM_TOIT = 'TOIT-Frelons';
export const NOM_PORTATIF = 'RX-Frelons';

let manager: BleManager | null = null;
export function ble(): BleManager {
  if (!manager) {
    // eslint-disable-next-line @typescript-eslint/no-require-imports
    const { BleManager: M } = require('react-native-ble-plx') as typeof import('react-native-ble-plx');
    manager = new M();
  }
  return manager;
}

/** Autorisations déjà accordées (sans rien demander) : pour la connexion automatique. */
export async function permissionsAccordees(): Promise<boolean> {
  if (Platform.OS !== 'android') return true;
  const P = PermissionsAndroid.PERMISSIONS;
  const l = Number(Platform.Version) >= 31 ? [P.BLUETOOTH_SCAN, P.BLUETOOTH_CONNECT] : [P.ACCESS_FINE_LOCATION]; // avant Android 12 : la localisation
  for (const p of l) if (!(await PermissionsAndroid.check(p).catch(() => false))) return false;
  return true;
}
export async function permissions(): Promise<boolean> {
  if (Platform.OS !== 'android') return true;
  const P = PermissionsAndroid.PERMISSIONS;
  const r = await PermissionsAndroid.requestMultiple([P.BLUETOOTH_SCAN, P.BLUETOOTH_CONNECT, P.ACCESS_FINE_LOCATION]);
  return Object.values(r).every((v) => v === PermissionsAndroid.RESULTS.GRANTED);
}

const b64enc = (s: string) => btoa(s);
const b64dec = (s: string) => atob(s);

/** Une liaison UART : reconstitue les lignes (un message peut en contenir plusieurs ou une moitié). */
export class LiaisonUart {
  private device: Device | null = null;
  private sub: Subscription | null = null;
  private tampon = '';
  private voulu = false; // vrai tant que l'utilisateur veut rester connecté (reconnexion automatique)
  private essais = 0;
  private attenteSecu: ((l: LigneSecu) => void) | null = null;
  private messageFin: string | null = null;
  private abonnesSecu = new Set<() => void>();
  private etatSecuV: EtatSecu = 'inconnu';
  get etatSecu() { return this.etatSecuV; }
  private majSecu(e: EtatSecu) { this.etatSecuV = e; this.abonnesSecu.forEach((f) => f()); }
  /** Pour l'écran Sécurité des appareils (useSyncExternalStore). */
  abonnerSecu = (f: () => void) => { this.abonnesSecu.add(f); return () => { this.abonnesSecu.delete(f); }; };
  private surEtat: (etat: 'recherche' | 'connecte' | 'arrete' | 'erreur', msg: string) => void;
  /** Nom court dans le journal de mise au point. */
  private get app() { return this.role; }
  /** Nom Bluetooth cherché (réglable dans Paramètres). */
  private get nom() { return this.nomDe(); }
  constructor(private role: 'toit' | 'portatif' | 'drone', private nomDe: () => string, private surLigne: (l: string) => void, surEtat: (etat: 'recherche' | 'connecte' | 'arrete' | 'erreur', msg: string) => void, private comprend: (l: string) => boolean = () => true, private avecSecu = false) {
    this.surEtat = (etat, msg) => { journaliser(this.app, etat === 'erreur' ? 'erreur' : 'etat', msg || etat); surEtat(etat, msg); };
  }

  /** Vrai après un « Déconnecter » de l'utilisateur : la connexion automatique ne s'en mêle plus. */
  get refuse() { return this.refuseUtil; }
  /** Vrai pendant une recherche ou une reconnexion en cours (le scan Bluetooth est déjà pris). */
  get occupe() { return this.voulu && !this.device && this.essais < 20; }
  private refuseUtil = false;

  async connecter(delaiMs = 15000) {
    this.voulu = true; this.essais = 0; this.refuseUtil = false;
    await this.ouvrir(delaiMs);
  }

  private async ouvrir(delaiMs: number) {
    if (!(await permissions())) { this.surEtat('erreur', 'Autorisations Bluetooth refusées'); return; }
    const m = ble();
    this.surEtat('recherche', `Recherche de ${this.nom}…`);
    const trouve = await new Promise<Device | null>((ok) => {
      const fin = setTimeout(() => { m.stopDeviceScan(); ok(null); }, delaiMs);
      m.startDeviceScan(null, { allowDuplicates: false }, (err, d) => {
        if (err) { clearTimeout(fin); m.stopDeviceScan(); this.surEtat('erreur', err.message); ok(null); return; }
        if (d && (d.name === this.nom || d.localName === this.nom)) { clearTimeout(fin); m.stopDeviceScan(); ok(d); }
      });
    });
    if (!this.voulu) return; // déconnecté pendant la recherche
    if (!trouve) { this.surEtat('erreur', `${this.nom} introuvable : allumé et à portée ?`); this.relancer(); return; }
    try {
      const d = await trouve.connect({ requestMTU: 247 });
      await d.discoverAllServicesAndCharacteristics();
      this.device = d;
      this.sub = d.monitorCharacteristicForService(NUS, NUS_TX, (err, c) => {
        if (err) { this.surEtat('erreur', err.message); return; }
        if (c?.value) this.recevoir(b64dec(c.value));
      });
      d.onDisconnected(() => {
        this.sub?.remove(); this.sub = null; this.device = null; this.tampon = '';
        if (this.messageFin) { this.surEtat('erreur', this.messageFin); this.messageFin = null; return; }
        if (this.voulu) { this.surEtat('recherche', `${this.nom} perdu : reconnexion…`); this.relancer(); }
        else this.surEtat('arrete', `${this.nom} déconnecté`);
      });
      this.essais = 0;
      if (this.avecSecu && !(await this.securiser())) return;
      this.surEtat('connecte', `Connecté à ${this.nom}${this.etatSecu === 'protege' ? ' (protégé)' : ''}`);
      this.surConnexion?.();
    } catch (e) {
      this.surEtat('erreur', `Connexion impossible : ${(e as Error).message}`);
      this.relancer();
    }
  }

  /** Envoie une commande de sécurité et attend la réponse qui convient (null : pas de réponse à temps). */
  private question<T extends LigneSecu>(cmd: string, bon: (l: LigneSecu) => l is T, ms: number): Promise<T | null> {
    return new Promise((ok) => {
      const fin = setTimeout(() => { this.attenteSecu = null; ok(null); }, ms);
      this.attenteSecu = (l) => { if (bon(l)) { clearTimeout(fin); this.attenteSecu = null; ok(l); } };
      this.envoyer(cmd).catch(() => { clearTimeout(fin); this.attenteSecu = null; ok(null); });
    });
  }
  private static estDefi = (l: LigneSecu): l is Extract<LigneSecu, { defi: string }> => 'defi' in l;
  private static reponse = (q: string) => (l: LigneSecu): l is Extract<LigneSecu, { quoi: string }> => 'quoi' in l && l.quoi === q;

  /** Authentification auprès de l'appareil (défi / réponse avec la clé du kit), et protection d'un appareil encore ouvert. */
  private async securiser(): Promise<boolean> {
    const r = await this.question('hello', LiaisonUart.estDefi, 2500);
    if (!r) { this.majSecu('ancien'); return true; }                     // firmware d'avant 1.5.0 : pas de sécurité
    const cle = cleKit();
    if (!r.cle) {
      this.majSecu('ouvert');
      if (cle) await this.proteger();
      return true;
    }
    if (r.ok) { this.majSecu('protege'); return true; }
    const arreter = async (etat: EtatSecu, msg: string) => {
      this.majSecu(etat); this.messageFin = msg; this.voulu = false; this.refuseUtil = true;
      if (this.device) await this.device.cancelConnection().catch(() => {});
      return false;
    };
    if (!cle) return arreter('code', `${this.nom} est protégé : entrez le code du kit (Paramètres → Sécurité des appareils).`);
    const a = await this.question(`auth ${reponseDefi(cle, r.defi)}`, LiaisonUart.reponse('AUTH'), 3000);
    if (a?.val === 'OK') { this.majSecu('protege'); return true; }
    return arreter('refuse', `${this.nom} refuse le code du kit de l'appli : vérifiez-le (Paramètres → Sécurité des appareils).`);
  }

  /** Pose le code du kit dans l'appareil connecté (encore ouvert, ou déjà protégé par le même code). */
  async proteger(): Promise<'ok' | 'refuse' | 'ancien'> {
    const cle = cleKit();
    if (!cle || !this.device) return 'refuse';
    if (this.etatSecu === 'ancien') return 'ancien';
    const k = await this.question(`cle ${versHex(cle)}`, LiaisonUart.reponse('CLE'), 3000);
    if (k?.val === 'OK') { this.majSecu('protege'); journaliser(this.app, 'etat', 'Appareil protégé par le code du kit'); return 'ok'; }
    journaliser(this.app, 'erreur', 'Protection refusée : sans code, l\'appareil n\'accepte un code que dans les 10 min après sa mise sous tension');
    return 'refuse';
  }
  /** Retire le code du kit de l'appareil connecté (il redevient ouvert). */
  async retirerProtection(): Promise<boolean> {
    if (!this.device || this.etatSecu !== 'protege') return false;
    const k = await this.question('cle raz', LiaisonUart.reponse('CLE'), 3000);
    if (k?.val === 'RAZ') { this.majSecu('ouvert'); return true; }
    return false;
  }
  /** Autorise la mise à jour par Bluetooth (SMP) pendant 10 min : exigé par un appareil protégé. */
  async autoriserMaj(): Promise<void> {
    if (!this.avecSecu || this.etatSecu === 'ancien' || this.etatSecu === 'ouvert') return;
    const k = await this.question('majok', LiaisonUart.reponse('MAJOK'), 3000);
    if (k?.val !== 'OK') throw new Error(`${this.nom} refuse la mise à jour : connexion non authentifiée (code du kit).`);
  }

  /** Reconnexion automatique (perte de portée, appareil redémarré) : jusqu'à 20 essais espacés de 5 à 30 s. */
  private relancer() {
    if (!this.voulu || this.essais >= 20) return;
    this.essais++;
    setTimeout(() => { if (this.voulu && !this.device) this.ouvrir(15000); }, Math.min(30000, 5000 * this.essais));
  }
  /** Appelé après chaque (re)connexion réussie. */
  surConnexion: (() => void) | null = null;

  private recevoir(txt: string) {
    this.tampon += txt;
    let i: number;
    while ((i = this.tampon.indexOf('\n')) >= 0) {
      const l = this.tampon.slice(0, i).replace(/\r$/, '');
      this.tampon = this.tampon.slice(i + 1);
      if (!l) continue;
      const ls = this.avecSecu ? lireLigneSecu(l) : null;
      if (ls) { journaliser(this.app, 'recu', l); this.attenteSecu?.(ls); continue; }   // lignes de sécurité : pas pour l'écran
      journaliser(this.app, 'recu', l, !this.comprend(l)); this.surLigne(l);
    }
    if (this.tampon.length > 2000) { journaliser(this.app, 'erreur', `tampon saturé sans fin de ligne : ${this.tampon.slice(0, 80)}…`); this.tampon = ''; }
  }

  async envoyer(cmd: string) {
    if (!this.device) throw new Error(`${this.nom} non connecté`);
    // la clé et les réponses aux défis ne vont jamais dans le journal (il peut être exporté)
    journaliser(this.app, 'envoye', /^(cle [0-9a-f]|auth )/.test(cmd) ? `${cmd.split(' ')[0]} ••••` : cmd);
    await this.device.writeCharacteristicWithResponseForService(NUS, NUS_RX, b64enc(cmd + '\n'));
  }

  async deconnecter() {
    const etaitActif = this.voulu || this.device !== null;
    this.voulu = false; this.refuseUtil = true;
    this.sub?.remove(); this.sub = null;
    if (this.device) await this.device.cancelConnection().catch(() => {});
    this.device = null; this.majSecu('inconnu');
    if (etaitActif) this.surEtat('arrete', '');
  }

  get connecte() { return this.device !== null; }
  /** L'appareil connecté (pour la mise à jour par Bluetooth sur la même connexion). */
  get appareil() { return this.device; }
}

export const toit = new LiaisonUart(
  'toit', () => param().nomToit,
  (l) => recevoirLigneToit(l, Date.now()),
  (connexion, message) => { if (store.get().source === 'toit') store.set({ connexion, message }); }, // ignoré pendant la simulation
  (l) => parseToit(l) !== null,
  true,
);
toit.surConnexion = () => { toit.envoyer('cfg').catch(() => {}); }; // relire les réglages à chaque (re)connexion

export async function connecterToit() {
  store.remettreAZero({ source: 'toit' });
  await toit.connecter();
}
