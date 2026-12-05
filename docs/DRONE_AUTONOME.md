# Drone qui cherche seul le nid — étude

Objectif : l'appli guide le Phantom 4 Pro (radiocommande classique + téléphone Android) jusqu'au nid, à partir des
mesures de la nacelle (relayées par le dos de l'écran, 2 trames/s). Le pilote garde le drone en vue et reprend la main
à tout moment (interrupteur de mode de vol hors de « P », ou bouton de l'appli). La lance reste pilotée à la main.

## Étapes

1. **Calcul de recherche sur PC** — fait (`appli/src/calc/recherche.ts`, simulation `appli/scripts/sim_recherche.ts`).
2. Guidage assisté — fait, à essayer en vrai : l'appli lit le drone (kit DJI Mobile SDK v4 : position, hauteur, cap,
   batterie, vidéo) et montre le prochain point ; pilotage à la main. Voir « Guidage (étape 2) » plus bas.
3. Pilotage par l'appli dans le simulateur DJI Assistant 2 (hélices retirées).
4. Essais en champ dégagé : tag sur un piquet, zone de 150 m, hauteur mini au-dessus des arbres, 3 m/s.
5. Sur un vrai nid, mise en vol stationnaire au-dessus pour confirmer à la caméra.

À prévoir : clé d'application DJI (developer.dji.com, à créer par le propriétaire). DJI a arrêté le service après-vente
du Phantom 4 Pro V2.0 le 31 octobre 2026 : le module DJI sera séparé du calcul, pour pouvoir changer de drone.

## Calcul (étape 1)

Carte de probabilité du nid : positions tous les 5 m autour de l'estimation de la voiture, hauteur du nid (0 à 30 m),
niveau du tag à 1 m (inconnu). Chaque trame la met à jour, y compris « tag pas entendu ». Le frelon porteur n'est pas
toujours au nid : un silence ne prouve pas que le nid est loin, et une partie des niveaux vient d'ailleurs.

Lieux de chasse connus (rucher ou appât où le frelon a été marqué, déjà notés dans la fiche du tag) : ils expliquent une
part des trames (poids appris en vol) et le nid n'y est pas (30 m). Sans lieu connu, ces trames restent des mesures
aberrantes.

Point suivant : celui qui apprend le plus (dispersion des niveaux prévus par les hypothèses encore possibles) pour le
moins de trajet. Fin : nid dans 10 m (95 %), survolé, niveau attendu entendu au-dessus, puis une croix de 4 points
(25 m, davantage pour un nid bas) dont le centre doit être le plus fort en moyenne, sans compter les trames prises
près d'un lieu de chasse connu.

## Simulation (`appli/scripts/sim_recherche.ts`, 20 cas par situation)

Nid à ± 50 m de l'estimation de la voiture ; niveau à 1 m et exposant réels différents du modèle ; bruit 6 dB ; frelon
au nid 60 % du temps, sinon en vadrouille (rarement entendu) ou à chasser immobile devant un rucher à 120-300 m du nid ;
drone à 5 m/s, vol à 30-45 m ; 15 min de batterie pour chercher.

| Situation | Guidée : nid à < 15 m | écart médian | Quadrillage : nid à < 15 m | écart médian |
|---|---|---|---|---|
| Sans chasse au rucher (nid 2-25 m) | 15 / 20 | 6 m | 9 / 20 | 23 m |
| Chasse au rucher, rucher inconnu | 14 / 20 | 6 m | 8 / 20 | 18 m |
| Chasse au rucher, rucher connu (fiche du tag) | 15 / 20 | 9 m | 4 / 20 | 29 m |
| Nid bas (1-4 m), vol à 30 m | 12 / 20 | 12 m | 10 / 20 | 20 m |

Ce qui reste :
- **dans 1 cas sur 4 environ, la recherche se trompe de plus de 50 m** (ou n'a pas fini en 15 min), surtout quand le
  tag est faible (frelon loin du nid souvent, ou tag à faible puissance). La vérification finale évite d'annoncer un nid
  « sûr » à tort dans la plupart de ces cas : l'appli dira « pas trouvé, voici la zone ». À vérifier en vrai avant d'aller
  plus loin ;
- **nid bas** : vu de 30 m, le niveau change trop peu ; la recherche donne une zone de 15-20 m, à finir avec le
  portatif ou à la caméra. Un essai de « fin à pied automatique » a été écarté : l'estimation de la hauteur du nid n'est
  pas assez fiable pour décider seule ;
- les résultats varient d'une série à l'autre (20 cas) : les écarts de quelques cas ne sont pas significatifs.

## Appuis ajoutés (nacelle 1.2.0, écran 3.3.0)

- **Tag « dans le noir »** (bit 7 de l'octet d'état, relayé par la nacelle dans `cnt` : + 64 état connu, + 128 au nid) :
  une trame « au nid » situe le nid avec un poids fort, une trame « dehors » est ignorée. Simulation avec ce bit vrai
  85 % du temps au nid et 5 % ailleurs : rucher inconnu 15 / 20 (médiane 3 m), nid bas 17 / 20 (7 m).
  Même règle pour les relèvements de la voiture (qualité + 25 au nid, − 30 dehors) ; le portatif n'est pas concerné
  (un tag tombé, « dehors », doit rester trouvable).
- **Plusieurs frelons marqués** (`appli/src/calc/groupes.ts`) : des tags dont les estimations se recouvrent sont réunis,
  leurs mesures mises en commun (estimation commune affichée sous le nid estimé) ; le guidage part alors de l'estimation
  commune et compte aussi les trames « au nid » des autres tags du groupe. Deux estimations nettes et éloignées :
  « autre nid ». L'estimation propre à chaque tag n'est pas modifiée.
- **Terrain** (`appli/src/calc/apriori.ts`, `services/terrainOsm.ts`) : bois, arbres, haies, bâtiments et plans d'eau
  d'OpenStreetMap pèsent sur la carte de départ (arbre 1 ; terrain nu 0,5 bas / 0,3 haut ; bâtiment 1 bas / 0,25 haut ;
  eau 0,05). A priori doux, jamais d'interdit ; sans arbre cartographié dans le secteur, le terrain nu n'est pas
  pénalisé ; sans réseau, recherche comme avant. Simulation sur un terrain tiré au sort (`TERRAIN=1` : nid dans un bois
  75 %, sur un bâtiment 10 %, dans un arbre absent de la carte 15 %), mêmes 20 cas avec et sans a priori :
  nid à < 15 m dans 17 cas contre 13 avec le bit « au nid », 13 contre 11 sans. Ce terrain est inventé : gain à
  confirmer en vrai, là où la carte libre est souvent incomplète.
- **Appât** (`calc/activite.ts`, `calc/appat.ts`) : le séjour au nid est mesuré par le tag pendant chaque aller-retour
  (au lieu du réglage fixe de 55 s) ; la distance vient du temps de vol réel. Appli seulement (pas l'écran).

## Soir, température, photo (appli seulement)

- **Recherche du soir** : soleil bas (moins de 10°, `calc/soleil.ts`), le frelon marqué est rentré et ne bouge plus.
  Simulation `SOIR=1` (frelon toujours au nid), 20 cas : nid à < 15 m dans 20 cas sur 20, écart médian 3 m, en 4-5 min
  avec les réglages de jour, 2,6 min avec les réglages du soir (`RECHERCHE_SOIR` : presque pas d'absence, pas de lieu
  de chasse) — séries de cas différentes, l'écart de durée est indicatif. De jour, les mêmes situations donnent
  15 / 20. La case « Recherche du soir » du guidage est cochée d'elle-même quand le soleil est bas ; l'heure du
  coucher est rappelée (vol de nuit interdit en catégorie ouverte : à vérifier selon votre cas).
- **Température du tag** (`calc/activite.ts`, `tempsAppris`) : médianes dehors / au nid apprises sur le tag lui-même
  (4 relevés de chaque côté, écart d'au moins 5 °C, sinon rien). Un tag « dans le noir » mais à la température du
  dehors (feuillage sombre, tombée du jour, tag tombé) ne donne plus le bonus « au nid » au relèvement de la voiture.
  Affiché dans la liste des tags (« Dehors 13 °C · au nid 29 °C »). Pas encore dans la chaîne du drone : la nacelle ne
  relaie que deux bits, et on ne sait pas encore ce que lit le tag sur un frelon en vol (le thorax chauffe) — les
  premiers relevés réels diront si l'écart existe.
- **Photo du nid** (`modules/frelons-dji` `photoNid`, `services/photoDrone.ts`) : à « NID CONFIRMÉ » avec le drone à
  moins de 15 m du nid (une fois), ou au bouton « Photo du nid » : caméra vers le bas, image de la vidéo gardée sur le
  téléphone et rangée dans la fiche du nid (créée au besoin), photo pleine définition sur la carte du drone, puis la
  caméra revient où elle était. Ne touche pas au vol.

## Boîte noire et rejeu (`appli/src/calc/rejeu.ts`)

Pendant le guidage, tout ce que le calcul reçoit est écrit dans l'enregistrement de la sortie (Menu → Essais, fichier
`sortie_…txt`, lignes de source `V`) : départ, chaque trame (position du drone en mètres autour du départ, hauteur,
niveau, état du tag), chaque proposition, fin. À partager après un vol.

    npx tsx scripts/rejouer_vol.ts sortie_20261205_1630.txt 45.04213,3.88158 12

(fichier, puis position du vrai nid et sa hauteur si on les connaît.) Le rejeu refait le calcul, donne l'écart au vrai
nid et le modèle réel du terrain : exposant (avec sa plage plausible), niveau à 1 m, bruit, part des trames entendues.
L'ajustement tient compte du seuil du récepteur (loin du nid, seules les trames fortes passent). Un seul vol donne une
plage d'exposants encore large : ne changer les réglages de `calc/recherche.ts` qu'après plusieurs vols concordants.
L'a priori du terrain n'est pas enregistré (seulement le fait qu'il a été appliqué).

**Rejeu d'une sortie en voiture** (`appli/src/calc/rejeuSortie.ts`) : même principe pour les relèvements du toit.

    npx tsx scripts/rejouer_sortie.ts sortie_20270905_1630.txt [tag] [lat,lon du vrai nid]

L'estimation au fil des relèvements, le moment où elle est devenue bonne, et l'erreur réelle des relèvements par
classe (qualité, tag au nid / dehors, longue portée / format court) : de quoi régler les poids sur des mesures.

**Terrain et estimation en voiture** (`calc/apriori.ts` `affinerParTerrain`, `services/terrainEstimation.ts`) : sous
« Nid estimé », « D'après la carte : plutôt dans les arbres à 35 m au NE de ce point », avec envoi possible au
portatif. Indication seulement : l'estimation n'est pas modifiée ; rien sans arbre cartographié ni sans réseau.

**Longue portée renforcée automatique** (`calc/autoLoin.ts`, Paramètres → Automatismes) : ordre « loin » envoyé au tag
suivi quand son meilleur niveau reste sous −86 dBm 15 s (il entend encore l'ordre), « pres » après 60 s au-dessus de
−72 dBm ; un ordre par tag toutes les 5 min au plus.

**Photo du nid à pied** : bouton de l'onglet Portatif ; la photo du téléphone va dans la fiche du nid du tag suivi
(créée sur place au besoin), comme celle du drone (`services/photoNid.ts`).

**Alerte « rentré au nid »** (Sons et alertes) : tag au nid depuis 10 min, entendu depuis moins de 3 min, soleil sous
15° et pas encore couché → « bon moment pour la recherche du soir », une fois par jour et par tag. Il faut qu'un
récepteur (toit ou portatif) entende le tag à ce moment-là.

## Mesures avec le drone, hors recherche (écran de guidage, carte « Mesures avec le drone »)

- **Position et hauteur du nid par la caméra** (`appli/src/calc/visee.ts`) : « Viser le nid », puis toucher le nid sur la
  vidéo depuis deux endroits (ou plus, 6 gardés). Position du drone, cap, inclinaison de la caméra et endroit touché
  donnent une demi-droite par visée ; le nid est leur point le plus proche. Champ pris pour le Phantom 4 Pro en vidéo
  16:9 : 73,7° × 45,7°. Résultat : position, hauteur au-dessus du décollage, incertitude (écart entre visées + 1,5° de
  visée) ; « Ranger dans le carnet » crée la fiche du nid (sans tag possible : recensement d'hiver). Jamais essayé en
  vol : le champ de la caméra et le sens de l'inclinaison sont à contrôler sur un objet de position connue.
- **Direction du tag par un tour sur place** (`calc/tourDrone.ts`) : en stationnaire, un tour complet lent ; à chaque
  trame de la nacelle, l'appli note le cap du drone et le niveau du tag, puis ajuste niveau = a + b·cos(cap − φ).
  Direction donnée seulement si 10 secteurs de 30° sur 12 sont couverts et si l'effet atteint 1,5 dB. Étalonnage du
  montage une fois, tag posé à l'endroit de sa fiche (Paramètres → Drone garde le décalage). C'est un pari : on ne
  sait pas si le corps du drone masque assez l'antenne de la nacelle.

## Guidage (étape 2)

- **Appli** : Vols du drone → « Ouvrir le guidage ». Radiocommande branchée au téléphone en USB (l'appli Frelons
  remplace DJI GO 4 pendant la recherche : vidéo du drone dans l'appli). Choisir le tag, « Lancer le guidage » : flèche
  vers le prochain point (par rapport au nez du drone), distance, hauteur conseillée, nid estimé à ± X m, puis « NID
  CONFIRMÉ ». Boutons « glisser pour confirmer » : décoller (GPS ≥ 8 satellites et point de départ enregistré),
  rentrer au départ, atterrir ici, et annuler (vol stationnaire) — fonctions du drone lui-même ; l'atterrissage est
  confirmé à 0,3 m sans second geste. Module Android : `appli/modules/frelons-dji`, réglages de
  compilation : `appli/plugins/dji.js`, clé DJI : secret `DJI_APP_KEY` du dépôt Appli-frelon.
- **Écran de la voiture** (3.2.0) : en mode drone, message « ALLER 45 m au NE, monter à 45 m (nid ± 12 m) », trait
  vert vers le point suivant, cercle du nid estimé (vert quand confirmé).
- **Ligne G** (appli → dos de l'écran 1.1.0 → écran) : `G,tag,lat,lon,h,rayon,etat,nlat,nlon` toutes les 3 s ; etat 0
  recherche, 1 vérification, 2 nid confirmé.
- Calcul sur le téléphone à chaque trame de la nacelle (2 fois/s) ; position et hauteur prises au drone (DJI) quand la
  télémétrie est récente, sinon au GPS de la nacelle. Lieux de chasse connus : fiche du tag et ruchers à moins de 400 m.
