/** Écran de verrouillage (services/verrou.ts) : couvre toute l'appli tant que l'utilisateur ne s'est pas identifié. */
import React, { useEffect } from 'react';
import { Text, View } from 'react-native';
import { Bouton } from './composants';
import { C, police } from './theme';
import { deverrouiller, useVerrouille } from '../services/verrou';

export function Verrou() {
  const v = useVerrouille();
  useEffect(() => { if (v) deverrouiller().catch(() => {}); }, [v]);
  if (!v) return null;
  return (
    <View style={{ position: 'absolute', left: 0, right: 0, top: 0, bottom: 0, backgroundColor: C.fond, alignItems: 'center', justifyContent: 'center', padding: 32, gap: 16, zIndex: 1000, elevation: 1000 }}>
      <Text style={{ fontSize: 44 }}>🔒</Text>
      <Text style={{ color: C.encre, fontSize: police.normal + 6, fontWeight: '800' }}>Frelons est verrouillée</Text>
      <Text style={{ color: C.discret, textAlign: 'center' }}>Le suivi en cours continue. Identifiez-vous pour voir le carnet.</Text>
      <Bouton titre="Déverrouiller" plein onPress={() => { deverrouiller().catch(() => {}); }} />
    </View>
  );
}
