/** Guidage du drone vers le nid : vidéo du drone (kit DJI), flèche vers le prochain point, hauteur conseillée, nid estimé.
 *  L'appli ne pilote pas : le pilote suit les indications, manches en main (docs/DRONE_AUTONOME.md, étape 2). */
import { router } from 'expo-router';
import React from 'react';
import { Alert, Animated, PanResponder, Pressable, ScrollView, Text, View } from 'react-native';
import { Bouton, Carte, EnTete, s, Titre } from '@/ui/composants';
import { C, idTag, police } from '@/ui/theme';
import { useEtat } from '@/store/store';
import { arreterGuidage, commandeDrone, demarrerDji, demarrerGuidage, lireTele, photoDuNid, useGuidage } from '@/services/guidage';
import { coucherSoleil, soleilBas } from '@/calc/soleil';
import { connecterDrone, useVols } from '@/services/vols';
import { ajouterTourALEstimation, arreterTour, demarrerTour, directionDuTour, effacerVisees, enregistrerNidVise, etalonnerSurFiche, useMesuresDrone, viser } from '@/services/droneMesures';
import { VideoDji } from '../../modules/frelons-dji';

const Video = VideoDji;

/** « Glisser pour confirmer » : la commande ne part que si le curseur va au bout (pas d'appui par erreur). */
function Glisser({ titre, couleur, onConfirme, desactive }: { titre: string; couleur: string; onConfirme: () => void; desactive?: boolean }) {
  const [largeur, setLargeur] = React.useState(0);
  const [x] = React.useState(() => new Animated.Value(0));
  const BOUTON = 56;
  const max = Math.max(1, largeur - BOUTON);
  const pan = React.useMemo(() => PanResponder.create({
    onStartShouldSetPanResponder: () => !desactive,
    onMoveShouldSetPanResponder: () => !desactive,
    onPanResponderMove: (_, g) => x.setValue(Math.max(0, Math.min(max, g.dx))),
    onPanResponderRelease: (_, g) => {
      if (g.dx >= max * 0.9) onConfirme();
      Animated.spring(x, { toValue: 0, useNativeDriver: false }).start();
    },
    onPanResponderTerminate: () => Animated.spring(x, { toValue: 0, useNativeDriver: false }).start(),
  }), [desactive, max, onConfirme, x]);
  return (
    <View onLayout={(e) => setLargeur(e.nativeEvent.layout.width)}
      style={{ height: BOUTON, borderRadius: BOUTON / 2, backgroundColor: desactive ? '#ccc' : couleur, justifyContent: 'center', marginTop: 10, opacity: desactive ? 0.6 : 1 }}>
      <Text style={{ textAlign: 'center', color: '#fff', fontWeight: '800', fontSize: police.normal + 1 }}>{titre}  ➜</Text>
      <Animated.View {...pan.panHandlers}
        style={{ position: 'absolute', left: 0, width: BOUTON, height: BOUTON, borderRadius: BOUTON / 2, backgroundColor: '#fff', borderWidth: 3, borderColor: couleur, transform: [{ translateX: x }] }} />
    </View>
  );
}
const POINTS = ['N', 'NE', 'E', 'SE', 'S', 'SO', 'O', 'NO'];
const point = (deg: number) => POINTS[Math.round((((deg % 360) + 360) % 360) / 45) % 8];

export default function Guidage() {
  const G = useGuidage(), V = useVols();
  // texte simple (« id:err,id:err ») : un tableau d'objets neufs à chaque lecture ferait redessiner sans fin
  const tagsTxt = useEtat((e) => Object.values(e.tags).filter((t) => t.fusion?.ok).map((t) => `${t.id}:${Math.round(t.fusion!.errM)}`).join(','));
  const tags = React.useMemo(() => (tagsTxt ? tagsTxt.split(',').map((x) => { const [id, err] = x.split(':').map(Number); return { id, err }; }) : []), [tagsTxt]);
  const [maintenant, setMaintenant] = React.useState(0);
  React.useEffect(() => { const i = setInterval(() => setMaintenant(Date.now()), 1000); return () => clearInterval(i); }, []);
  const choisi = useEtat((e) => e.tagChoisi);
  const [tag, setTag] = React.useState<number | null>(null);
  React.useEffect(() => { demarrerDji(); }, []);
  const t = tag ?? choisi ?? tags[0]?.id ?? null;
  const tele = G.tele && maintenant - G.tele.t < 3000 ? G.tele : null;
  const p = G.proposition;

  const commander = (q: 'decoller' | 'atterrir' | 'retourDepart' | 'annuler') => {
    commandeDrone(q).then((err) => { if (err) Alert.alert('Drone', err); }).catch(() => {});
  };

  // recherche du soir : proposée d'elle-même quand le soleil est bas à l'endroit du nid estimé (frelon rentré)
  const lieuTxt = useEtat((e) => { const f = t !== null ? e.tags[t]?.fusion : null; return f?.ok ? `${f.lat.toFixed(3)},${f.lon.toFixed(3)}` : ''; });
  const [soir, setSoir] = React.useState<boolean | null>(null);
  const minute = Math.floor(maintenant / 60000);
  const soleil = React.useMemo(() => {
    if (!lieuTxt || !minute) return null;
    const [la, lo] = lieuTxt.split(',').map(Number), c = coucherSoleil(la, lo, minute * 60000);
    return { bas: soleilBas(la, lo, minute * 60000), coucher: c ? new Date(c).toLocaleTimeString('fr-FR', { hour: '2-digit', minute: '2-digit' }) : null };
  }, [lieuTxt, minute]);
  const soirChoisi = soir ?? soleil?.bas ?? false;
  const [photo, setPhoto] = React.useState(false);
  const photographier = () => { setPhoto(true); photoDuNid().then((m) => Alert.alert('Photo du nid', m)).catch(() => {}).finally(() => setPhoto(false)); };

  // mesures hors recherche : visées du nid sur la vidéo, tour sur place (services/droneMesures.ts)
  const M = useMesuresDrone();
  const [viseeOn, setViseeOn] = React.useState(false);
  const [taille, setTaille] = React.useState({ l: 0, h: 0 });
  React.useEffect(() => () => { arreterTour(); }, []);        // un tour en cours ne continue pas hors de l'écran
  const dirTour = React.useMemo(() => (M.tour.res ? directionDuTour() : null), [M.tour.res]);

  const lancer = () => {
    if (t === null) return;
    if (V.connexion !== 'connecte') connecterDrone().catch(() => {});
    const err = demarrerGuidage(t, soirChoisi);
    if (err) Alert.alert('Guidage', err);
  };

  // flèche : direction du prochain point par rapport au nez du drone (cap DJI), sinon par rapport au nord
  const rel = p && tele ? p.capCible - (Number.isFinite(tele.cap) ? tele.cap : 0) : null;
  const dh = p && tele ? p.h - tele.h : 0;
  const consigne = !p ? (G.actif ? (G.trames < 5 ? 'Décoller et monter à 30-45 m au-dessus des arbres' : 'Calcul…') : '')
    : p.fini ? `NID CONFIRMÉ à ± ${Math.round(p.etat.rayon95)} m : se placer au-dessus pour le voir`
      : p.distM < 5 && Math.abs(dh) < 3 ? 'Rester sur place (écoute)'
        : `${Math.round(p.distM)} m vers ${point(p.capCible)}${Math.abs(dh) >= 3 ? ` · ${dh > 0 ? 'monter' : 'descendre'} à ${Math.round(p.h)} m` : ''}`;

  return (
    <ScrollView style={s.ecran} contentContainerStyle={s.contenu}>
      <EnTete titre="Guidage du drone" />
      <View onLayout={(ev) => setTaille({ l: ev.nativeEvent.layout.width, h: ev.nativeEvent.layout.height })}
        style={{ height: 260, borderRadius: 12, overflow: 'hidden', backgroundColor: '#000', justifyContent: 'center' }}>
        {Video && G.dji.etat === 'connecte' ? <Video style={{ position: 'absolute', left: 0, right: 0, top: 0, bottom: 0 }} />
          : <Text style={{ color: '#fff', textAlign: 'center', padding: 16 }}>{!Video ? 'Kit DJI absent de cette version de l\'appli' : G.dji.message || 'Brancher la radiocommande (câble USB) et allumer le drone'}</Text>}
        {viseeOn && taille.l > 0 && (
          <Pressable style={{ position: 'absolute', left: 0, right: 0, top: 0, bottom: 0, borderWidth: 3, borderColor: '#7CFC00', zIndex: 5 }}
            onPress={(ev) => { const err = viser(G.tele, (2 * ev.nativeEvent.locationX) / taille.l - 1, (2 * ev.nativeEvent.locationY) / taille.h - 1); if (err) Alert.alert('Visée', err); }} />
        )}
        {G.actif && p && rel !== null && !p.fini && (
          <View style={{ position: 'absolute', top: 10, left: 10, alignItems: 'center' }}>
            <Text style={{ fontSize: 56, color: '#7CFC00', transform: [{ rotate: `${rel}deg` }], textShadowColor: '#000', textShadowRadius: 6 }}>↑</Text>
          </View>
        )}
        {tele && (
          <Text style={{ position: 'absolute', right: 8, top: 8, color: '#fff', fontWeight: '700', textShadowColor: '#000', textShadowRadius: 4 }}>
            {Math.round(tele.h)} m · {tele.batt >= 0 ? `${tele.batt} %` : '—'} · GPS {tele.sats}
          </Text>
        )}
      </View>

      {G.dji.etat === 'connecte' && tele && (
        <Carte>
          <Text style={{ color: C.encre, fontWeight: '700' }}>
            Drone {tele.vol ? `en vol · ${tele.retour ? 'retour au départ' : tele.mode}` : `au sol · GPS ${tele.sats} satellites${tele.maisonOk ? ', départ enregistré' : ''}`}
          </Text>
          {!tele.vol ? (
            <Glisser titre="Glisser pour décoller" couleur="#2e7d32" desactive={!tele.maisonOk || tele.sats < 8} onConfirme={() => commander('decoller')} />
          ) : (
            <>
              <Glisser titre="Glisser pour rentrer au départ" couleur="#1565c0" onConfirme={() => commander('retourDepart')} />
              <Glisser titre="Glisser pour atterrir ici" couleur="#c62828" onConfirme={() => commander('atterrir')} />
              {(tele.retour || /land/i.test(tele.mode)) && <View style={[s.ligne, { marginTop: 10 }]}><Bouton titre="Annuler (rester en vol stationnaire)" plein onPress={() => commander('annuler')} /></View>}
            </>
          )}
          <Text style={[s.discret, { marginTop: 8 }]}>
            Reprise en main à tout moment : manches, ou interrupteur de mode de vol. Le bouton de retour de la radiocommande marche toujours.
          </Text>
        </Carte>
      )}

      {G.actif ? (
        <Carte>
          <Text style={{ color: C.encre, fontWeight: '800', fontSize: police.normal + 4 }}>{consigne}</Text>
          <Text style={[s.discret, { marginTop: 6 }]}>
            Tag {idTag(G.tag ?? 0)} · {G.trames} trames, tag entendu {G.entendues} fois{G.dernierNiveau !== null ? ` (dernier : ${G.dernierNiveau} dBm)` : ''}
            {p ? ` · nid estimé à ± ${Math.round(p.etat.rayon95)} m` : ''}
          </Text>
          <Text style={[s.discret, { marginTop: 6 }]}>
            Indications aussi sur l'écran de la voiture. Vous gardez les manches : l'appli ne commande pas le drone. Le vol est enregistré (Menu → Essais) pour être rejoué.
          </Text>
          {!!G.message && <Text style={[s.discret, { marginTop: 6 }]}>{G.message}</Text>}
          <View style={[s.ligne, { marginTop: 10, gap: 10 }]}>
            <Bouton titre="Arrêter le guidage" onPress={arreterGuidage} />
            {!!p && G.dji.etat === 'connecte' && <Bouton titre={photo ? 'Photo…' : 'Photo du nid'} desactive={photo} onPress={photographier} />}
          </View>
        </Carte>
      ) : (
        <Carte>
          <Text style={{ color: C.encre, fontWeight: '700' }}>Tag à chercher</Text>
          {!tags.length && <Text style={[s.discret, { marginTop: 6 }]}>Aucun tag n'a encore de nid estimé : rouler ou marcher d'abord.</Text>}
          <View style={[s.ligne, { flexWrap: 'wrap', gap: 8, marginTop: 8 }]}>
            {tags.map((x) => (
              <Pressable key={x.id} onPress={() => setTag(x.id)} style={{ paddingVertical: 6, paddingHorizontal: 10, borderRadius: 8, borderWidth: 2, borderColor: x.id === t ? C.encre : '#ccc' }}>
                <Text style={{ color: C.encre, fontWeight: x.id === t ? '800' : '400' }}>{idTag(x.id)} (± {x.err} m)</Text>
              </Pressable>
            ))}
          </View>
          <Text style={[s.discret, { marginTop: 8 }]}>
            Dos de l'écran : {V.connexion === 'connecte' ? 'connecté' : 'pas connecté (il le sera au lancement)'} · Drone : {G.dji.message || G.dji.etat}
          </Text>
          <Pressable onPress={() => setSoir(!soirChoisi)} style={[s.ligne, { marginTop: 10, gap: 8 }]}>
            <View style={{ width: 22, height: 22, borderRadius: 5, borderWidth: 2, borderColor: C.encre, backgroundColor: soirChoisi ? C.encre : 'transparent' }} />
            <Text style={{ color: C.encre, flex: 1 }}>
              Recherche du soir (frelon rentré au nid){soleil?.bas ? ' — soleil bas, proposée' : ''}{soleil?.coucher ? ` · coucher du soleil à ${soleil.coucher}` : ''}
            </Text>
          </Pressable>
          <View style={[s.ligne, { marginTop: 10 }]}><Bouton titre="Lancer le guidage" plein desactive={t === null} onPress={lancer} /></View>
        </Carte>
      )}
      <Carte>
        <Titre>Mesures avec le drone</Titre>
        <Text style={{ color: C.encre, fontWeight: '700', marginTop: 4 }}>Position et hauteur du nid par la caméra</Text>
        <Text style={s.discret}>
          Toucher le nid sur la vidéo depuis deux endroits écartés (20° au moins vu du nid). {M.visees.length} visée{M.visees.length > 1 ? 's' : ''}.
          {M.nid ? ` Nid à ${M.nid.distM} m du drone, hauteur ${M.nid.hauteurM} m au-dessus du décollage, à ± ${M.nid.errM} m (visées à ${M.nid.angleDeg}° l'une de l'autre).` : M.visees.length >= 2 ? ' Visées trop parallèles : se déplacer de côté.' : ''}
        </Text>
        <View style={[s.ligne, { marginTop: 8, gap: 10, flexWrap: 'wrap' }]}>
          <Bouton titre={viseeOn ? 'Visée en cours : toucher le nid' : 'Viser le nid'} plein={viseeOn} desactive={G.dji.etat !== 'connecte'} onPress={() => setViseeOn(!viseeOn)} />
          {!!M.nid && <Bouton titre="Ranger dans le carnet" onPress={() => { const id = enregistrerNidVise(t); setViseeOn(false); if (id !== null) router.push({ pathname: '/nid/[id]', params: { id: String(id) } }); }} />}
          {M.visees.length > 0 && <Bouton titre="Effacer" onPress={effacerVisees} />}
        </View>
        <Text style={{ color: C.encre, fontWeight: '700', marginTop: 14 }}>Direction du tag par un tour sur place</Text>
        <Text style={s.discret}>
          En vol stationnaire, faire tourner lentement le drone d'un tour complet (20 à 30 s). {M.tour.n} mesure{M.tour.n > 1 ? 's' : ''}
          {M.tour.res ? ` sur ${M.tour.res.secteurs} secteurs sur 12 · effet ${M.tour.res.amplitudeDb} dB pour ${M.tour.res.residuDb} dB de dispersion · ${M.tour.res.sigmaDeg === null ? 'pas de direction nette' : dirTour !== null ? `tag vers ${dirTour}° (± ${M.tour.res.sigmaDeg}°)` : 'tour net, montage à étalonner'}` : ''}.
        </Text>
        <View style={[s.ligne, { marginTop: 8, gap: 10, flexWrap: 'wrap' }]}>
          <Bouton titre={M.tour.enCours ? 'Terminer le tour' : 'Commencer un tour'} plein={M.tour.enCours} desactive={t === null || G.dji.etat !== 'connecte'}
            onPress={() => { if (M.tour.enCours) arreterTour(); else if (t !== null) demarrerTour(t, lireTele); }} />
          {!M.tour.enCours && M.tour.res?.sigmaDeg != null && <Bouton titre="Étalonner (tag posé à l'endroit de sa fiche)" onPress={() => Alert.alert('Étalonnage', etalonnerSurFiche())} />}
          {!M.tour.enCours && dirTour !== null && <Bouton titre="Ajouter à l'estimation" onPress={() => Alert.alert('Tour sur place', ajouterTourALEstimation())} />}
        </View>
        <Text style={[s.discret, { fontSize: police.mini, marginTop: 6 }]}>Essai : on ne sait pas encore si le corps du drone masque assez l'antenne de la nacelle pour donner une direction. Les chiffres ci-dessus le diront.</Text>
      </Carte>
    </ScrollView>
  );
}
