/** Chrono à l'appât par la caméra, sans tag : le téléphone posé au-dessus de l'appât reconnaît les frelons marqués d'un
 *  point de peinture (calc/marques.ts) et tient seul le chrono de chacun (calc/appat.ts). */
import { CameraView, useCameraPermissions } from 'expo-camera';
import { File } from 'expo-file-system';
import { manipulateAsync, SaveFormat } from 'expo-image-manipulator';
import { useKeepAwake } from 'expo-keep-awake';
import * as Sharing from 'expo-sharing';
import React, { useEffect, useRef, useState } from 'react';
import { Alert, Platform, Pressable, ScrollView, Text, View } from 'react-native';
import { Bouton, Carte, EnTete, Titre, s } from '@/ui/composants';
import { C, fmtDist, police } from '@/ui/theme';
import { appatActif, resume } from '@/calc/appat';
import { distM } from '@/calc/geo';
import { chercherMarques, COULEURS, couleursDe, identifier, lirePng, MARQUES, octetsDeBase64, suivre, suiviVide, TAG_MARQUE, type Couleur, type Fond, type Marque, type Suivi } from '@/calc/marques';
import { chronoLacher, chronoManuel, meilleurePosition, store, useEtat } from '@/store/store';

const TEINTE: Record<Couleur, string> = { blanc: '#ffffff', jaune: '#f5e628', bleu: '#285ae6', rose: '#f03caa' };
const effacer = (uri: string) => { try { new File(uri).delete(); } catch { /* déjà parti */ } };

export default function ChronoCamera() {
  useKeepAwake();
  const [perm, demander] = useCameraPermissions();
  const cam = useRef<CameraView>(null);
  const [actif, setActif] = useState(false);
  const [info, setInfo] = useState({ images: 0, ms: 0, vues: '' as string, erreur: '' });
  const [maintenant, setMaintenant] = useState(0);
  const suivi = useRef<Suivi>(suiviVide());
  const [pres, setPres] = useState<Suivi>(suiviVide()); // copie affichée du suivi
  // marques posées sur des frelons : au départ un point par frelon (4) ; les paires s'ajoutent au doigt
  const [enJeu, setEnJeu] = useState<Marque[]>([...COULEURS]);
  const enJeuRef = useRef(enJeu);
  useEffect(() => { enJeuRef.current = enJeu; }, [enJeu]);
  const fond = useRef<Fond | null>(null);
  const occupe = useRef(false);
  const garder = useRef(false);
  const chrono = useEtat((e) => e.chrono);

  // une image : photo → réduite à 320 de large → points de peinture → arrivées et départs → chrono
  const image = async () => {
    if (occupe.current || !cam.current) return;
    occupe.current = true;
    const t0 = Date.now();
    try {
      const ph = await cam.current.takePictureAsync({ quality: 0.4, skipProcessing: true, shutterSound: false });
      if (!ph?.uri) return;
      const petit = await manipulateAsync(ph.uri, [{ resize: { width: 320 } }], { format: SaveFormat.PNG, base64: !garder.current });
      effacer(ph.uri);
      if (garder.current) {                                   // image de réglage : partagée telle quelle, pas analysée
        garder.current = false;
        await Sharing.shareAsync(petit.uri, { mimeType: 'image/png', dialogTitle: 'Image de l\'appât' }).catch(() => {});
        return;
      }
      effacer(petit.uri);
      const im = petit.base64 ? lirePng(octetsDeBase64(petit.base64)) : null;
      if (!im) { setInfo((i) => ({ ...i, erreur: 'image illisible' })); return; }
      const r = chercherMarques(im, fond.current);
      fond.current = r.fond;
      const vues = identifier(r.taches, enJeuRef.current, im.l);
      const pos = meilleurePosition();
      for (const ev of suivre(suivi.current, t0, vues)) {
        const tag = TAG_MARQUE[ev.marque], a = appatActif(store.get().chrono, tag);
        if (ev.quoi === 'parti') { if (a) chronoManuel(tag, 'parti', null, ev.t); continue; }
        const ici = a && pos ? distM(a.lat, a.lon, pos.lat, pos.lon) < 30 : !!a;
        if (a && ici && a.etat === 2) chronoManuel(tag, 'revenu', null, ev.t);
        else if (pos) chronoLacher(tag, pos.lat, pos.lon, 'main');       // première visite ici : l'appât de cette couleur s'ouvre
        else setInfo((i) => ({ ...i, erreur: 'pas de position GPS : l\'appât ne peut pas être ouvert' }));
      }
      setPres(Object.fromEntries(MARQUES.map((m) => [m, { ...suivi.current[m] }])));
      setInfo((i) => ({ images: i.images + 1, ms: Date.now() - t0, vues: vues.join(', '), erreur: pos ? '' : i.erreur }));
    } catch (e) {
      setInfo((i) => ({ ...i, erreur: e instanceof Error ? e.message : String(e) }));
    } finally { occupe.current = false; }
  };
  const imageRef = useRef(image);
  useEffect(() => { imageRef.current = image; });
  useEffect(() => {
    if (!actif) return;
    suivi.current = suiviVide(); fond.current = null;
    const i = setInterval(() => { setMaintenant(Date.now()); imageRef.current().catch(() => {}); }, 1000);
    return () => clearInterval(i);
  }, [actif]);

  if (Platform.OS === 'web') return <View style={s.ecran}><EnTete titre="Chrono par la caméra" /><Text style={[s.discret, { padding: 16 }]}>Demande l'appli Android (appareil photo).</Text></View>;
  const duree = (ms: number) => { const sec = Math.max(0, Math.round((maintenant - ms) / 1000)); return sec < 90 ? `${sec} s` : `${Math.floor(sec / 60)} min ${String(sec % 60).padStart(2, '0')}`; };

  return (
    <ScrollView style={s.ecran} contentContainerStyle={s.contenu}>
      <EnTete titre="Chrono par la caméra" />
      {!perm?.granted ? (
        <Carte><Text style={{ color: C.encre }}>Le chrono par la caméra utilise l'appareil photo.</Text><View style={{ marginTop: 10 }}><Bouton titre="Autoriser l'appareil photo" plein onPress={() => { demander().catch(() => {}); }} /></View></Carte>
      ) : (
        <>
          <View style={{ height: 300, borderRadius: 12, overflow: 'hidden', backgroundColor: '#000' }}>
            <CameraView ref={cam} style={{ flex: 1 }} facing="back" animateShutter={false} />
          </View>
          <Carte>
            <View style={[s.ligne, { gap: 10 }]}>
              <Bouton titre={actif ? 'Arrêter' : 'Lancer le chrono'} plein onPress={() => setActif(!actif)} />
              <Bouton titre="Partager une image" desactive={!actif} onPress={() => { garder.current = true; Alert.alert('Image de réglage', 'La prochaine image (réduite, comme la voit l\'appli) s\'ouvre dans le partage.'); }} />
            </View>
            {actif && (
              <Text style={[s.discret, { marginTop: 8 }]}>
                {info.images} images · {info.ms} ms par image · vu : {info.vues || 'aucune marque'}{info.erreur ? ` · ${info.erreur}` : ''}
              </Text>
            )}
          </Carte>
          <Carte>
            <Titre>Frelons marqués</Titre>
            <View style={[s.ligne, { flexWrap: 'wrap', gap: 6, marginTop: 6 }]}>
              {MARQUES.map((m) => {
                const on = enJeu.includes(m);
                return (
                  <Pressable key={m} onPress={() => setEnJeu(on ? enJeu.filter((x) => x !== m) : [...enJeu, m])}
                    style={[s.ligne, { gap: 3, paddingVertical: 5, paddingHorizontal: 8, borderRadius: 14, borderWidth: 2, borderColor: on ? C.encre : '#ccc', opacity: on ? 1 : 0.55 }]}>
                    {couleursDe(m).map((c) => <View key={c} style={{ width: 14, height: 14, borderRadius: 7, backgroundColor: TEINTE[c], borderWidth: 1, borderColor: C.encre }} />)}
                  </Pressable>
                );
              })}
            </View>
            <Text style={[s.discret, { fontSize: police.mini, marginTop: 4 }]}>Touchez les marques posées sur vos frelons (un point, ou deux points de couleurs différentes côte à côte).</Text>
            {MARQUES.filter((m) => enJeu.includes(m) || !!appatActif(chrono, TAG_MARQUE[m])).map((c) => {
              const a = appatActif(chrono, TAG_MARQUE[c]), p = pres[c], r = a ? resume(chrono, a) : null;
              const etat = actif && p.present ? `à l'appât depuis ${duree(p.premiereMs)}` : a?.etat === 2 ? `parti depuis ${duree(a.depart)}` : a ? 'pas vu' : 'jamais vu';
              return (
                <View key={c} style={[s.ligne, { gap: 10, marginTop: 8 }]}>
                  <View style={[s.ligne, { gap: 2, width: 46 }]}>
                    {couleursDe(c).map((k) => <View key={k} style={{ width: 20, height: 20, borderRadius: 10, backgroundColor: TEINTE[k], borderWidth: 2, borderColor: C.encre }} />)}
                  </View>
                  <View style={{ flex: 1 }}>
                    <Text style={{ color: C.encre, fontWeight: '700' }}>{c.replace('+', ' + ')} · {etat}</Text>
                    {!!a && <Text style={s.discret}>{a.trajets.length} aller{a.trajets.length > 1 ? 's' : ''}-retour{a.trajets.length > 1 ? 's' : ''}{r?.rt.ok ? ` · nid à ${fmtDist(r.rt.r)} ± ${Math.round(r.rt.sig)} m` : ''}</Text>}
                  </View>
                </View>
              );
            })}
          </Carte>
          <Text style={[s.discret, { fontSize: police.mini }]}>
            Téléphone à plat à 15-20 cm au-dessus de l'appât, sur un pied, à l'ombre : une soucoupe doit remplir l'image. Un point de peinture sur le thorax, une couleur par frelon, ou deux points de couleurs différentes côte à côte pour en suivre jusqu'à dix (bleu et rose se reconnaissent le mieux ; le blanc craint les reflets, le jaune ressemble au frelon). GPS du téléphone allumé pour situer l'appât. Les résultats sont aussi dans l'onglet Chrono et sur la carte. Reconnaissance à régler sur de vraies images : « Partager une image » m'en envoie une.
          </Text>
        </>
      )}
    </ScrollView>
  );
}
