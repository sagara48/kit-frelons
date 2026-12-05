# Étude : station de rucher — un mât, cinq caméras, le récepteur de tags

Question (5 décembre 2026) : une station pour les ruchers, avec éventuellement plus de caméras ou une autre
technologie ? Cette étude prolonge `docs/ETUDE_STEREO.md` (principe des deux caméras, portée, étalonnage).

**Suite : `docs/DOSSIER_STATION_RUCHER.md`** reprend en détail le solaire, le plateau tournant, la 4G, le logiciel et
le budget. Il corrige deux chiffres donnés ici dans une première version : le solaire (100 W et 30 Ah, et non 50 W et
20 Ah) et le coût de la station autonome (≈ 1 280 €, et non 800 €).

Réponse courte :

- **Ne pas braquer les caméras sur les ruches.** Le ciel d'un rucher est plein d'abeilles ; un frelon qui s'en va y est
  introuvable. La station se pose à 20-40 m des ruches et attire les frelons sur son propre appât, où les abeilles ne
  viennent pas.
- **Un mât, cinq caméras, un seul Raspberry Pi** : une barre de quatre caméras synchronisées (deux grand champ, deux
  longue focale) qui suit les vols en 3D, et une caméra couleur sur l'appât qui dit qui est qui.
- **Les autres technologies qui valent le coup** sont déjà presque là : le récepteur de tags du kit (il donne les
  durées de trajet, donc la distance), un plateau tournant (plusieurs nids, pointage sans personne), un panneau
  solaire, la 4G. Micro, radar, lidar, caméra thermique et caméra à événements : non, ils ne donnent ni la direction
  ni la distance du nid pour ce prix et cette portée.
- **Coût** : environ 550 € la table d'essai, 785 € avec le mât tournant, 1 280 € autonome (solaire, 4G). Détail dans
  le dossier.

**Rien n'a été essayé sur du matériel**, et plusieurs prix sont des estimations (signalées).

## 1. Ce qu'on attend d'une station de rucher

1. **Alerter** : premier frelon de la saison, espèce (asiatique ou européen), nombre de visites par heure.
2. **Donner la direction de chaque nid** qui envoie des frelons au rucher. Il y en a souvent plusieurs.
3. **Donner la distance**, pour passer la main au drone ou à la recherche à pied.
4. **Tourner seule plusieurs jours.**

## 2. Pourquoi pas des caméras sur les ruches

- Devant la ruche, le frelon passe l'essentiel de son temps en vol stationnaire face à l'entrée, à guetter les
  butineuses qui rentrent (Monceau et al., 2013). C'est facile à voir, mais ça ne dit pas où est le nid.
- Ce qui dit où est le nid, c'est le départ du frelon chargé. Il se fait au milieu du trafic des abeilles : des
  milliers de vols par heure et par ruche (ordre de grandeur), dans toutes les directions. Une abeille de profil et un
  frelon de dos font la même tache dans l'image ; le tri par la taille réelle reste possible, mais il faudrait qu'il ne
  se trompe presque jamais, puisque les abeilles sont des centaines de fois plus nombreuses.
- La parade est celle de la méthode à la main et de VespAI (université d'Exeter) : **un appât** à l'écart. Un vol qui
  commence ou finit à l'appât est un frelon ; les abeilles ne viennent pas à la viande ni au poisson.

Les caméras sur les ruches gardent un intérêt pour compter la pression de chasse, pas pour trouver les nids.

## 3. Le mât

```
              (ciel)           le plateau fait tourner tout le mât :
                               la barre vise un couloir de vol, puis le suivant
   caméra couleur ─┐
   (qui est qui)   ▼
              [ appât ]        1,1 m : viande, poisson, ou pot à mèche
                  │
   récepteur ──   │            carte E73 du kit, firmware du portatif
   de tags        │
          [T]─[G]─┼─[G]─[T]    0,4 m : barre de 1 m, 4 caméras synchronisées
                  │              G = grand champ (2,8 mm, 69°), écartées de 0,5 m
            [ plateau ]          T = longue focale (12 mm, 18°), écartées de 0,9 m
            [ batterie ]       Raspberry Pi 5, panneau solaire à côté
```

- **Appât dans l'axe du mât.** Quelle que soit la direction où la barre regarde, les vols partent du centre et y
  reviennent : la géométrie ne change pas quand le plateau tourne.
- **Barre au ras du sol**, pour voir le frelon d'en dessous, sur fond de ciel.
- **À 20-40 m des ruches**, en terrain dégagé, hors des lignes de vol des abeilles.

### Rôle de chaque caméra

| Caméra | Ce qu'elle apporte |
|---|---|
| 2 grand champ (2,8 mm, 69° × 46°) | voient le départ dans un large secteur, jusqu'à 19-27 m ; trouvent les couloirs de vol ; mesurent la taille réelle de l'insecte |
| 2 longue focale (12 mm, 18° × 11°) | suivent le frelon jusqu'à 80-90 m une fois la barre dans l'axe ; donnent la vitesse sur un long parcours |
| les 4 ensemble | prises au même instant ; une troisième et une quatrième vue lèvent les doutes quand plusieurs insectes volent |
| 1 couleur au-dessus de l'appât | reconnaît les points de peinture (qui est qui), l'espèce, compte les visites ; c'est le chrono caméra de l'appli, sans téléphone |

Avec le kit Arducam, les quatre caméras noir et blanc à obturateur global arrivent sur une seule prise du Raspberry,
en une image de 5120 × 800 points, 45 fois par seconde. La deuxième prise reste libre (un second kit, par exemple).

### Ce qui n'est pas une caméra

- **Récepteur de tags** : une carte E73 du kit avec le firmware du portatif ; le Raspberry lui parle en Bluetooth comme
  le fait l'appli (`appli/src/proto/portatif.ts`, sans rien changer au protocole). Pour chaque frelon tagué, le chrono
  du tag (firmware 5) donne la durée de l'aller et du retour : `distance = vitesse mesurée × durée`. Le portatif suit
  un tag à la fois ; pour plusieurs tags il faudra une variante du firmware.
- **Plateau tournant** : un moteur pas à pas à réducteur dans la tête du mât. Il tourne la barre vers le couloir du
  frelon qui se sert (reconnu à son point de peinture ou à son tag), cherche les couloirs des frelons sans marque
  (six secteurs de 60°) et passe d'un nid à l'autre toute la journée. L'azimut vient du comptage des pas et du
  recalage des caméras sur le paysage, après l'étalonnage sur le drone. Simulation et mécanique : dossier, § 4.
- **Énergie** : environ 10 W le jour, moins de 0,4 W la nuit. Panneau de 100 W et batterie LiFePO4 de 30 Ah
  (simulation sur 300 saisons : dossier, § 3). Avec 50 W et 20 Ah, la station perdrait un quart de novembre.
- **Liaison** : Wi-Fi quand le téléphone est là, comme l'écran de la voiture ; modem 4G pour les alertes et les
  résultats, 4 à 12 Mo par mois (dossier, § 5).

## 4. Matériel et prix

Prix relevés le 5 décembre 2026, TTC ; « est. » = estimation de ma part, non relevée.

| Pièce | Prix | Remarque |
|---|---|---|
| Raspberry Pi 5, 4 Go | 123,90 € | le 2 Go est en rupture partout (voir `COMMANDE_TABLE_ESSAI.md`) |
| Kit Arducam B0267, 4 caméras OV9281 synchronisées | 279 à 299 € | 244,99 $ chez Arducam ; objectifs de 2,8 mm fournis |
| 2 objectifs M12 de 12 mm et leurs porte-objectifs | ≈ 40 € (est.) | les porte-objectifs fournis sont sans doute trop courts |
| 4 nappes de 500 mm | ≈ 20 € (est.) | le kit fournit 150 mm |
| Caméra USB couleur pour l'appât | ≈ 30 € (est.) | ou Camera Module 3 à 29,95 € si la nappe est assez longue |
| Récepteur de tags | — | carte E73 du kit |
| **Table d'essai** (avec refroidisseur, alimentation, pile d'horloge, carte mémoire) | **≈ 550 €** | |
| Mât tournant : motoréducteur, pilote, roulement, mât, boîtier, capteurs | ≈ 235 € | détail dans le dossier, § 9 |
| Autonomie : panneau 100 W, batterie 30 Ah, régulateur, câbles, ancrages, modem 4G, carte SIM | ≈ 495 € | détail dans le dossier, § 9 |
| **Station autonome** | **≈ 1 280 €** | |

En trois temps : d'abord Raspberry, kit de 4 caméras, objectifs de 12 mm et caméra d'appât sur une barre fixe pointée
à la main (≈ 550 €) ; tout ce qui se mesure se mesure déjà. Le plateau, puis le solaire et la 4G viennent ensuite.

Par rapport aux deux caméras Global Shutter de la première étude : même budget de caméras (deux caméras et quatre
objectifs coûtaient 292 €), mais quatre caméras au lieu de deux, déjà synchronisées, sans soudure et sans changer
d'objectif sur le terrain. En contrepartie : pilote du fabricant à installer, objectifs M12 moins bons, capteur plus
petit (1280 × 800). C'est le premier point à vérifier sur table.

## 5. Ce que dit la simulation

`npx tsx scripts/sim_stereo.ts 300 400`, mêmes hypothèses que la première étude (§ 9 de `ETUDE_STEREO.md`) : un frelon
marqué, 10 départs et 10 arrivées, barre recentrée par le plateau à 3° près, étalonnage sur le drone. Erreurs médianes,
et entre parenthèses la valeur tenue 8 fois sur 10.

| Nid à 400 m | Vols suivis | Suivi jusqu'à | Direction | Distance, chrono du tag | Zone à fouiller |
|---|---|---|---|---|---|
| À la main | — | 32 m | 3,1° (5,9°) | 79 m (198 m) (vitesse supposée) | 3,3 ha |
| 2 caméras GS, 16 mm, à 8 m de l'appât | 17,3 sur 20 | 97 m | 1,8° (3,4°) | 12 m (23 m) | 0,2 ha |
| **Mât à 4 caméras, 2,8 + 12 mm** | 18,6 sur 20 | 90 m | 1,8° (3,5°) | 12 m (23 m) | 0,2 ha |
| Mât à 4 caméras, 2,8 + 16 mm | 18,0 sur 20 | 113 m | 1,5° (3,2°) | 13 m (22 m) | 0,2 ha |

Passé dans l'estimation unique de l'appli, le mât (2,8 + 12 mm, chrono du tag) place le nid à 20 m du vrai (33 m 8 fois sur 10) à 400 m, à
10 m (16 m) à 200 m, à 41 m (60 m) à 800 m, et à 32 m (51 m) avec des frelons deux fois moins réguliers.

Le mât fait donc aussi bien que la paire au téléobjectif de la première étude, en suivant plus de vols, sans changer
d'objectif et sans reculer la station. Le 12 mm suffit : le 16 mm suit plus loin pour un gain minime. Avec des arbres
jusqu'à 6° au-dessus de l'horizon, le suivi tombe à 60 m et la zone reste de 0,2 ha.

### Plusieurs nids

Les caps mesurés se rangent en groupes (`directionsNids` dans `calc/stereo.ts`). Simulation : 20 vols vers un nid, 12
vers un autre, vus du même mât ; part des cas où les deux nids sortent bien en deux groupes.

| Écart entre les deux nids | 25° | 30° | 40° | 60° | 90° |
|---|---|---|---|---|---|
| Mât à 4 caméras | 45 % | 85 % | 99 % | 99 % | 99 % |

Un seul nid est pris pour deux dans 0,5 % des cas. Avec des frelons deux fois moins réguliers, la séparation devient
fragile : 50 % à 30°, 82 % à 60°, et un seul nid pris pour deux dans 9 % des cas. Deux nids presque dans la même direction ne se
séparent pas depuis un seul mât : il faut alors des frelons marqués (un point de peinture par frelon, un groupe de caps
par nid) ou un deuxième emplacement.

## 6. Une journée de la station

1. **Pose** : mât d'aplomb, appât garni, étalonnage sur le drone (3 à 5 minutes de vol, voir `ETUDE_STEREO.md` § 6).
2. **Recherche des couloirs** : pour un frelon marqué, la barre essaie un secteur à chacune de ses visites (six au
   plus) ; pour les autres elle fait le tour en six secteurs entre deux repas.
3. **Mesure** : la barre se tourne vers le couloir du frelon qui se sert, avant son départ, jusqu'à une vingtaine de
   vols par nid (2 à 5 heures pour un à trois nids d'après la simulation du dossier, § 4.2).
4. **En continu** : la caméra d'appât note les visites et les frelons marqués ; le récepteur note les tags.
5. **Résultat sur la carte de l'appli** : un relèvement et un anneau de distance par nid, versés dans l'estimation
   unique avec leur précision ; la zone sert d'a priori à la recherche guidée du drone.

Sans tag ni point de peinture, la station donne les directions et les vitesses, pas la distance (il manque une durée).
Deux emplacements du mât donnent alors la position par croisement.

## 7. Autres technologies

| Technologie | Pour quoi faire | Avis |
|---|---|---|
| Récepteur de tags du kit | durée des trajets, donc distance | oui, c'est le complément naturel des caméras |
| Plateau tournant | plusieurs nids, pointage sans personne | oui, en deuxième temps (dossier, § 4) |
| Panneau solaire, 4G | tourner seule, prévenir | oui, en troisième temps (dossier, § 3 et 5) |
| Reconnaissance d'espèce par l'image (comme VespAI) | alerte, frelon asiatique ou européen | oui, sur la caméra d'appât ; modèle à entraîner |
| Micro sur la planche d'envol | compter les frelons en vol stationnaire devant la ruche | non retenu : il ne dit rien de la direction ni de la distance du nid. Pour mémoire, une étude pilote de 2025 distingue le frelon (100-120 Hz) de l'abeille (200-250 Hz) dans 98,7 % des cas, avec des fausses alertes dues aux voitures et aux voix |
| Accumulation d'images, poursuite au téléobjectif, marque rétro-réfléchissante éclairée en infrarouge | voir plus loin, ne plus confondre le frelon marqué avec un autre insecte | trois leviers à ajouter ensuite, chiffrés dans le dossier (§ 2, « Ce qui améliorerait encore l'image ») |
| Second kit de 4 caméras | deux couloirs à la fois, sans plateau | possible (prise libre), mais le plateau coûte cinq fois moins |
| Radar harmonique | suivi à 500 m | non : matériel de laboratoire, et il faut un transpondeur |
| Petit radar (24 ou 60 GHz) | voir un insecte en vol | non : quelques mètres de portée sur un frelon (mon estimation) |
| Caméra thermique | voir le frelon ou le nid | pas sur la station (trop peu de points pour un insecte à distance) ; utile sous un drone pour voir le nid |
| Caméra à événements | insectes rapides, battement d'ailes | non pour l'instant : chère pour sa résolution |
| Lidar | — | non |

## 8. Limites et inconnues

- **Les frelons qui chassent devant les ruches viennent-ils à l'appât ?** La méthode publiée par l'université de Vigo
  repose sur un appât protéiné, y compris en zone dense ; à vérifier chez vous.
- **L'appât demande de l'entretien** : viande ou poisson à renouveler tous les jours ou tous les deux jours ; un pot à
  mèche tient plus longtemps mais peut attirer d'autres insectes. « Seule plusieurs jours » dépend de lui.
- **Kit de 4 caméras** : pilote sur Raspberry Pi 5, nappes de 500 mm, mise au point des 12 mm : à valider sur table
  avant tout le reste. Solution de repli : les deux caméras Global Shutter de la première étude.
- **Fond de ciel** : terrain dégagé indispensable. En terrain vallonné ou boisé, le suivi sera plus court.
- **Hypothèses sur le vol du frelon** : les mêmes que dans la première étude, toujours non mesurées.
- **Deux nids à moins de 30° l'un de l'autre** ne se séparent pas d'un seul mât.
- Pluie, vol, vandalisme : boîtier étanche, visières ; la station reste un objet posé dans un champ.

## 9. Étapes proposées

Version détaillée, avec un critère par essai : dossier, § 11.

1. **Sur table, cet hiver** : Raspberry Pi 5 et kit de 4 caméras. Pilote, 45 images par seconde, nappes de 500 mm,
   netteté des 12 mm, bille noire de 25 mm devant un mur clair.
2. **Logiciel** : détection, suivi 3D, fusion des deux paires, lecture des marques à l'appât, dialogue avec le
   récepteur de tags, écran « Station » de l'appli. Une bonne partie s'écrit sur images de synthèse.
3. **Dehors, cet hiver** : étalonnage sur le drone, portée réelle avec la bille pendue sous le drone.
4. **Au printemps** : mât complet et plateau tournant ; premières fondatrices à l'appât (alerte).
5. **En saison** : premiers nids, dispersion réelle des vols, réglages appris sur les nids trouvés.

## Sources

- Monceau et al., 2013, *PLoS ONE* — chasse devant la ruche : https://pmc.ncbi.nlm.nih.gov/articles/PMC3688903
- O'Shea-Wheller et al., 2024, *Communications Biology* — VespAI, station appâtée et caméra :
  https://www.ncbi.nlm.nih.gov/pmc/articles/PMC10991484/
- Détection acoustique du vol stationnaire, 2025, *Computers and Electronics in Agriculture* :
  https://www.sciencedirect.com/science/article/pii/S0168169925004132
- Rojas-Nossa et al., 2022 — méthode à l'appât protéiné :
  https://www.frontiersin.org/journals/insect-science/articles/10.3389/finsc.2022.851010/full
- Kit Arducam B0267 (caractéristiques, prix) :
  https://www.arducam.com/blog/product/arducam-1mp4-quadrascopic-camera-bundle-kit-for-raspberry-pi-nvidia-jetson-nano-xavier-nx-four-ov9281-global-shutter-monochrome-camera-modules-and-camarray-camera-hat/ ;
  https://www.welectron.com/Arducam-B0267-1MP4-Quadrascopic-Monochrome-Camera-Bundle-Kit-for-Raspberry-Pi_1 ;
  https://eu.robotshop.com/fr/products/kit-ensemble-cameras-monochromes-quadriscopiques-arducam-1mp4 ;
  https://www.gotronic.fr/art-kit-4-cameras-camarrey-b0267-33236.htm
- Camera Module 3 : https://www.ifixit.com/fr-fr/products/raspberry-pi-camera-module-3
- Les autres sources (radar harmonique, caméras Raspberry Pi, prix du Raspberry Pi 5) sont dans `ETUDE_STEREO.md`.
