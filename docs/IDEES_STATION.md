# Station de rucher : six idées de plus

Question (6 décembre 2026) : d'autres innovations, techniques ou non, pour la station ? Ce document complète
`ETUDE_STATION_RUCHER.md` (le mât, les technologies déjà passées en revue) et `DOSSIER_STATION_RUCHER.md` (solaire,
plateau, 4G). Il ne reprend rien de ce qui s'y trouve déjà.

**Rien n'a été essayé sur du matériel.** Une seule idée est simulée, la première. Les autres sont des pistes, avec ce
qu'il faudrait vérifier avant d'y croire.

## Réponse courte

| Idée | Ce qu'elle apporte | Coût | Où elle en est |
|---|---|---|---|
| 1. **Chrono sans marque** | la distance du nid sans attraper ni peindre un frelon | rien (logiciel) | simulée : aussi bonne que la peinture si les frelons font la navette régulièrement, peu sûre sinon |
| 2. **Antenne directive sur la barre** | un relèvement radio du nid lui-même, quand le tag dit qu'il y est | l'antenne du portatif | à simuler ; tout existe déjà dans le kit |
| 3. **Cloche de capture** | le frelon attend sous une cloche, le téléphone sonne : plus d'attente au rucher pour taguer ou peindre | ≈ 15 € (est.) | à dessiner |
| 4. **Appât protéiné qui tient une semaine** | l'autonomie réelle de la station, aujourd'hui limitée par l'appât | à chiffrer | à essayer en saison |
| 5. **Caméra au rythme des ailes** | voir le frelon devant des arbres, là où le fond de ciel manque | une caméra de plus | pari : à essayer sur table avant d'y croire |
| 6. **Un seul modem** | modem, carte SIM et panneau partagés avec un autre appareil du rucher | en moins | à décider |

Par ordre d'intérêt : 1 et 2 d'abord (elles réutilisent ce qui existe), puis 3.

## 1. Chrono sans marque

**Le manque.** Sans tag ni point de peinture, la station donne les directions et les vitesses, pas la distance : il lui
faut la durée d'un aller-retour, donc savoir quel retour est celui du frelon parti (`ETUDE_STATION_RUCHER.md`, § 6).

**L'idée.** Ne pas chercher qui est qui. La barre reste sur un couloir de vol ; pour chaque départ et chaque arrivée
suivis, elle a l'heure à l'appât et la vitesse du vol. Chaque couple (un départ, un retour plus tard) donne une
distance par la formule du chrono caméra (`ETUDE_STEREO.md`, § 3) :

`d = (durée − séjour au nid) / (1/vAller + 1/vRetour)`

Les vrais couples donnent tous la distance du nid, quels que soient le frelon et sa vitesse. Les faux donnent n'importe
quoi. À la bonne distance, presque chaque départ trouve donc un retour qui lui va ; ailleurs, seulement par hasard. Ce
hasard se mesure sur les mêmes vols, en décalant les retours de plusieurs minutes. Si l'accord ne le dépasse pas
nettement, la station se tait.

**Simulation** (`appli/scripts/sim_chrono_sans_marque.ts`, 300 essais par cas, mêmes hypothèses que le plateau).
Erreur médiane sur la distance, et entre parenthèses la valeur tenue 8 fois sur 10.

| Navette régulière (une pause longue sur 7 trajets) | Sans marque | Réponses fausses (plus de 100 m) | Sans réponse | Avec peinture |
|---|---|---|---|---|
| Nid à 400 m, 3 frelons, 20 min sur le couloir | 20 m (47 m) | 11 % | 39 % | 18 m (35 m) |
| Nid à 400 m, 3 frelons, **1 h** | **15 m (26 m)** | 1 % | 0 % | 12 m (24 m) |
| Nid à 400 m, 3 frelons, 2 h | 11 m (20 m) | 0 % | 0 % | 11 m (19 m) |
| Nid à 400 m, 1 frelon, 1 h | 19 m (39 m) | 4 % | 12 % | 18 m (36 m) |
| Nid à 400 m, 6 frelons, 1 h | 11 m (23 m) | 0 % | 0 % | 7 m (16 m) |
| Nid à 200 m, 3 frelons, 1 h | 14 m (27 m) | 2 % | 1 % | 12 m (23 m) |
| Nid à 800 m, 3 frelons, 1 h | 19 m (35 m) | 3 % | 5 % | 17 m (35 m) |

| Frelons peu assidus (deux pauses longues sur 3 trajets) | Sans marque | Réponses fausses | Sans réponse | Avec peinture |
|---|---|---|---|---|
| Nid à 400 m, 3 frelons, 1 h | 33 m (652 m) | 33 % | 53 % | 21 m (41 m) |
| Nid à 400 m, 3 frelons, 2 h | 27 m (449 m) | 24 % | 42 % | 17 m (33 m) |
| Nid à 400 m, 6 frelons, 2 h | 18 m (50 m) | 15 % | 25 % | 11 m (22 m) |

- **Avec des frelons en navette régulière, une heure sur le couloir suffit**, et le résultat vaut presque celui de la
  peinture. Vingt minutes ne suffisent pas.
- **Avec des frelons peu assidus, la méthode n'est pas sûre** : une réponse sur quatre à une sur trois est fausse. La
  peinture ou le tag restent alors nécessaires. Le seuil de confiance est à durcir avant de s'en servir.
- **Le séjour au nid reste supposé** (50 s), comme pour le chrono caméra. S'il vaut 80 s, la distance est fausse de
  75 m dans les deux cas. Un seul frelon tagué le mesure (le chrono du tag distingue le noir du nid), et sa valeur
  sert aux autres nids ; chaque nid trouvé l'étalonne aussi.
- La simulation suppose que la barre suit 9 vols sur 10 du couloir et que la vitesse mesurée près de l'appât vaut la
  vitesse en route à 5 % près. Rythme des navettes, pauses, séjour au nid : hypothèses, aucune mesure.

**Pour aller plus loin** : la caméra d'appât voit chaque frelon de près pendant tout son repas. Sa taille et son
allure pourraient aider à l'apparier d'une visite à l'autre. C'est publié pour les bourdons (reconnaissance d'individus
sans marque) et pour les abeilles (d'après l'abdomen) ; rien trouvé pour le frelon.

**Conséquence pour la station** : la politique du plateau devient « une heure par couloir » au lieu de « vingt minutes
à tour de rôle » quand aucun frelon n'est marqué. À rejouer dans `sim_station_plateau.ts`.

## 2. L'antenne directive sur la barre

**Ce qui existe déjà.**

- Le tag dit dans chaque trame s'il est dans le noir, donc au nid (`docs/protocoles/radio_et_bus.md`, octet d'état).
- Le portatif sait faire un « tour » : il ajuste le lobe de son antenne sur le niveau reçu et rend un relèvement
  (`docs/PARABOLE_PORTATIF.md`, déjà dans `main`). En simulation : 1,7° d'erreur médiane avec l'antenne directive
  d'origine, 4,4° neuf fois sur dix.
- Le récepteur de la station est une carte du portatif, et le plateau connaît son azimut bien mieux qu'une boussole
  (recalage sur le paysage, dossier § 4.4).

**L'idée.** Fixer l'antenne directive sur la barre, dans l'axe des caméras. Quand un frelon tagué quitte l'appât, la
barre le suit déjà. Quand ses trames passent à « noir », il est au nid : la station balaie de part et d'autre du
couloir et relève **le nid lui-même**. Le soir, quand les caméras ne servent plus, elle refait des tours complets (le
tag émet au rythme normal pendant une heure dans le noir, puis toutes les 15 s ; l'ordre « rech » le réveille).

**Ce que ça apporte.**

- Un relèvement qui ne dépend pas des détours du frelon. C'est eux, avec la distance, qui limitent la précision
  aujourd'hui (`ETUDE_POURSUITE.md`).
- Avec la distance du chrono du tag : direction et distance du nid depuis un seul mât, par deux moyens indépendants.
- Il marche sans fond de ciel : lisière, relief, soir.

**Limites.**

- Un frelon tagué, et un nid à portée radio du mât. La portée réelle n'est pas encore mesurée (`ETUDE_RADIO_TAG.md`, dans `main`).
- La parabole de 24 dBi (90 × 70 cm) ne va pas sur ce plateau, dimensionné pour une tête de 2,9 kg et 0,5 N·m de
  tenue. L'antenne directive d'origine oui. La parabole demanderait un plateau à part.
- La barre est à 0,4 m du sol : mauvais pour la radio. L'antenne se place en haut du mât, tournant avec lui.
- Réflexions sur les arbres et le sol : la précision de la simulation est un plafond.
- Le portatif suit un tag à la fois (déjà noté dans l'étude).

**Avant de construire** : rejouer la simulation du tour avec l'azimut du plateau à la place de la boussole et des
séjours au nid de 50 s ; puis un essai avec un tag posé à distance connue.

## 3. Cloche de capture

Pour taguer ou peindre un frelon, il faut d'abord en attraper un, donc attendre au rucher. La station peut attendre à
la place :

- la caméra d'appât reconnaît un frelon asiatique seul sur l'appât ;
- une cloche grillagée, tenue ouverte par un petit moteur, se referme sur l'appât ;
- le téléphone reçoit l'alerte (même service que les autres alertes, dossier § 5.5) ;
- sans visite au bout d'un délai réglé, la cloche se rouvre.

À vérifier : la reconnaissance d'espèce doit marcher (elle est déjà au programme, modèle à entraîner), pour ne retenir
ni frelon européen ni autre insecte ; l'effet d'un frelon retenu sur ceux qui arrivent ; la tenue de la mécanique
dehors. Coût : un servomoteur et du grillage, ≈ 15 € (estimation).

## 4. Appât protéiné qui tient une semaine

L'appât commande l'entretien : viande ou poisson, un passage tous les un à deux jours (dossier § 7). Le pot à mèche
tient plus longtemps, mais c'est l'appât protéiné qui fait faire la navette entre l'appât et le nid dans la méthode
publiée.

- **Distributeur à compartiments** (du type gamelle programmable, avec bloc froid) : une portion fraîche découverte
  chaque matin, les autres fermées.
- **Appât sec mouillé chaque matin** par une petite pompe : il ne se gâte pas tant qu'il est sec. Rien ne dit que les
  frelons en veulent : à essayer.
- **La station compare elle-même** : la caméra d'appât compte les visites par heure. Deux appâts, une semaine chacun,
  et le choix se fait sur des chiffres.

Fourmis, guêpes, chaleur : à voir sur place. Ici c'est la biologie qui décide, pas le calcul.

## 5. Caméra au rythme des ailes

**Le manque.** La barre ne suit un frelon que sur fond de ciel (`ETUDE_STATION_RUCHER.md`, § 8). Devant une lisière
elle le perd.

**L'idée.** Un insecte en vol fait varier la lumière qu'il renvoie au rythme de ses ailes ; un arbre, non. Filmer assez
vite et ne garder dans l'image que ce qui bat à cette fréquence ferait ressortir le frelon du feuillage.

**Ce qui est publié.**

- Le principe sert à repérer des abeilles dans un décor encombré, avec un laser : le signal est cherché près de la
  fréquence de battement connue.
- Sans laser, avec la seule lumière du soleil renvoyée par l'insecte, une équipe mesure des insectes à distance avec
  un capteur à quatre quadrants.
- Un capteur optique et un apprentissage automatique reconnaissent le frelon asiatique parmi sept espèces dans 74,5 %
  des cas (résumé de l'article ; je n'ai pas vérifié à quelle distance).

**Ce qu'il faudrait.** Une cinquième caméra du même capteur que le kit (OV9281), branchée seule : 640 × 400 points à
309 images par seconde (143 en 1280 × 800). Un module seul : 26 à 42 $ chez Arducam.

**Pourquoi c'est un pari.**

- Personne ne l'a fait avec une petite caméra à cette distance, à ma connaissance.
- À 309 images par seconde on voit jusqu'à 154 Hz. Le frelon bat vers 100-120 Hz (étude citée dans
  `ETUDE_STATION_RUCHER.md`, § 7) ; une abeille à 200 Hz y apparaît à 109 Hz. La fréquence seule ne trie donc pas ;
  la taille, oui.
- La part de lumière qui bat, pour un frelon plus petit qu'un point d'image, est inconnue.

**Essai sur table, avant tout achat pour la station** : une lame qui vibre à 110 Hz devant une haie, à 20 puis 60 m.
Critère : elle ressort là où la simple différence d'images ne la voit pas.

## 6. Un seul modem

Si le rucher a déjà un module central avec modem 4G, carte SIM et panneau (des balances de ruches, par exemple), la
station peut lui confier ses alertes au lieu d'avoir les siens. Elle envoie 4 à 12 Mo par mois (dossier § 5.3) : la
liaison entre les deux peut être lente. À décider selon l'avancement de chacun des deux appareils.

## 7. Regardé et laissé de côté

- **Étiquette RFID passive collée sur le frelon** : elle ne se lit que de très près, il faudrait faire passer le frelon
  dans un tunnel. Le chrono par caméra fait le même travail.
- **Mesure de distance par la radio du tag** (Bluetooth 6, ultra large bande) : des échanges radio longs, que la pile
  du tag ne fournit pas (`ETUDE_RADIO_TAG.md`, § 1).
- **Second mât, réseau de récepteurs fixes** : écartés par le propriétaire.
- **Micro, radar, lidar, caméra thermique, caméra à événements** : déjà traités (`ETUDE_STATION_RUCHER.md`, § 7).
- **Nouveautés du commerce** : rien trouvé pour une station. Ce qui se vend ou se publie reste la balise radio, les
  jumelles thermiques et le marquage à la peinture.

## Refaire le calcul

```
cd appli
npx tsx scripts/sim_chrono_sans_marque.ts 300
HYP='{"vu":0.75}' npx tsx scripts/sim_chrono_sans_marque.ts 300     # une autre hypothèse
SEUIL=1.5 npx tsx scripts/sim_chrono_sans_marque.ts 300              # seuil de confiance plus dur
```

## Sources

- Capteur OV9281, cadences sur Raspberry Pi : https://www.arducam.com/blog/?p=24276 ; prix des modules seuls :
  https://www.arducam.com/blog/?p=89062 et
  https://www.arducam.com/product/arducam-ov9281-1mp-global-shutter-noir-mono-mipi-camera-with-130deg-m12-mount-for-raspberry-pi/
- Abeilles repérées dans un décor encombré par la modulation du battement d'ailes (laser) :
  https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/7511624 ; lidar à modulation de battement d'ailes
  (Tauc et al., 2019) : https://par.nsf.gov/servlets/purl/10098492
- Mesure passive d'insectes à la lumière du soleil (université de Lund, 2018) :
  https://animalbiotelemetry.biomedcentral.com/track/pdf/10.1186/s40317-018-0151-5
- Capteur optique et apprentissage automatique, *Vespa velutina* parmi sept espèces : https://www.pubmed.gov/36416795/
- Reconnaissance d'individus sans marque : bourdons, https://doaj.org/article/0ef33909a20a49778ae16c325901e061 ;
  abeilles d'après l'abdomen, https://dx.doi.org/10.5220/0010843100003124
- Ce qui se vend ou se publie sur la recherche des nids (balises radio, jumelles thermiques, marquage) :
  https://www.reussir.fr/apiculture/frelon-asiatique-une-puce-radio-pour-retrouver-les-nids-une-piste-prometteuse ;
  https://www.blick.ch/fr/monde/france/frelon-il-cree-une-technique-pour-tuer-le-frelon-asiatique-id21417353.html
