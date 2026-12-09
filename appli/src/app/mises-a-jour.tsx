/** Mises à jour des appareils (É20) : importer les paquets (.zip) puis les envoyer par Bluetooth. */
import * as DocumentPicker from 'expo-document-picker';
import { File } from 'expo-file-system';
import React, { useEffect, useRef, useState } from 'react';
import { useLocalSearchParams } from 'expo-router';
import { Alert, ScrollView, Text, View } from 'react-native';
import { Bouton, Carte, EnTete, Titre, s } from '@/ui/composants';
import { C, police } from '@/ui/theme';
import { LIBELLES, lirePaquet, type Appareil, type Paquet } from '@/dfu/paquet';
import { mettreAJour, type Etape } from '@/services/majAppareils';
import { garderPaquet, lirePaquetsGardes, telechargerPaquet } from '@/services/paquets';
import { useEtat } from '@/store/store';
import { CarteAppli } from '@/ui/CarteAppli';

const ORDRE: Appareil[] = ['portatif', 'toit', 'voie', 'nacelle', 'sol'];
const EN_LIGNE: Appareil[] = ['toit', 'portatif']; // paquets publiés avec l'appli (dernière version du dépôt)

export default function MisesAJour() {
  const e = useEtat((x) => ({ connexion: x.connexion, source: x.source, portatif: x.portatif, versionToit: x.versionToit }));
  // version installée connue (annoncée par l'appareil connecté)
  const installee = (a: Appareil): string | null => {
    const vt = e.source === 'toit' && e.connexion === 'connecte' ? e.versionToit : null;
    const vp = e.portatif.source === 'ble' && e.portatif.connexion === 'connecte' ? e.portatif.version : null;
    if (a === 'toit') return vt ? (vt.absente ? 'avant 1.1.0' : vt.fw) : null;
    if (a === 'voie') return vt && !vt.absente && vt.voies ? vt.voies.map((x) => (x ? `v${x}` : '—')).join(' · ') : null;
    if (a === 'portatif') return vp ? (vp.absente ? 'avant 1.1.0' : vp.fw) : null;
    return null;
  };
  // paquets gardés dans le téléphone (le dernier importé ou téléchargé pour chaque appareil)
  const [paquets, setPaquets] = useState<Partial<Record<Appareil, Paquet>>>(() => lirePaquetsGardes());
  const q = useLocalSearchParams<{ auto?: Appareil }>();
  const [encours, setEncours] = useState<{ app: Appareil; etape: Etape } | null>(null);
  const [fini, setFini] = useState<Partial<Record<Appareil, string>>>({});
  const annule = useRef(false);

  const importer = async () => {
    const r = await DocumentPicker.getDocumentAsync({ type: ['application/zip', 'application/octet-stream', '*/*'], multiple: true, copyToCacheDirectory: true });
    if (r.canceled) return;
    const n: Partial<Record<Appareil, Paquet>> = { ...paquets };
    const erreurs: string[] = [];
    for (const a of r.assets) {
      try { const z = await new File(a.uri).bytes(); const p = lirePaquet(z, a.name); n[p.appareil] = p; garderPaquet(z, p); }
      catch (err) { erreurs.push(`${a.name} : ${(err as Error).message}`); }
    }
    setPaquets(n);
    if (erreurs.length) Alert.alert('Import', erreurs.join('\n'));
  };

  // paquets publiés en ligne (dernière version de l'appli sur GitHub) : cherchés à l'ouverture s'il en manque, ou au bouton
  const [recherche, setRecherche] = useState('');
  const chercher = async (auto: boolean) => {
    setRecherche('Recherche des paquets en ligne…');
    let trouves = 0, erreur = false;
    for (const a of EN_LIGNE) {
      try { if (await telechargerPaquet(a)) trouves++; } catch { erreur = true; }
    }
    setPaquets(lirePaquetsGardes());
    setRecherche(trouves ? '' : auto ? '' : erreur ? 'Pas de connexion internet : réessayez plus tard.' : 'Aucun paquet publié pour le moment.');
  };
  useEffect(() => {
    if (!EN_LIGNE.some((a) => !lirePaquetsGardes()[a])) return;
    const t = setTimeout(() => { chercher(true).catch(() => setRecherche('')); }, 300);
    return () => clearTimeout(t);
  }, []);

  const lancer = async (app: Appareil) => {
    const p = paquets[app]; if (!p) return;
    annule.current = false;
    setEncours({ app, etape: { texte: 'Préparation…', fait: 0, total: 1 } });
    try {
      const n = await mettreAJour(p, (etape) => setEncours({ app, etape }), () => annule.current);
      setFini({ ...fini, [app]: `${n > 1 ? `${n} appareils mis à jour` : 'Mis à jour'} en ${p.version} : redémarrage en cours` });
    } catch (err) {
      Alert.alert(LIBELLES[app], `Mise à jour interrompue : ${(err as Error).message}\nL'appareil garde son ancienne version ; vous pouvez relancer.`);
    } finally { setEncours(null); }
  };

  // « Mettre à jour » accepté depuis la proposition à la connexion : on lance tout de suite
  const lance = useRef(false);
  useEffect(() => {
    if (lance.current || !q.auto || !paquets[q.auto]) return;
    lance.current = true;
    const t = setTimeout(() => { lancer(q.auto!).catch(() => {}); }, 500);
    return () => clearTimeout(t);
  });

  const etatConnexion = (a: Appareil) =>
    a === 'toit' ? (e.source === 'toit' && e.connexion === 'connecte' ? 'connecté' : 'sera cherché')
      : a === 'portatif' ? (e.portatif.connexion === 'connecte' && e.portatif.source === 'ble' ? 'connecté' : 'sera cherché')
        : a === 'voie' ? 'par le toit (connectez-le d\'abord)' : a === 'nacelle' ? 'allumée bouton maintenu 5 s' : 'mode mise à jour depuis son écran';

  return (
    <ScrollView style={s.ecran} contentContainerStyle={s.contenu}>
      <EnTete titre="Mises à jour" />
      <CarteAppli />
      <Titre>Appareils</Titre>
      <Text style={s.discret}>{Object.keys(paquets).length ? `${Object.keys(paquets).length} paquet(s) importé(s)` : 'Pas encore de paquet : cherchez-les en ligne, ou importez un « …_mise_a_jour_bluetooth.zip ».'}</Text>
      {ORDRE.map((a) => {
        const p = paquets[a];
        const actif = encours?.app === a;
        return (
          <Carte key={a}>
            <View style={[s.ligne, { justifyContent: 'space-between' }]}>
              <Text style={{ color: C.encre, fontWeight: '700', fontSize: police.normal + 1 }}>{LIBELLES[a]}</Text>
              <Text style={s.discret}>{p ? `paquet ${p.version}` : 'pas de paquet'}</Text>
            </View>
            {installee(a) && <Text style={{ color: p && installee(a) === p.version ? C.ok : C.encre, marginTop: 2 }}>Installé : {installee(a)}{p && installee(a) === p.version ? ' (à jour)' : ''}</Text>}
            <Text style={[s.discret, { fontSize: police.mini }]}>{etatConnexion(a)}{p?.date ? ` · paquet du ${new Date(p.date).toLocaleDateString('fr-FR')}` : ''}</Text>
            {actif ? (
              <View style={{ marginTop: 8 }}>
                <Text style={{ color: C.encre }}>{encours!.etape.texte}</Text>
                <View style={{ height: 8, borderRadius: 4, backgroundColor: C.fond, overflow: 'hidden', marginVertical: 6 }}>
                  <View style={{ width: `${(encours!.etape.fait / Math.max(1, encours!.etape.total)) * 100}%`, height: '100%', backgroundColor: C.accent }} />
                </View>
                <Bouton titre="Annuler" onPress={() => { annule.current = true; }} />
              </View>
            ) : fini[a] ? <Text style={{ color: C.ok, marginTop: 8, fontWeight: '700' }}>{fini[a]}</Text>
              : p && <View style={{ marginTop: 8 }}><Bouton titre="Mettre à jour" plein desactive={!!encours} onPress={() => lancer(a)} /></View>}
          </Carte>
        );
      })}
      {!!recherche && <Text style={s.discret}>{recherche}</Text>}
      <Bouton titre="Chercher les paquets en ligne" onPress={() => { chercher(false).catch(() => setRecherche('')); }} desactive={!!encours || recherche.startsWith('Recherche')} />
      <Bouton titre="Importer un paquet (.zip)" onPress={importer} desactive={!!encours} />
      <Carte>
        <Titre>Pas par l'appli</Titre>
        <Text style={{ color: C.encre, lineHeight: 21 }}>Tags : par le gabarit de programmation (pas de mise à jour sans fil).</Text>
        <Text style={{ color: C.encre, lineHeight: 21 }}>Écran 7" de la voiture : par câble USB depuis le PC.</Text>
      </Carte>
      <Text style={[s.discret, { fontSize: police.mini }]}>Gardez le téléphone à moins de 2 m et l'appareil allumé (sur secteur si possible). À la fin, il redémarre tout seul sur la nouvelle version ; si elle ne démarre pas, l'ancienne revient. Toit et portatif : laissez l'appli s'y reconnecter avant de les éteindre, c'est à ce moment qu'ils gardent la nouvelle version.</Text>
    </ScrollView>
  );
}
