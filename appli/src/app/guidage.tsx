/** Guidage du drone vers le nid : vidéo du drone (kit DJI), flèche vers le prochain point, hauteur conseillée, nid estimé.
 *  L'appli ne pilote pas : le pilote suit les indications, manches en main (docs/DRONE_AUTONOME.md, étape 2). */
import React from 'react';
import { Alert, Pressable, ScrollView, Text, View } from 'react-native';
import { Bouton, Carte, EnTete, s } from '@/ui/composants';
import { C, idTag, police } from '@/ui/theme';
import { useEtat } from '@/store/store';
import { arreterGuidage, demarrerDji, demarrerGuidage, useGuidage } from '@/services/guidage';
import { connecterDrone, useVols } from '@/services/vols';
import { VideoDji } from '../../modules/frelons-dji';

const Video = VideoDji;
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

  const lancer = () => {
    if (t === null) return;
    if (V.connexion !== 'connecte') connecterDrone().catch(() => {});
    const err = demarrerGuidage(t);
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
      <View style={{ height: 260, borderRadius: 12, overflow: 'hidden', backgroundColor: '#000', justifyContent: 'center' }}>
        {Video && G.dji.etat === 'connecte' ? <Video style={{ position: 'absolute', left: 0, right: 0, top: 0, bottom: 0 }} />
          : <Text style={{ color: '#fff', textAlign: 'center', padding: 16 }}>{!Video ? 'Kit DJI absent de cette version de l\'appli' : G.dji.message || 'Brancher la radiocommande (câble USB) et allumer le drone'}</Text>}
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

      {G.actif ? (
        <Carte>
          <Text style={{ color: C.encre, fontWeight: '800', fontSize: police.normal + 4 }}>{consigne}</Text>
          <Text style={[s.discret, { marginTop: 6 }]}>
            Tag {idTag(G.tag ?? 0)} · {G.trames} trames, tag entendu {G.entendues} fois{G.dernierNiveau !== null ? ` (dernier : ${G.dernierNiveau} dBm)` : ''}
            {p ? ` · nid estimé à ± ${Math.round(p.etat.rayon95)} m` : ''}
          </Text>
          <Text style={[s.discret, { marginTop: 6 }]}>
            Indications aussi sur l'écran de la voiture. Vous gardez les manches : l'appli ne commande pas le drone.
          </Text>
          <View style={[s.ligne, { marginTop: 10 }]}><Bouton titre="Arrêter le guidage" onPress={arreterGuidage} /></View>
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
          <View style={[s.ligne, { marginTop: 10 }]}><Bouton titre="Lancer le guidage" plein desactive={t === null} onPress={lancer} /></View>
        </Carte>
      )}
    </ScrollView>
  );
}
