/** Écran Portatif (É7) : recherche à pied avec le récepteur portatif. */
import { useModeExpert } from '@/services/expert';
import { useKeepAwake } from 'expo-keep-awake';
import React from 'react';
import { Alert, Pressable, ScrollView, Text, View, useWindowDimensions } from 'react-native';
import Svg, { Circle, G, Line, Path, Polyline, Text as T } from 'react-native-svg';
import { Bouton, Carte, Titre, Vide, s, useMaintenant } from '@/ui/composants';
import { C, fmtAge, fmtDist, idTag, police } from '@/ui/theme';
import { agePortatif, maintenant, store, useEtat } from '@/store/store';
import { texteActivite } from '@/calc/activite';
import { effacerCible, envoyerCible } from '@/services/cible';
import { useEtalonnages } from '@/services/etalonnage';
import { capDeg, distM, niveauPct, pointCardinal } from '@/calc/geo';
import { VOIES_RF, cmdPortatif, type ModeLna } from '@/proto/portatif';
import { connecterPortatif, deconnecterPortatif, envoyerPortatif, simulerPortatif } from '@/sources/portatif';
import { suivreAuSon } from '@/services/sons';
import { MicroVoix } from '@/ui/MicroVoix';
import { retourVoiture, useVoiture } from '@/services/voiture';
import { demanderOrdre, texteOrdre, useOrdres } from '@/services/ordres';
import { photographierNidAPied } from '@/services/photoNid';
import { useFocusEffect, useRouter } from 'expo-router';
import { distanceRssi, texteDistance } from '@/calc/distance';
import { modeleDistance, useParametres } from '@/services/parametres';

const envoyer = (cmd: string) => envoyerPortatif(cmd).catch((e) => Alert.alert('Portatif', (e as Error).message));

export default function Portatif() {
  const voiture = useVoiture();
  const ordres = useOrdres();
  const P = useParametres();
  const router = useRouter();
  useKeepAwake();
  const p = useEtat((e) => e.portatif);
  const tags = useEtat((e) => e.tags);
  const activites = useEtat((e) => e.activites);
  const pas = useEtat((e) => e.pas);
  const etals = useEtalonnages();
  const [lna, setLna] = React.useState<ModeLna>('auto');
  const [gps, setGps] = React.useState<'int' | 'ext'>('int');
  const [son, setSon] = React.useState(true);
  const expert = useModeExpert();
  const connecte = p.connexion === 'connecte';
  // bips qui suivent le signal, seulement quand l'écran est affiché
  useFocusEffect(React.useCallback(() => suivreAuSon(), []));

  if (!connecte || !p.st) {
    return (
      <ScrollView style={s.ecran} contentContainerStyle={s.contenu}>
        <Bandeau />
        <Carte>
          <Vide titre="Portatif non connecté" texte="Allumez le récepteur portatif « RX-Frelons » et gardez-le près du téléphone. Il se signale quelques secondes toutes les 8 s : la recherche peut prendre un moment." />
          <View style={{ gap: 10 }}>
            <Bouton titre={p.connexion === 'recherche' ? 'Recherche…' : 'Connecter le portatif'} plein desactive={p.connexion === 'recherche'} onPress={() => connecterPortatif()} />
            <Bouton titre="Essayer avec le portatif simulé" onPress={simulerPortatif} />
          </View>
          {!!p.message && <Text style={[s.discret, { marginTop: 10, textAlign: 'center' }]}>{p.message}</Text>}
        </Carte>
      </ScrollView>
    );
  }

  const st = p.st;
  const ageReel = agePortatif(store.get());
  const entendu = st.tag >= 0 && ageReel < 10;
  const pct = entendu ? niveauPct(st.rssi) : null;
  const dist = entendu ? distanceRssi(st.rssi, { ...modeleDistance('portatif', P), ...(etals[st.tag] ? { ref1m: etals[st.tag].p1m } : {}) }) : null;
  const td = dist ? texteDistance(dist) : null;
  const sens = !entendu ? 'Pas de signal' : st.trend > 0.4 ? 'Ça se rapproche' : st.trend < -0.4 ? 'Ça s\'éloigne' : 'Stable';
  const couleurSens = st.trend > 0.4 ? C.ok : st.trend < -0.4 ? C.alerte : C.discret;
  const autres = Object.values(p.autres).filter((t) => t.id !== st.tag).sort((a, b) => a.id - b.id);
  const ids = [...new Set([...(st.tag >= 0 ? [st.tag] : []), ...autres.map((t) => t.id), ...Object.keys(tags).map(Number)])].sort((a, b) => a - b);

  // nid connu pour ce tag (toutes sources réunies) : distance et direction depuis la personne
  const f = st.tag >= 0 ? tags[st.tag]?.fusion : null;
  const versNid = f?.ok && st.fix ? { d: distM(st.lat, st.lon, f.lat, f.lon), cap: capDeg(st.lat, st.lon, f.lat, f.lon), err: f.errM } : null;
  const sw = p.sw;
  const tour = p.tour ?? null;

  return (
    <ScrollView style={s.ecran} contentContainerStyle={s.contenu}>
      <Bandeau />
      <MicroVoix />

      <ScrollView horizontal showsHorizontalScrollIndicator={false} contentContainerStyle={{ gap: 8 }}>
        <Text style={[s.discret, { alignSelf: 'center' }]}>TAG</Text>
        {ids.map((id) => (
          <Pressable key={id} onPress={() => { envoyer(cmdPortatif.tag(id)); store.choisirTag(id); }} style={[s.puce, id === st.tag && s.puceActive]}>
            <Text style={[s.puceTxt, id === st.tag && { fontWeight: '700' }]}>{idTag(id)}</Text>
          </Pressable>
        ))}
      </ScrollView>

      <Carte style={{ alignItems: 'center' }}>
        <Text style={s.discret}>{st.tag >= 0 ? `TAG ${idTag(st.tag)} · ${entendu ? `reçu il y a ${ageReel.toFixed(1).replace('.', ',')} s` : 'pas reçu'}` : 'Aucun tag choisi'}</Text>
        <View style={[s.ligne, { alignItems: 'flex-end', marginTop: 4 }]}>
          <Text style={{ fontSize: 72, fontWeight: '800', color: entendu ? C.encre : C.discret, fontVariant: ['tabular-nums'], lineHeight: 80 }}>{pct ?? '—'}</Text>
          {pct !== null && <Text style={{ fontSize: 26, fontWeight: '700', color: C.discret, marginBottom: 10, marginLeft: 4 }}>%</Text>}
        </View>
        {td && (
          <Pressable onPress={() => router.push('/distance-etalonnage')} style={{ alignItems: 'center', marginBottom: 4 }}>
            <Text style={{ fontSize: 30, fontWeight: '800', color: C.encre }}>{td.court}</Text>
            <Text style={[s.discret, { fontSize: police.mini }]}>entre {td.fourchette} · d'après le signal</Text>
          </Pressable>
        )}
        <Text style={{ fontSize: police.normal + 2, fontWeight: '700', color: couleurSens }}>
          {st.trend > 0.4 ? '▲ ' : st.trend < -0.4 ? '▼ ' : ''}{sens}
        </Text>
        {st.tag >= 0 && !!texteActivite(activites[st.tag], maintenant()) && (
          <Text style={{ marginTop: 4, color: activites[st.tag].nid ? C.encre : C.ok, fontWeight: '700' }}>{texteActivite(activites[st.tag], maintenant())}</Text>
        )}
        <Historique valeurs={p.historique} />
      </Carte>

      {versNid && (
        <Carte style={{ borderColor: C.accent, borderWidth: 2 }}>
          <Titre>Vers le nid estimé · ± {Math.round(versNid.err)} m</Titre>
          <View style={[s.ligne, { gap: 14 }]}>
            <FlecheRelative cap={versNid.cap} hdg={st.hdg} />
            <View style={{ flex: 1, gap: 4 }}>
              <Text style={{ fontSize: 28, fontWeight: '800', color: C.encre }}>{fmtDist(versNid.d)}</Text>
              <Text style={{ color: C.encre, fontSize: police.normal }}>{Math.round(versNid.cap)}° {pointCardinal(versNid.cap)}</Text>
              <Text style={s.discret}>{consigne(versNid.cap - st.hdg)}</Text>
            </View>
          </View>
          {f?.ok && <View style={{ marginTop: 10 }}><Bouton titre="Flèche sur l'écran du portatif" onPress={() => envoyerCible(f.lat, f.lon, `Nid tag ${idTag(st.tag)}`)} /></View>}
        </Carte>
      )}

      {!!p.est && p.est.tag === st.tag && (
        <Carte>
          <Titre>Nid estimé en marchant</Titre>
          {p.est.ok ? (
            <Text style={{ color: C.encre, fontWeight: '700' }}>
              {st.fix ? `À ${fmtDist(distM(st.lat, st.lon, p.est.lat, p.est.lon))}, ` : ''}à ± {Math.round(p.est.err)} m près
            </Text>
          ) : (
            <Text style={{ color: C.encre }}>Continuez à marcher autour : {Math.round(p.est.marche)} m parcourus, ± {Math.round(p.est.err)} m pour l'instant.</Text>
          )}
          <Text style={[s.discret, { marginTop: 4 }]}>
            Le portatif combine le signal, la boussole et le GPS à chaque pas. Marchez en ligne droite sur quelques dizaines de mètres, puis dans une autre direction : l'estimation s'affine.{etals[st.tag] ? '' : ' Un tag étalonné donne une estimation plus juste.'}
          </Text>
          <View style={[s.ligne, { gap: 10, marginTop: 10, flexWrap: 'wrap' }]}>
            {!!p.est.ok && <Bouton titre="Plan de vol" onPress={() => router.push({ pathname: '/plan-vol', params: { lat: String(p.est!.lat), lon: String(p.est!.lon), err: String(Math.round(p.est!.err)), titre: `Tag ${idTag(st.tag)} (marche)` } })} />}
            {!!p.est.ok && <Bouton titre="Flèche" onPress={() => envoyerCible(p.est!.lat, p.est!.lon, `Nid tag ${idTag(st.tag)}`)} />}
            <Pressable onPress={() => envoyer(cmdPortatif.estRaz())} style={{ alignSelf: 'center' }}><Text style={[s.discret, { textDecorationLine: 'underline' }]}>Recommencer</Text></Pressable>
          </View>
        </Carte>
      )}

      <Carte>
        <Titre>À pied</Titre>
        <View style={[s.ligne, { gap: 10, flexWrap: 'wrap' }]}>
          <Bouton titre={st.poche ? 'Sortir du mode poche' : 'Mode poche'} plein={!st.poche} onPress={() => envoyer(cmdPortatif.poche(!st.poche))} />
          {st.tag >= 0 && (pas[st.tag]?.length ?? 0) > 1 && <Bouton titre="Carte du signal" onPress={() => { store.choisirTag(st.tag); router.navigate('/carte'); }} />}
          {st.tag >= 0 && p.source === 'ble' && (
            (ordres.rechJusqua[st.tag] ?? 0) > maintenant()
              ? <Bouton titre="Arrêter le mode recherche" onPress={() => demanderOrdre(st.tag, 'fin')} />
              : <Bouton titre="Tag : mode recherche" onPress={() => demanderOrdre(st.tag, 'rech')} />
          )}
          {st.tag >= 0 && st.fix && (
            <Bouton titre="Photo du nid" onPress={() => {
              // au pied du nid, portatif en main : photo du téléphone rangée dans la fiche du nid de ce tag (créée ici au besoin)
              photographierNidAPied(st.tag, { lat: st.lat, lon: st.lon, errM: 10 })
                .then((r) => { if (typeof r === 'string') Alert.alert('Photo du nid', r); else if (r) Alert.alert('Photo du nid', `${r.texte[0].toUpperCase()}${r.texte.slice(1)}.`, [{ text: 'OK' }, { text: 'Ouvrir la fiche', onPress: () => router.push({ pathname: '/nid/[id]', params: { id: String(r.nidId) } }) }]); })
                .catch(() => {});
            }} />
          )}
          {voiture && <Bouton titre={`Retour à la voiture (${fmtDist(distM(st.lat, st.lon, voiture.lat, voiture.lon))})`} onPress={() => { retourVoiture().catch(() => {}); }} />}
        </View>
        {st.tag >= 0 && !!texteOrdre(st.tag, maintenant()) && <Text style={{ color: C.encre, fontWeight: '700', marginTop: 8 }}>{texteOrdre(st.tag, maintenant())}</Text>}
        <Text style={[s.discret, { marginTop: 8 }]}>
          {st.poche ? "Écran du portatif éteint : il vibre de plus en plus vite quand vous approchez. Une touche du portatif rallume l'écran."
            : "Mode poche : écran éteint, le portatif vibre plus vite à mesure que vous approchez. Les mains restent libres."}
        </Text>
        {!!p.pasRecus && <Text style={[s.discret, { marginTop: 4 }]}>{p.pasRecus} point{p.pasRecus > 1 ? 's' : ''} relevé{p.pasRecus > 1 ? 's' : ''} par le portatif sans le téléphone, ajouté{p.pasRecus > 1 ? 's' : ''} à la carte.</Text>}
        <Text style={[s.discret, { marginTop: 4, fontSize: police.mini }]}>Sans téléphone, le portatif garde lui-même ses points (2 000 au plus) et les envoie à la prochaine connexion.</Text>
        {st.tag >= 0 && (pas[st.tag]?.length ?? 0) > 0 && (
          <View style={[s.ligne, { justifyContent: 'space-between', marginTop: 8 }]}>
            <Text style={[s.discret, { flex: 1 }]}>Carte du signal : {pas[st.tag].length} point{pas[st.tag].length > 1 ? 's' : ''} enregistré{pas[st.tag].length > 1 ? 's' : ''} pour le tag {idTag(st.tag)}</Text>
            <Pressable onPress={() => store.effacerPas(st.tag)}><Text style={[s.discret, { textDecorationLine: 'underline' }]}>Effacer</Text></Pressable>
          </View>
        )}
      </Carte>

      {!!p.cible && (
        <Carte>
          <View style={[s.ligne, { justifyContent: 'space-between' }]}>
            <Text style={{ color: C.encre, flex: 1 }}>Le portatif montre la flèche vers « {p.cible} ».</Text>
            <Pressable onPress={() => effacerCible()} style={{ paddingHorizontal: 10, paddingVertical: 6, borderRadius: 8, borderWidth: 1, borderColor: C.encre }}>
              <Text style={{ color: C.encre, fontWeight: '700', fontSize: police.mini }}>Effacer</Text>
            </Pressable>
          </View>
        </Carte>
      )}

      <Carte>
        <View style={[s.ligne, { justifyContent: 'space-between' }]}>
          <Titre>Relèvement à pied</Titre>
          <Text style={[s.discret, { marginBottom: 8 }]}>{sw?.nfix ?? 0} point{(sw?.nfix ?? 0) > 1 ? 's' : ''}</Text>
        </View>
        <Text style={[s.discret, { lineHeight: 19 }]}>
          Tournez lentement sur vous-même (20 à 30 s), antenne à l'horizontale : la direction est versée seule dans l'estimation du nid. Recommencez 30 à 50 m plus loin, sur le côté : deux tours se croisent sur le nid.
        </Text>
        {sw?.act ? (
          <View style={{ marginTop: 12 }}>
            <Text style={{ color: C.encre, fontWeight: '700' }}>Tour en cours… {sw.pct} %</Text>
            <View style={{ height: 8, borderRadius: 4, backgroundColor: C.fond, overflow: 'hidden', marginTop: 6 }}>
              <View style={{ width: `${Math.min(100, Math.round(sw.pct / 0.94))}%`, height: '100%', backgroundColor: C.accent }} />
            </View>
          </View>
        ) : sw?.ok ? (
          <View style={{ marginTop: 12, gap: 4 }}>
            <Text style={{ fontSize: police.normal + 2, color: C.encre }}>
              Meilleure direction <Text style={{ fontWeight: '800' }}>{Math.round(sw.brg)}° {pointCardinal(sw.brg)}</Text>
            </Text>
            {tour && Math.abs(tour.brg - sw.brg) < 3 && (
              <Text style={[s.discret, { color: tour.sig === null ? C.alerte : C.discret }]}>
                {tour.sig === null
                  ? `Contraste ${Math.round(tour.ctr)} dB : direction peu nette (trop près, ou reflets). Reculez de 20 m ou changez de place.`
                  : `Contraste ${Math.round(tour.ctr)} dB → ± ${tour.sig}°, ajouté seul à l'estimation du nid. Prochain tour : 30 à 50 m vers le ${pointCardinal((tour.brg + 90) % 360)} ou le ${pointCardinal((tour.brg + 270) % 360)}.`}
              </Text>
            )}
          </View>
        ) : null}
        <View style={[s.ligne, { gap: 10, marginTop: 12 }]}>
          <Bouton titre={sw?.ok ? 'Nouveau tour' : 'Faire un tour'} onPress={() => envoyer(cmdPortatif.sweep())} />
          <Bouton titre="Ajouter le point" plein desactive={!sw?.ok || !st.fix} onPress={() => envoyer(cmdPortatif.fix())} />
        </View>
        {(sw?.nfix ?? 0) > 0 && (
          <Pressable onPress={() => Alert.alert('Effacer les relevés', 'Effacer tous les points du portatif ?', [
            { text: 'Annuler', style: 'cancel' }, { text: 'Effacer', style: 'destructive', onPress: () => envoyer(cmdPortatif.clr()) },
          ])} style={{ marginTop: 10, alignSelf: 'center' }}>
            <Text style={[s.discret, { textDecorationLine: 'underline' }]}>Effacer les points</Text>
          </Pressable>
        )}
        {!st.fix && <Text style={[s.discret, { marginTop: 8, color: C.alerte }]}>Pas de position GPS : les points ne peuvent pas être ajoutés.</Text>}
        {st.tag >= 0 && tags[st.tag]?.portatif[0] && (
          <Text style={[s.discret, { marginTop: 10 }]}>Nid calculé par le portatif ± {Math.round(tags[st.tag].portatif[0].errM)} m, ajouté à la carte.</Text>
        )}
      </Carte>

      <Carte>
        {expert && (
          <>
        <Titre>Ampli de réception</Titre>
        <Choix options={[['auto', 'Auto'], ['on', 'Marche'], ['off', 'Arrêt'], ['att', 'Atténué']]} valeur={lna}
          onChange={(v) => { setLna(v as ModeLna); envoyer(cmdPortatif.lna(v as ModeLna)); }} />
        <Text style={[s.discret, { marginTop: 6, fontSize: police.mini }]}>« Atténué » quand on est tout près du nid et que le signal sature.</Text>
        <View style={{ height: 14 }} />
        <Titre>Antenne GPS</Titre>
        <Choix options={[['int', 'Interne'], ['ext', 'Externe']]} valeur={gps} onChange={(v) => { setGps(v as 'int' | 'ext'); envoyer(cmdPortatif.gps(v as 'int' | 'ext')); }} />
          </>
        )}
        <View style={[s.ligne, { gap: 10, marginTop: expert ? 14 : 0 }]}>
          <Bouton titre={son ? 'Son : activé' : 'Son : coupé'} onPress={() => { setSon(!son); envoyer(cmdPortatif.son(!son)); }} />
          <Bouton titre="Déconnecter" onPress={deconnecterPortatif} />
        </View>
      </Carte>
    </ScrollView>
  );
}

function consigne(ecart: number) {
  const e = ((ecart % 360) + 540) % 360 - 180; // −180..180
  if (Math.abs(e) <= 15) return 'Droit devant';
  if (Math.abs(e) >= 165) return 'Derrière vous : faites demi-tour';
  return `Tournez de ${Math.round(Math.abs(e))}° vers la ${e > 0 ? 'droite' : 'gauche'}`;
}

function Bandeau() {
  const p = useEtat((e) => e.portatif);
  const expert = useModeExpert();
  const now = useMaintenant();
  const st = p.st;
  const ok = p.connexion === 'connecte';
  const age = ok && p.recuMs ? (now - p.recuMs) / 1000 : 0;
  return (
    <View style={s.bandeau}>
      <View style={s.ligne}>
        <View style={[s.pastille, { backgroundColor: ok ? (age > 5 ? C.accent : C.ok) : p.connexion === 'recherche' ? C.accent : C.alerte }]} />
        <Text style={s.bandeauTitre}>{ok ? (p.source === 'simulation' ? 'Portatif simulé' : 'Portatif connecté') : p.connexion === 'recherche' ? 'Recherche du portatif…' : 'Portatif non connecté'}</Text>
      </View>
      {st && ok && (
        <View style={[s.ligne, { marginTop: 6, flexWrap: 'wrap', gap: 14 }]}>
          <Info k="Batterie" v={`${st.bat} %`} />
          <Info k="GPS" v={st.fix ? `${st.sats} sat.` : 'pas de position'} />
          {expert && <Info k="Cap" v={`${Math.round(st.hdg)}°`} />}
          {expert && <Info k="Réception" v={VOIES_RF[st.lna] ?? '—'} />}
          {age > 5 && <Info k="Dernière donnée" v={`il y a ${fmtAge(age)}`} />}
        </View>
      )}
    </View>
  );
}

function Info({ k, v }: { k: string; v: string }) {
  return <Text style={s.info}><Text style={{ color: '#A9B4BF' }}>{k} </Text>{v}</Text>;
}

function Choix({ options, valeur, onChange }: { options: [string, string][]; valeur: string; onChange: (v: string) => void }) {
  return (
    <View style={[s.ligne, { gap: 8, flexWrap: 'wrap' }]}>
      {options.map(([v, txt]) => (
        <Pressable key={v} onPress={() => onChange(v)} style={[s.puce, v === valeur && s.puceActive]}>
          <Text style={[s.puceTxt, { fontSize: police.petit }, v === valeur && { fontWeight: '700' }]}>{txt}</Text>
        </Pressable>
      ))}
    </View>
  );
}

/** Courbe du niveau sur les 2 dernières minutes. */
function Historique({ valeurs }: { valeurs: number[] }) {
  const { width } = useWindowDimensions();
  const W = width - 64, H = 56;
  const pts: string[] = [];
  valeurs.forEach((v, i) => {
    const pc = niveauPct(v);
    if (pc === null || Number.isNaN(v)) return;
    pts.push(`${(W * (i + 120 - valeurs.length)) / 119},${H - 4 - ((H - 8) * pc) / 100}`);
  });
  return (
    <View style={{ marginTop: 10 }}>
      <Svg width={W} height={H}>
        <Line x1={0} y1={H - 4} x2={W} y2={H - 4} stroke={C.ligne} />
        <Line x1={0} y1={H / 2} x2={W} y2={H / 2} stroke={C.ligne} strokeDasharray="3 4" />
        {pts.length > 1 && <Polyline points={pts.join(' ')} fill="none" stroke={C.accent} strokeWidth={2.5} strokeLinejoin="round" />}
      </Svg>
      <Text style={[s.discret, { fontSize: police.mini, textAlign: 'right' }]}>2 dernières minutes</Text>
    </View>
  );
}

/** Flèche vers le nid par rapport à la direction où pointe l'antenne (haut = devant soi). */
function FlecheRelative({ cap, hdg }: { cap: number; hdg: number }) {
  const t = 92, c = t / 2, rel = cap - hdg;
  return (
    <Svg width={t} height={t}>
      <Circle cx={c} cy={c} r={c - 3} fill={C.fond} stroke={C.ligne} strokeWidth={2} />
      <T x={c} y={14} fontSize={10} fill={C.discret} textAnchor="middle">devant</T>
      <G transform={`rotate(${rel} ${c} ${c})`}>
        <Path d={`M${c},${c - 32} L${c + 13},${c + 6} L${c},${c} L${c - 13},${c + 6} Z`} fill={C.accent} />
        <Line x1={c} y1={c} x2={c} y2={c + 26} stroke={C.accent} strokeWidth={5} strokeLinecap="round" />
      </G>
    </Svg>
  );
}
