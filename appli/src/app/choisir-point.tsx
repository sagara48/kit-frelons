/** Choisir un point sur la carte (rucher, nid, piège) : on fait glisser la carte (un doigt), on zoome (deux doigts ou
 *  + / −) jusqu'à ce que la croix du centre soit sur le bon endroit, puis « Valider ce point ». Fond IGN (plan ou
 *  photo, tuiles hors ligne si téléchargées), ruchers et nids déjà notés pour se repérer, recherche d'une adresse. */
import { useLocalSearchParams, useRouter } from 'expo-router';
import React, { useEffect, useMemo, useRef, useState } from 'react';
import { Animated, PanResponder, Pressable, Text, TextInput, View, useWindowDimensions, type GestureResponderEvent } from 'react-native';
import Svg, { Circle, Image as SvgImage, Rect, Text as T } from 'react-native-svg';
import { Bouton, EnTete, Puces, s } from '@/ui/composants';
import { C, fmtCoord, police } from '@/ui/theme';
import { meilleurePosition, useEtat } from '@/store/store';
import { KY, kxOf } from '@/calc/geo';
import { sourceTuile, tuilesDe, xVersLon, yVersLat, zoomPour } from '@/services/tuiles';
import { fondCarte, type Fond } from '@/services/fond';

type Pour = 'rucher' | 'nid' | 'piege';
const TITRE: Record<Pour, string> = { rucher: 'Placer le rucher', nid: 'Placer le nid', piege: 'Placer le piège' };

export default function ChoisirPoint() {
  const router = useRouter();
  const prm = useLocalSearchParams<{ pour?: string; lat?: string; lon?: string }>();
  const pour: Pour = prm.pour === 'nid' || prm.pour === 'piege' ? prm.pour : 'rucher';
  const { width, height } = useWindowDimensions();
  const ruchers = useEtat((x) => x.ruchers), nids = useEtat((x) => x.nids);
  const W = width, H = Math.max(320, height - 300);
  const depart = useMemo(() => {
    if (prm.lat && prm.lon) return { lat: Number(prm.lat), lon: Number(prm.lon) };
    const p = meilleurePosition();
    if (p) return { lat: p.lat, lon: p.lon };
    const r = ruchers[0] ?? nids[0];
    return r ? { lat: r.lat, lon: r.lon } : { lat: 45.043, lon: 3.885 };
  }, []); // eslint-disable-line react-hooks/exhaustive-deps -- point de départ fixé à l'ouverture
  const [centre, setCentre] = useState(depart);
  const [m, setM] = useState(2); // mètres par pixel (2 : ~800 m de large)
  const [fond, setFond] = useState<Exclude<Fond, 'aucun'>>(() => { const f = fondCarte(); return f === 'aucun' ? 'plan' : f; });
  const [q, setQ] = useState('');
  const [msg, setMsg] = useState('');
  const kx = kxOf(centre.lat);

  // geste : déplacement et pincement appliqués en direct (transformation), puis recalcul du centre et de l'échelle au lâcher
  const [anim] = useState(() => ({ tx: new Animated.Value(0), ty: new Animated.Value(0), sc: new Animated.Value(1) }));
  const { tx, ty, sc } = anim;
  const g = useRef({ x0: 0, y0: 0, d0: 0, dx: 0, dy: 0, s: 1, n: 1 });
  const etat = useRef({ centre, m, kx });
  useEffect(() => { etat.current = { centre, m, kx }; }, [centre, m, kx]);
  // les refs ne sont lues que dans les gestionnaires du geste, jamais pendant l'affichage
  // eslint-disable-next-line react-hooks/refs
  const [geste] = useState(() => {
    const lire = (ev: GestureResponderEvent) => {
      const t = ev.nativeEvent.touches;
      if (t.length >= 2) return { x: (t[0].pageX + t[1].pageX) / 2, y: (t[0].pageY + t[1].pageY) / 2, d: Math.hypot(t[1].pageX - t[0].pageX, t[1].pageY - t[0].pageY), n: 2 };
      return { x: t[0]?.pageX ?? 0, y: t[0]?.pageY ?? 0, d: 0, n: 1 };
    };
    return PanResponder.create({
      onStartShouldSetPanResponder: () => true,
      onMoveShouldSetPanResponder: () => true,
      onPanResponderTerminationRequest: () => false,
      onPanResponderGrant: (ev) => { const p = lire(ev); g.current = { x0: p.x, y0: p.y, d0: p.d, dx: 0, dy: 0, s: 1, n: p.n }; },
      onPanResponderMove: (ev) => {
        const p = lire(ev), c = g.current;
        if (p.n !== c.n) { c.x0 = p.x - c.dx; c.y0 = p.y - c.dy; c.d0 = p.d / c.s; c.n = p.n; return; }
        c.dx = p.x - c.x0; c.dy = p.y - c.y0;
        if (p.n === 2 && c.d0 > 0) c.s = Math.max(0.2, Math.min(8, p.d / c.d0));
        tx.setValue(c.dx); ty.setValue(c.dy); sc.setValue(c.s);
      },
      onPanResponderRelease: () => {
        const c = g.current, e = etat.current;
        // le centre de l'écran montre maintenant le point de l'ancienne carte situé à (−dx, −dy)/s du centre
        const nm = Math.max(0.15, Math.min(60, e.m / c.s));
        setCentre({ lat: e.centre.lat + (c.dy / c.s) * e.m / KY, lon: e.centre.lon - (c.dx / c.s) * e.m / e.kx });
        setM(nm);
        tx.setValue(0); ty.setValue(0); sc.setValue(1);
      },
      onPanResponderTerminate: () => { tx.setValue(0); ty.setValue(0); sc.setValue(1); },
    });
  });

  const X = (lon: number) => W / 2 + ((lon - centre.lon) * kx) / m;
  const Y = (lat: number) => H / 2 - ((lat - centre.lat) * KY) / m;
  // tuiles sur une zone 2 × plus grande que l'écran : le glissement ne montre pas de bord vide
  const z = zoomPour(centre.lat, m);
  const la1 = centre.lat + H * m / KY, la2 = centre.lat - H * m / KY, lo1 = centre.lon - W * m / kx, lo2 = centre.lon + W * m / kx;
  const tuiles = tuilesDe(la1, lo1, la2, lo2, z).slice(0, 120).map((tt) => {
    const x0 = X(xVersLon(tt.x, z)), x1 = X(xVersLon(tt.x + 1, z)), y0 = Y(yVersLat(tt.y, z)), y1 = Y(yVersLat(tt.y + 1, z));
    return { uri: sourceTuile(fond, z, tt.x, tt.y), x: x0, y: y0, w: x1 - x0 + 0.5, h: y1 - y0 + 0.5, k: `${fond}${z}/${tt.x}/${tt.y}` };
  });
  const echelle = [10, 20, 50, 100, 200, 500, 1000, 2000, 5000].find((v) => v / m >= 60) ?? 5000;

  const chercher = async () => {
    if (q.trim().length < 3) return;
    setMsg('Recherche…');
    try {
      const r = await fetch(`https://data.geopf.fr/geocodage/search?q=${encodeURIComponent(q.trim())}&limit=1`);
      const j = await r.json() as { features?: { geometry: { coordinates: [number, number] }; properties: { label: string } }[] };
      const f = j.features?.[0];
      if (!f) { setMsg('Adresse introuvable.'); return; }
      setCentre({ lat: f.geometry.coordinates[1], lon: f.geometry.coordinates[0] }); setM(1); setMsg(f.properties.label);
    } catch { setMsg('Service d\'adresses injoignable.'); }
  };
  const valider = () => {
    const params = { lat: centre.lat.toFixed(7), lon: centre.lon.toFixed(7) };
    // retour à l'écran d'où l'on vient (formulaire déjà rempli gardé), avec le point choisi
    if (pour === 'nid') router.dismissTo({ pathname: '/nouveau-nid', params });
    else if (pour === 'piege') router.dismissTo({ pathname: '/pieges', params });
    else router.dismissTo({ pathname: '/ruchers', params });
  };

  return (
    <View style={s.ecran}>
      <View style={{ paddingHorizontal: 16 }}><EnTete titre={TITRE[pour]} /></View>
      <View style={[s.ligne, { gap: 8, paddingHorizontal: 16, paddingBottom: 8 }]}>
        <TextInput value={q} onChangeText={setQ} onSubmitEditing={() => { chercher().catch(() => {}); }} placeholder="Aller à une adresse, un lieu-dit…" placeholderTextColor="#9AA3AC" returnKeyType="search"
          style={{ flex: 1, borderWidth: 1, borderColor: C.ligne, borderRadius: 8, paddingHorizontal: 10, paddingVertical: 8, color: C.encre, backgroundColor: C.carte }} />
        <Bouton titre="Aller" onPress={() => { chercher().catch(() => {}); }} />
      </View>
      <View style={{ width: W, height: H, overflow: 'hidden', backgroundColor: '#E6E8DF' }} {...geste.panHandlers}>
        <Animated.View style={{ width: W, height: H, transform: [{ translateX: tx }, { translateY: ty }, { scale: sc }] }}>
          <Svg width={W} height={H}>
            {tuiles.map((u) => <SvgImage key={u.k} href={{ uri: u.uri }} x={u.x} y={u.y} width={u.w} height={u.h} preserveAspectRatio="none" />)}
            {nids.map((n) => <Circle key={`n${n.id}`} cx={X(n.lon)} cy={Y(n.lat)} r={6} fill={n.etat === 'mort' ? C.ok : n.etat === 'traite' ? C.accent : C.alerte} stroke="#fff" strokeWidth={2} />)}
            {ruchers.map((r) => (
              <React.Fragment key={`r${r.id}`}>
                <Rect x={X(r.lon) - 9} y={Y(r.lat) - 9} width={18} height={18} rx={3} fill={C.encre} stroke="#fff" strokeWidth={1.5} />
                <T x={X(r.lon)} y={Y(r.lat) + 4} fontSize={10} fontWeight="700" fill="#fff" textAnchor="middle">{r.nom.slice(0, 1).toUpperCase()}</T>
              </React.Fragment>
            ))}
          </Svg>
        </Animated.View>
        {/* croix du centre (fixe) */}
        <View pointerEvents="none" style={{ position: 'absolute', left: 0, top: 0, width: W, height: H, alignItems: 'center', justifyContent: 'center' }}>
          <View style={{ position: 'absolute', width: 2, height: 44, backgroundColor: '#B6191D' }} />
          <View style={{ position: 'absolute', width: 44, height: 2, backgroundColor: '#B6191D' }} />
          <View style={{ width: 16, height: 16, borderRadius: 8, borderWidth: 2, borderColor: '#B6191D' }} />
        </View>
        <View pointerEvents="none" style={{ position: 'absolute', left: 10, bottom: 10, backgroundColor: '#ffffffcc', borderRadius: 6, paddingHorizontal: 6, paddingVertical: 3 }}>
          <View style={{ width: echelle / m, height: 3, backgroundColor: C.encre }} />
          <Text style={{ fontSize: police.mini, color: C.encre }}>{echelle >= 1000 ? `${echelle / 1000} km` : `${echelle} m`}</Text>
        </View>
        <View style={{ position: 'absolute', right: 10, top: 10, gap: 8 }}>
          {[['+', 0.5], ['−', 2]].map(([t, f]) => (
            <Pressable key={t as string} onPress={() => setM((v) => Math.max(0.15, Math.min(60, v * (f as number))))}
              style={{ width: 42, height: 42, borderRadius: 21, backgroundColor: '#fffffff0', alignItems: 'center', justifyContent: 'center', borderWidth: 1, borderColor: C.ligne }}>
              <Text style={{ fontSize: 22, color: C.encre, fontWeight: '700' }}>{t}</Text>
            </Pressable>
          ))}
          <Pressable onPress={() => { const p = meilleurePosition(); if (p) { setCentre({ lat: p.lat, lon: p.lon }); setM((v) => Math.min(v, 1)); } else setMsg('Pas de position GPS.'); }}
            style={{ width: 42, height: 42, borderRadius: 21, backgroundColor: '#fffffff0', alignItems: 'center', justifyContent: 'center', borderWidth: 1, borderColor: C.ligne }}>
            <Text style={{ fontSize: 18, color: C.encre }}>◎</Text>
          </Pressable>
        </View>
      </View>
      <View style={{ padding: 16, gap: 8 }}>
        <View style={[s.ligne, { justifyContent: 'space-between' }]}>
          <Text style={{ color: C.encre, fontWeight: '700' }}>{fmtCoord(centre.lat, centre.lon)}</Text>
          <Puces options={[['plan', 'Plan'], ['photo', 'Photo']]} valeur={fond} onChange={setFond} />
        </View>
        {!!msg && <Text style={s.discret}>{msg}</Text>}
        <Bouton titre="Valider ce point" plein onPress={valider} />
        <Text style={[s.discret, { fontSize: police.mini }]}>Faites glisser la carte, zoomez à deux doigts ou avec + / −, jusqu'à mettre la croix rouge sur l'endroit exact.</Text>
      </View>
    </View>
  );
}
