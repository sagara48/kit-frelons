/** Sécurité des appareils (firmwares 1.5.0) : un code du kit, commun au toit, au portatif et à l'écran de la voiture.
 *  Un appareil protégé ne parle qu'à un téléphone ou un écran qui connaît ce code, et n'accepte une mise à jour que
 *  par cette connexion ; personne d'autre à portée de Bluetooth ne peut le commander ni lire ce qu'il envoie. */
import React, { useState, useSyncExternalStore } from 'react';
import { Alert, ScrollView, Share, Text, View } from 'react-native';
import { Bouton, Carte, Champ, EnTete, Titre, s } from '@/ui/composants';
import { C, police } from '@/ui/theme';
import { toit, type EtatSecu, type LiaisonUart } from '@/sources/ble';
import { liaisonPortatif } from '@/sources/portatif';
import { definirCode, genererCode, useCodeKit } from '@/services/codeKit';
import { verifierUtilisateur } from '@/services/verrou';
import { codeValide } from '@/calc/hmac';

const TEXTE: Record<EtatSecu, string> = {
  inconnu: 'non connecté',
  ancien: 'firmware sans sécurité (avant 1.5.0) : à mettre à jour',
  ouvert: 'ouvert : n\'importe quel téléphone peut le commander',
  protege: 'protégé par le code du kit',
  code: 'protégé, mais l\'appli n\'a pas le code',
  refuse: 'protégé par un autre code',
};
const COULEUR: Record<EtatSecu, string> = { inconnu: C.discret, ancien: C.accent, ouvert: C.accent, protege: C.ok, code: C.alerte, refuse: C.alerte };

function useEtat(l: LiaisonUart) { return useSyncExternalStore(l.abonnerSecu, () => l.etatSecu, () => l.etatSecu); }

export default function Securite() {
  const code = useCodeKit();
  const eToit = useEtat(toit), ePort = useEtat(liaisonPortatif);
  const [vu, setVu] = useState(false);
  const [saisie, setSaisie] = useState('');
  const [msg, setMsg] = useState('');

  const montrer = async () => { if (await verifierUtilisateur('Afficher le code du kit')) setVu(true); };
  const creer = () => {
    const nouveau = () => { definirCode(genererCode()); setVu(true); setMsg('Code créé. Notez-le sur papier, puis connectez le toit et le portatif dans les 10 min qui suivent leur mise sous tension.'); };
    if (!code) { nouveau(); return; }
    Alert.alert('Nouveau code du kit', 'Les appareils déjà protégés par l\'ancien code ne répondront plus à l\'appli : retirez d\'abord leur protection (appareil connecté), ou effacez leur code par la console USB.', [
      { text: 'Annuler', style: 'cancel' }, { text: 'Créer quand même', style: 'destructive', onPress: nouveau },
    ]);
  };
  const enregistrer = () => {
    if (!codeValide(saisie)) { setMsg('Code incomplet : 16 lettres ou chiffres (les tirets ne comptent pas).'); return; }
    definirCode(saisie); setSaisie(''); setMsg('Code enregistré : reconnectez le toit et le portatif.');
  };
  const proteger = async (l: LiaisonUart, nom: string) => {
    const r = await l.proteger();
    setMsg(r === 'ok' ? `${nom} protégé.` : r === 'ancien' ? `${nom} : mettez d'abord son firmware à jour (1.5.0).`
      : `${nom} refuse : sans code, il n'en accepte un que dans les 10 min après sa mise sous tension. Éteignez-le, rallumez-le, reconnectez-le.`);
  };
  const retirer = (l: LiaisonUart, nom: string) => Alert.alert(`Retirer la protection du ${nom}`, 'N\'importe quel téléphone à portée pourra de nouveau le commander.', [
    { text: 'Annuler', style: 'cancel' },
    { text: 'Retirer', style: 'destructive', onPress: async () => setMsg((await l.retirerProtection()) ? `${nom} : protection retirée.` : `${nom} : impossible (non connecté ou non protégé).`) },
  ]);

  const ligne = (nom: string, e: EtatSecu, l: LiaisonUart) => (
    <View style={{ paddingVertical: 8, borderTopWidth: 1, borderTopColor: C.ligne, gap: 6 }}>
      <Text style={{ color: C.encre, fontWeight: '700' }}>{nom} : <Text style={{ color: COULEUR[e], fontWeight: '600' }}>{TEXTE[e]}</Text></Text>
      {e === 'ouvert' && !!code && <Bouton titre={`Protéger le ${nom.toLowerCase()} avec le code du kit`} onPress={() => { proteger(l, nom).catch(() => {}); }} />}
      {e === 'protege' && <Text onPress={() => retirer(l, nom.toLowerCase())} style={[s.discret, { textDecorationLine: 'underline' }]}>Retirer la protection</Text>}
    </View>
  );

  return (
    <ScrollView style={s.ecran} contentContainerStyle={s.contenu} keyboardShouldPersistTaps="handled">
      <EnTete titre="Sécurité des appareils" />
      <Text style={s.discret}>Sans code, n'importe qui à portée de Bluetooth peut se connecter au toit ou au portatif, lire les positions des tags et leur envoyer des ordres. Avec le code du kit, ils ne répondent qu'à vos téléphones et à votre écran.</Text>

      <Carte>
        <Titre>Code du kit</Titre>
        {code ? (
          <>
            <Text style={{ color: C.encre, fontSize: police.normal + 4, fontWeight: '800', letterSpacing: 1, marginVertical: 6 }} selectable={vu}>{vu ? code : '••••-••••-••••-••••'}</Text>
            <View style={[s.ligne, { gap: 8, flexWrap: 'wrap' }]}>
              {!vu ? <Bouton titre="Afficher" onPress={() => { montrer().catch(() => {}); }} /> : <Bouton titre="Masquer" onPress={() => setVu(false)} />}
              {vu && <Bouton titre="Copier / envoyer" onPress={() => { Share.share({ message: `Code du kit Frelons : ${code}` }).catch(() => {}); }} />}
            </View>
            <Text style={[s.discret, { marginTop: 6 }]}>Notez-le sur papier, à part : il n'est pas dans les sauvegardes. Il servira pour un autre téléphone ou après une réinstallation.</Text>
          </>
        ) : <Text style={s.discret}>Pas encore de code : vos appareils sont ouverts.</Text>}
        <View style={{ marginTop: 10, gap: 8 }}>
          <Bouton titre={code ? 'Créer un nouveau code' : 'Créer le code du kit'} plein={!code} onPress={creer} />
          <Champ titre={code ? 'Ou remplacer par un code existant' : 'Ou entrer le code d\'un autre téléphone'} valeur={saisie} onChange={setSaisie} placeholder="ABCD-EFGH-JKLM-NPQR" genre="motDePasse" />
          {!!saisie && <Bouton titre="Enregistrer ce code" onPress={enregistrer} />}
        </View>
      </Carte>

      <Carte>
        <Titre>Appareils</Titre>
        {ligne('Toit', eToit, toit)}
        {ligne('Portatif', ePort, liaisonPortatif)}
        {!!msg && <Text style={{ color: C.encre, marginTop: 6 }}>{msg}</Text>}
      </Carte>

      <Carte>
        <Titre>Mode d'emploi</Titre>
        <Text style={s.discret}>1. Créez le code et notez-le.{'\n'}2. Allumez le toit et le portatif, connectez-les depuis l'appli dans les 10 minutes : ils reçoivent le code seuls.{'\n'}3. Sur l'écran de la voiture : Carte hors ligne → « Code du kit », tapez le même code.{'\n'}4. Autre téléphone : entrez le même code ici.{'\n'}Code perdu : branchez l'appareil en USB et tapez « cle raz » dans sa console, puis recommencez.</Text>
      </Carte>
    </ScrollView>
  );
}
