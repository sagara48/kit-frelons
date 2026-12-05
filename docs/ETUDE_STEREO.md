# Étude : station stéréo — direction et distance du nid par deux caméras

Question (5 décembre 2026) : un système de caméras peut-il détecter les frelons et en déduire une direction et une
distance ? Cette étude pousse l'idée des deux caméras en stéréo aussi loin que possible sur le papier.

Réponse courte : oui pour la direction, et surtout oui pour la **distance**, mais pas comme on l'imagine. Aucune caméra
ne voit le nid à 400 m. La station suit en 3D chaque frelon sur les 30 à 100 premiers mètres après l'appât : elle en
tire la ligne de vol et la **vitesse réelle** du frelon. C'est cette vitesse qui manque aujourd'hui pour transformer le
temps d'aller-retour en distance. D'après la simulation, la zone à fouiller est divisée par 5 à 15.

**Rien ici n'a été essayé sur du matériel.** Les chiffres viennent de la géométrie, de mesures publiées et d'une
simulation (`appli/scripts/sim_stereo.ts`) dont les hypothèses sur le comportement du frelon sont listées au § 9.

Suite : `docs/ETUDE_STATION_RUCHER.md` (mât de rucher : appât dans l'axe, quatre caméras synchronisées, plateau
tournant, récepteur de tags).

## 1. Pourquoi deux caméras et pas une

| | Une caméra à l'appât | Deux caméras en stéréo |
|---|---|---|
| Direction du départ | oui | oui, sur n'importe quel morceau du vol |
| Vitesse en mètres par seconde | non | **oui** |
| Taille réelle de l'insecte (frelon, abeille, oiseau lointain) | non | oui |
| Hauteur et pente du vol | non | oui |

Une seule caméra ne connaît pas la distance de ce qu'elle voit : un frelon à 10 m et un oiseau à 100 m font la même
tache, et un déplacement dans l'image ne se convertit pas en mètres. Avec deux caméras écartées de 0,9 m, le décalage
entre les deux images donne la distance de chaque point, donc la position, la vitesse et la taille.

Pourquoi la vitesse compte autant :

- le radar harmonique des chercheurs de Turin a mesuré 4,06 ± 1,34 m/s pour les frelons qui rentrent au nid et
  6,66 ± 2,31 m/s pour ceux qui partent en chasse : d'un frelon à l'autre, la vitesse varie d'un tiers ;
- la méthode à la main publiée par l'université de Vigo encadre la distance entre une vitesse basse de 1,8 m/s et une
  haute de 5,4 m/s : un rapport de 1 à 3 ;
- l'appli suppose 3,4 m/s et 55 s au nid (`calc/estim.ts`), avec ± 20 % affichés. Cette valeur est plus basse que
  celles du radar : un frelon chargé d'un tag vole sans doute moins vite. Raison de plus pour la mesurer.

## 2. Ce qui existe déjà

- **Suivi 3D de frelons par stéréovision** : fait en recherche (Poidatz et al., 2023), mais à 50 cm d'une planche
  d'envol, pour étudier la chasse devant la ruche. Les frelons y sont distingués des abeilles par la vitesse et la
  taille. Personne, à ma connaissance, ne s'en sert pour trouver les nids.
- **Hivora Sense** (région d'Aix-la-Chapelle, phase pilote 2026) : un module caméra à monter soi-même sur un pot à
  mèche, 30 à 40 € de pièces, qui note le cap de départ et le temps de retour d'un frelon marqué. Une seule caméra.
- **Safe To Bee** (Rennes, prototype) : piège sélectif dont la caméra suit la trajectoire des frelons relâchés ;
  plusieurs points d'observation servent à trianguler.
- **Radar harmonique** (Turin) : suit le frelon 98 ± 65 m en moyenne, contre 32 ± 16 m pour un observateur aux
  jumelles. Matériel de laboratoire.

La station stéréo viserait donc une longueur de suivi comparable à celle du radar (une centaine de mètres en moyenne ;
le radar lui-même porte jusqu'à 500 m en terrain plat) avec du matériel à 300-400 €, et ajouterait ce qu'aucun des
systèmes à caméra ci-dessus ne donne : la vitesse.

## 3. Principe

```
   nid (200 à 800 m)
        ^
        |      le frelon monte et s'éloigne sur fond de ciel
        |    .
        |   .          champ des caméras (18° avec le 16 mm)
        |  .
     [ appât ]         1 m du sol ; caméra du téléphone au-dessus (qui est qui : point de peinture, ou tag)
        |
        |  8 m
        |
   [G]=====[D]         barre de 1 m au ras du sol, levée de 8°, pointée vers le nid
     Raspberry Pi 5
```

1. **Premier jet, grand angle (6 mm, champ 45°)** : la barre est pointée à peu près (cap à l'œil, relèvement du toit,
   ou chrono caméra). Elle suit les départs jusqu'à 30-35 m et donne une première direction. L'appli dit de combien
   tourner la barre pour centrer.
2. **Affinage, téléobjectif (16 mm, champ 18°)** : la barre est dans l'axe ; le frelon s'éloigne en restant dans le
   champ et se suit jusqu'à une centaine de mètres. Les arrivées passent par le même couloir.
3. **Pour chaque vol** : cap, pente, vitesse, longueur suivie. Les départs donnent la vitesse du frelon chargé, les
   arrivées celle du frelon à vide.
4. **Direction du nid** : moyenne des caps (départs, et arrivées inversées), vols aberrants écartés, précision tirée
   de la dispersion réelle des vols.
5. **Distance** :
   - sans tag (point de peinture, chrono caméra) : `d = (T − séjour au nid) / (1/vAller + 1/vRetour)` ;
   - avec un tag (firmware 5) : le chrono du tag donne la durée de chaque trajet, donc `d = vAller × tAller`, sans
     rien supposer sur le séjour au nid.
6. **Carte** : la direction et la distance entrent dans l'estimation unique de l'appli comme un relèvement et un
   anneau (`ELine`, `ERing` de `calc/estim.ts`), à côté du toit, du portatif et du drone.

## 4. Matériel

Prix relevés le 5 décembre 2026, TTC sauf mention.

| Pièce | Prix | Remarque |
|---|---|---|
| Raspberry Pi 5, 2 Go | ≈ 90 € | prix public 77,50 $ hors taxes (4 Go : 110 $) ; deux prises caméra |
| 2 caméras Raspberry Pi Global Shutter | 2 × 59,95 € | capteur Sony IMX296, 1456 × 1088, 60 images/s, pose jusqu'à 30 µs |
| 2 objectifs 6 mm (monture CS) | 2 × 28,80 € | champ 45° × 34° |
| 2 téléobjectifs 16 mm (monture C) | 2 × 57 € | champ 17,8° × 13,4° ; à prendre dans un second temps |
| Nappes de 500 mm, carte mémoire, refroidisseur, barre alu de 1 m, visserie | ≈ 40 € | supports des caméras à imprimer |
| Batterie externe, trépied bas | — | souvent déjà là ; environ 8 W |

Total : **≈ 310 € en grand angle, ≈ 420 € avec les téléobjectifs.**

Pourquoi ces choix :

- **Obturateur global** : toute l'image est prise au même instant. Un frelon à 5 m/s ne se déforme pas, et une pose
  de 0,2 ms le fige (1 mm de bougé).
- **Synchronisation** : les deux caméras peuvent être déclenchées par la même impulsion (pastille XTR, niveau 1,8 V,
  résistance R11 à retirer : de la soudure fine). Autre voie sans soudure : laisser tourner les deux caméras et
  recaler par les heures des images (le frelon bouge régulièrement ; l'erreur d'interpolation est inférieure au
  millimètre). Le logiciel prévoira les deux.
- **Écartement de 0,9 m** : la limite vient des nappes (500 mm de chaque côté du Raspberry). C'est suffisant : la
  profondeur est connue à 9 cm près à 30 m et à 1 m près à 100 m avec le 16 mm.
- **Raspberry Pi 5** : il a deux prises caméra (une seule sur les modèles précédents). La charge de calcul (2 × 1,6 million de points ×
  60 images/s) reste à vérifier sur le matériel.
- Capteur couleur : le traitement se fera sur l'image brute, point par point, pour ne pas perdre de finesse. Une
  version noir et blanc du même capteur existe chez InnoMaker, avec prise de déclenchement : à regarder si la version
  officielle déçoit.

## 5. Portée et précision

### Ce que dit la géométrie

Un frelon vu de dos fait environ 45 mm² de surface sombre, 130 mm² de profil (estimations). Il reste détectable tant
qu'il retire au moins 7,5 % de la lumière du point qui le voit (5 fois le bruit du capteur), sur fond de ciel.

| Objectif | Un point de l'image couvre | Frelon perdu, de dos | de profil | Profondeur à 30 m | à 100 m |
|---|---|---|---|---|---|
| 6 mm | 17 mm à 30 m | 36 m | 51 m | 0,24 m | 2,7 m |
| 16 mm | 22 mm à 100 m | 95 m | 137 m | 0,09 m | 1,0 m |
| 35 mm (option) | 10 mm à 100 m | 208 m | 299 m | 0,04 m | 0,5 m |

En travers, la position est connue au centimètre : la mesure n'est jamais ce qui limite la direction.

Le 6 mm suit donc à peu près aussi loin qu'un observateur aux jumelles (32 m en moyenne), le 16 mm aussi loin que
la longueur moyenne des suivis au radar harmonique (98 m). La caméra ne voit pas plus loin qu'un bon œil : elle
mesure, sans se fatiguer, tous les vols.

### Ce que dit la simulation

`npx tsx scripts/sim_stereo.ts 300 400` (lignes « 2 caméras GS ») : 300 sites, nid à 400 m (la moyenne mesurée au
radar est 395 m), un frelon marqué, 10 départs et 10 arrivées, banc étalonné sur le drone. « À la main » : cap lu à l'œil vers 32 m à ± 5°,
vitesse moyenne des frelons supposée. Erreurs médianes, et entre parenthèses la valeur tenue 8 fois sur 10.

| Nid à 400 m | Direction | Distance | Zone à fouiller |
|---|---|---|---|
| À la main | 3,1° (5,9°) | 79 m (198 m) | 3,3 ha |
| Station 6 mm, sans tag | 2,6° (4,6°) | 20 m (40 m) | 0,5 ha |
| Station 6 mm, chrono du tag | 2,6° (4,6°) | 12 m (23 m) | 0,3 ha |
| Station 16 mm, sans tag | 1,8° (3,4°) | 20 m (42 m) | 0,4 ha |
| Station 16 mm, chrono du tag | 1,8° (3,4°) | 12 m (23 m) | 0,2 ha |

Autres cas, station 16 mm :

| Cas | À la main | Sans tag | Chrono du tag |
|---|---|---|---|
| Nid à 200 m | 0,8 ha | 0,1 ha | 0,1 ha |
| Nid à 800 m | 12,1 ha | 1,0 ha | 0,8 ha |
| Nid à 400 m, frelons deux fois moins réguliers (voir § 9) | 4,8 ha | 0,9 ha | 0,6 ha |
| Nid à 400 m, arbres jusqu'à 6° au-dessus de l'horizon | 3,3 ha | 0,4 ha | 0,2 ha |

Passée dans l'estimation unique de l'appli (16 mm, chrono du tag) : une seule station place le nid à 22 m du vrai
(34 m 8 fois sur 10) à 400 m, à 40 m (60 m) à 800 m, à 31 m (52 m) avec des frelons deux fois moins réguliers. Une
deuxième station à 250 m de la première ramène 800 m à 31 m (51 m).

Lecture honnête de ces chiffres :

- **Le gain vient surtout de la distance** (79 m → 12 à 20 m). La vitesse est mesurée à 2 % près ; ce qui reste est
  l'écart entre la vitesse près de l'appât et la vitesse en route, supposé de 5 %.
- **Pour la direction, la station fait un peu mieux qu'un bon observateur** qui noterait dix départs à ± 5° (ce que
  personne ne fait pendant des heures : les auteurs de la méthode à la main tracent ± 10 à 15° autour de la moyenne).
  Son intérêt est de le faire seule, pour tous les vols, avec une précision annoncée.
- Le téléobjectif améliore un peu la direction et mesure la vitesse sur une longueur plus représentative (12 à 97 m
  au lieu de 12 à 32 m, où le frelon accélère encore). Le 6 mm seul donne déjà l'essentiel.
- Le 35 mm suit jusqu'à 150 m mais perd un vol sur trois (champ de 8°) : option, pas base.

## 6. Étalonnage

Deux réglages décident de tout ; les deux se font avec le drone, déjà dans le kit.

- **Azimut de la barre.** La boussole du téléphone (± 5°) gâcherait la mesure. Le drone décolle du pied de la barre,
  monte dans le champ et s'éloigne de 40 à 180 m : sa télémétrie donne sa position, les caméras le voient, et
  `etalonnerSurCible` (`calc/stereo.ts`) en tire l'azimut à 0,3-0,4° près (simulation, GPS du drone à ± 0,8 m).
  Solution de repli : viser un repère lointain choisi sur la carte.
- **Parallélisme des deux caméras.** Un défaut de 0,1 mrad (un dixième de millimètre sur un mètre de barre) fausse
  la distance de 1,1 % à 100 m. Le même vol du drone le mesure à 70 µrad près ; les vitesses sortent alors à 2 % près
  dans la simulation. Solution de repli plus précise : une mire à 50 m mesurés au décamètre.

À refaire à chaque pose de la station (3 à 5 minutes de vol). La mise au point et la distorsion des objectifs se
règlent une fois pour toutes sur un damier.

## 7. Logiciel

Déjà écrit et testé (ce dépôt) :

- `appli/src/calc/stereo.ts` : projection, triangulation, ajustement d'un trajet (cap, pente, vitesse et leurs
  précisions), direction du nid sur plusieurs vols, séparation de plusieurs nids, distance par les vitesses,
  étalonnage sur cible, passage vers l'estimation unique, modèle de visibilité. Vérifié par `scripts/test_calculs.ts`.
- `appli/scripts/sim_stereo.ts` : la simulation du § 5.

À écrire si le matériel est commandé :

- **Station (Python, Raspberry Pi)** : capture des deux images brutes avec leur heure ; fond appris point par point ;
  taches sombres qui bougent ; appariement entre les deux images (même ligne, écart plausible) ; suivi (vitesse
  constante) ; tri par taille réelle et vitesse (2 à 12 m/s, départ de l'appât ou arrivée) ; une ligne par vol.
  Enregistrement des détections brutes pour rejouer une séance, comme la boîte noire du toit. La plus grande partie
  peut être écrite et essayée sur des images de synthèse avant l'arrivée du matériel.
- **Liaison** : Wi-Fi par le partage de connexion du téléphone, comme l'écran de la voiture ; format à décrire dans
  `docs/protocoles/`.
- **Appli** : écran « Station » (aide au pointage, étalonnage par le drone, vols mesurés, direction, vitesse,
  distance) ; qui est qui par le chrono caméra (point de peinture) ou par le tag ; versement dans la fusion.

## 8. Pour aller encore plus loin

Par ordre d'intérêt, aucun n'est nécessaire au départ.

1. **Au rucher, sans appât.** Un frelon qui vient de prendre une abeille repart droit au nid : c'est de là que les
   chercheurs le suivent aux jumelles. La station posée devant le rucher mesure ces départs toute la journée.
2. **Guidage du drone.** La zone (direction, distance, précisions) devient l'a priori de la recherche guidée
   (`calc/recherche.ts`) : le drone commence au bon endroit.
3. **Où poser la station suivante.** L'appli propose le point qui croise le mieux la première direction.
4. **Apprentissage sur les nids trouvés.** Écart entre directions annoncées et nids réels, rapport entre vitesse près
   de l'appât et vitesse en route : les deux hypothèses fragiles du § 9 se mesurent d'elles-mêmes.
5. **Troisième caméra.** Elle confirme chaque appariement quand plusieurs insectes volent ensemble (c'est ce que font
   les montages de recherche).
6. **Pastille rétro-réfléchissante et éclairage infrarouge pulsé.** Un point de peinture à billes de verre renvoie la
   lumière vers la caméra : le frelon deviendrait visible sur fond de feuillage et au crépuscule. En plein soleil il
   faut un éclairage puissant et bref ; portée inconnue, à essayer sur table avant d'y croire.
7. **Objectif de 35 mm**, puis **tourelle motorisée** qui suit le frelon avec une longue focale : au-delà de 150 m.
   Mécanique et asservissement lourds ; à ne regarder que si le reste marche.

## 9. Limites et inconnues

Hypothèses de la simulation qui ne reposent sur aucune mesure :

- un vol s'écarte de la direction du nid de 6° (écart-type), avec un détour commun à tous les vols d'un site de 3° ;
- zigzag de 10° autour du cap, renouvelé toutes les 1,5 s ; vol entre 4 et 12 m de haut ;
- vitesse en route égale à la vitesse mesurée près de l'appât à 5 % près ;
- séjour au nid de 50 s, ± 8 s d'un frelon à l'autre, ± 15 s d'un trajet à l'autre ;
- contraste du frelon, bruit du capteur, netteté des objectifs.

Le cas « deux fois moins réguliers » double les trois premières. `HYP='{"biaisVolDeg":12}'` permet d'en essayer
d'autres.

Limites certaines :

- **Fond de ciel.** Sous l'horizon (relief, lisière), le frelon se confond avec le paysage. La barre se pose en
  terrain dégagé, au ras du sol, pour voir le frelon d'en dessous. En terrain vallonné ou boisé, le suivi sera plus
  court que sur le papier.
- **Jour, temps sec, vent modéré.** Un vent fort change la vitesse d'un trajet à l'autre.
- **Une direction à la fois** au téléobjectif : deux nids dans des directions opposées demandent de tourner la barre.
- **Deux frelons du même nid ne se distinguent pas** par la station seule (c'est sans importance) ; deux nids, si :
  les caps forment deux groupes. Qui est qui vient du point de peinture ou du tag.
- Frelon asiatique ou frelon européen : la taille ne suffit pas. C'est la caméra couleur à l'appât qui tranche.
- **Saison.** Pas de frelons à l'appât avant le printemps : les essais réels attendront. L'hiver sert à tout le reste.

## 10. Étapes proposées

1. **Décision et commande** : Raspberry Pi 5, deux caméras, deux objectifs de 6 mm (≈ 310 €).
2. **Hiver, sur table** : capture des deux caméras, détection d'une bille noire de 25 mm lancée devant un mur clair ;
   logiciel de la station, d'abord sur images de synthèse.
3. **Hiver, dehors** : étalonnage sur le drone ; portée réelle avec une bille noire de 25 mm pendue à 3 m sous le
   drone (fil lesté, vol lent), dont la distance est connue par la télémétrie. Seuil pour continuer : bille suivie à
   25 m au 6 mm.
4. **Achat des 16 mm** si l'étape 3 est bonne ; seuil : 70 m.
5. **Saison** : premiers frelons, dispersion réelle des vols, comparaison aux nids trouvés.

## Sources

- Lioy et al., 2021, *Scientific Reports* — radar harmonique : vitesses, distances des nids, longueur des suivis :
  https://pmc.ncbi.nlm.nih.gov/articles/PMC8190064
- Rojas-Nossa et al., 2022, *Frontiers in Insect Science* — méthode à la main (directions, temps d'aller-retour) :
  https://www.frontiersin.org/journals/insect-science/articles/10.3389/finsc.2022.851010/full
- Poidatz et al., 2023, *Ecology and Evolution* — suivi 3D par stéréovision devant la ruche :
  https://pmc.ncbi.nlm.nih.gov/articles/PMC10049882/
- Raspberry Pi, caméra Global Shutter (déclenchement externe, objectifs) :
  https://www.raspberrypi.com/documentation/accessories/global-shutter-camera.html
- Raspberry Pi, caractéristiques des caméras : https://www.raspberrypi.com/documentation/accessories/camera.html
- Prix : https://raspberry.tips/en/raspberrypi-infos/raspberry-pi-prices-lifecycle ;
  https://shop.mchobby.be/fr/pi-camera/2553-camera-global-shutter-pour-raspberry-pi-c-mount-3232100025530.html ;
  https://www.kubii.com/fr/objectifs-supports/2952-lentille-grand-angle-officielle-6mm-3272496301498.html ;
  https://www.kubii.com/fr/objectifs-supports/2951-teleobjectif-officiel-16mm-3272496301481.html
- Hivora Sense : https://hivora.eu/en/ — Safe To Bee : https://safetobee.com/
