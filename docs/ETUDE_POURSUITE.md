# Étude : poursuite au téléobjectif — la barre suit le frelon

Demande (5 décembre 2026) : développer le deuxième levier du dossier (`DOSSIER_STATION_RUCHER.md`, § 2, « Ce qui
améliorerait encore l'image ») : faire suivre le frelon par la barre, avec des focales plus longues.

**Réponse courte**

- **Ça se construit** pour 100 à 150 € (est.) : un axe de site en plus du plateau, deux objectifs de 25 mm sur les
  caméras du kit. En terrain dégagé le frelon est alors suivi jusqu'à 171-176 m au lieu de 88 m.
- **Mais la position du nid n'y gagne presque rien** : 22 m → 20-21 m d'erreur médiane pour un nid à 400 m, 11 m →
  8-9 m à 200 m, rien à 800 m ni derrière des arbres.
- **Pourquoi** : l'erreur qui reste vient de la distance (le chrono) et des détours du frelon, plus de l'image ; et
  l'horizon coupe le suivi vers 175 m.
- **Avis : ne pas la construire maintenant.** Garder seulement, dans le dessin de la tête, la place d'un axe de site :
  il rattrape des vols si les frelons volent plus haut que je ne le suppose. Décider après les premiers vrais vols.

Rien n'a été essayé sur du matériel ; tout vient de `appli/scripts/sim_poursuite.ts`.

## 1. Le principe

Dans le dossier, la barre est pointée vers le couloir de vol et ne bouge plus : le frelon traverse le champ des
longues focales (18° × 11° au 12 mm) et sort par le contraste, vers 90 m. Avec des focales plus longues le champ se
resserre (8,8° × 5,5° au 25 mm) : il faut que la barre suive.

```
   plateau (azimut, déjà prévu)  +  axe de site (nouveau)  →  le frelon reste au centre des longues focales
   grand champ : voit le départ, puis sert de repère (horizon, paysage) pour savoir où regarde la barre
```

## 2. Mécanique : l'axe de site

- **La barre tourne sur elle-même**, d'un bloc, dans deux paliers. Les quatre caméras bougent ensemble : leur
  parallélisme, qui fait la précision en profondeur, n'est pas touché. Incliner les caméras une par une le détruirait.
- **Course** : de −5° à +45°. La paire grand champ reste montée 13,5° plus haut que les longues focales.
- **Efforts** : l'inertie de la barre autour de son axe est de l'ordre de 0,003 kg·m², donc l'accélération ne coûte
  rien. Ce qui compte est le balourd : un boîtier de 1,2 kg décalé de 3 cm donne 0,35 N·m. Un petit moteur pas à pas à
  réducteur ou à vis sans fin suffit, et tient la position moteur coupé.
- **Électronique sur la barre**, pour que les quatre nappes des caméras ne plient pas à chaque mouvement. Seuls
  l'alimentation et le câble de la caméra d'appât passent l'articulation.
- **Savoir où regarde la barre** : un accéléromètre donne le site à 0,1° près à l'arrêt ; la paire grand champ, qui
  voit toujours l'horizon, donne l'azimut et le site image par image (1 point = 0,06°).

## 3. Optique

| Longues focales | Champ | Un point couvre | Frelon repéré jusqu'à (de dos à de profil) |
|---|---|---|---|
| 12 mm sur le kit (actuel) | 18,2° × 11,4° | 25 mm à 100 m | 69 à 118 m |
| **25 mm sur le kit** | 8,8° × 5,5° | 12 mm à 100 m | 144 à 246 m |
| 50 mm sur caméra Global Shutter | 5,8° × 4,3° | 7 mm à 100 m | 251 à 427 m |

- Les 25 mm existent en monture M12 (Arducam LN016, LN075), avec un porte-objectif de 13 mm environ. Mise au point
  réglée vers 50 m : nets de 26 m à l'infini à F2.
- Les 50 mm demandent deux caméras Global Shutter et deux prises de plus : hors de portée d'un seul Raspberry Pi 5.

## 4. Commande

- **Par recentrages, pas en continu.** Un frelon qui s'éloigne dérive lentement dans l'image. La barre reste immobile
  tant qu'il est dans les six dixièmes du champ, puis saute de 2 à 3° (0,3 s) et attend la fin des vibrations. Le fond
  reste fixe entre deux sauts : la détection du dossier marche telle quelle. Les images prises pendant un saut sont
  jetées.
- **Vitesses** : au-delà de 25 m, un frelon à 5 m/s en travers défile à 11 °/s au plus. Le plateau lent du dossier
  (60 °/s) suffit ; l'axe de site a besoin de 30 °/s.
- **Passage de relais** : la paire grand champ voit le départ ; les longues focales prennent le frelon vers 20 m.
- **Arrivées** : la barre attend dans l'axe du couloir, baissée vers l'horizon. Celles qui ne passent pas dans le
  champ étroit sont quand même vues à l'approche par la paire grand champ.

## 5. Ce que dit la simulation

`npx tsx scripts/sim_poursuite.ts 300 400` : 300 sites, un frelon marqué, 10 départs et 10 arrivées, même modèle de
vol et d'image que `sim_stereo.ts`. Erreur sur la position du nid (direction moyenne des vols et anneau du chrono,
passés dans l'estimation unique de l'appli) : médiane, et entre parenthèses la valeur tenue 8 fois sur 10.

| Cas | Barre fixe, 12 mm | Poursuite, 25 mm | Poursuite, 50 mm |
|---|---|---|---|
| Départs suivis jusqu'à (médiane) | 88 m | 171 m | 176 m ; 1 sur 4 au-delà de 224 m |
| Nid à 200 m | 11 m (16 m) | 9 m (14 m) | 9 m (14 m) |
| **Nid à 400 m** | **22 m (32 m)** | **21 m (32 m)** | **20 m (30 m)** |
| Nid à 800 m | 43 m (63 m) | 45 m (65 m) | 45 m (65 m) |
| 400 m, arbres jusqu'à 6° au-dessus de l'horizon | 21 m (33 m), suivi 62 m | 22 m (34 m), suivi 71 m | 22 m (34 m), suivi 71 m |
| 400 m, frelons deux fois plus réguliers | 17 m (25 m) | 16 m (25 m) | 15 m (24 m) |
| 400 m, horizon dégagé jusqu'à 0,5° | 21 m (32 m) | 20 m (31 m), suivi 182 m | 17 m (27 m), suivi 312 m |
| 400 m, vols entre 10 et 20 m de haut | 25 m (36 m), 12 vols suivis sur 20 | 20 m (31 m), 16 sur 20 | 18 m (27 m), 15 sur 20 |

La barre fixe de cette simulation donne 22 m à 400 m, contre 20 m dans `sim_stereo.ts` : le modèle est un peu
simplifié (30 images par seconde, étalonnage et anneau tirés au sort), l'écart entre colonnes reste comparable.

**Seconde méthode essayée, sans succès** : tirer le relèvement depuis le bout du suivi (position et cap du frelon à
150 m) plutôt que depuis l'appât. Elle ne fait pas mieux : 22 m (32 m) à 400 m avec le 25 mm. Elle ne gagne que si le
suivi arrive aux trois quarts du chemin : l'erreur en travers tombe alors de 12 m à 5 m, mais l'erreur totale reste
tenue par la distance. Elle reste dans le programme de simulation et n'entre pas dans l'appli.

## 6. Pourquoi si peu

- **L'erreur qui reste n'est plus dans l'image.** À 400 m, les 22 m se partagent entre 13 m en travers et autant en
  distance. En travers, c'est le détour commun à tous les vols d'un site (3° supposés : une haie, le relief) et
  l'écart d'un vol à l'autre (6°) ; voir le frelon deux fois plus loin n'y change presque rien. En distance, c'est le
  chrono du tag (4,5 %), que la poursuite n'améliore pas.
- **L'horizon coupe avant l'optique.** Un frelon qui vole à 8 m de haut passe sous 2,5° d'horizon à 174 m ; à 4 m de
  haut, à 82 m ; à 12 m, à 266 m. Derrière des arbres à 6°, tout s'arrête vers 70 m, quelle que soit la focale.

## 7. Quand elle vaudrait le coup

- **Horizon très dégagé ou vols hauts**, avec les 50 mm : le suivi atteint 300 m et l'erreur passe de 21-25 m à
  17-18 m. C'est le meilleur cas, et il demande deux caméras de plus.
- **Nid proche (200 m) en vue dégagée** : le suivi arrive presque au nid, l'erreur en travers passe de 6 m à 3-4 m. On
  peut aussi voir dans quel arbre le frelon disparaît, ce que la simulation ne compte pas.
- **Si les frelons volent plus haut que mes 4 à 12 m** : la barre fixe perd alors huit vols sur vingt, l'axe de site
  les rattrape (16 sur 20). C'est la seule raison de lui garder une place.

## 8. Ce qui améliore vraiment la position du nid

D'après le même partage de l'erreur :

- **Un deuxième emplacement de l'appât** : il croise les relèvements et annule le détour commun. `sim_stereo.ts` donne
  16 m (24 m) avec deux emplacements à 250 m l'un de l'autre, contre 20 m (33 m) avec un seul.
- **Une distance plus sûre** : plusieurs trajets chronométrés, plusieurs frelons tagués.
- **La recherche guidée du drone** pour les derniers mètres : 6 m en médiane dans `sim_recherche.ts`.

## 9. Décision proposée

| | |
|---|---|
| Maintenant | rien à commander ; dessiner la tête pour que la barre puisse un jour tourner sur elle-même (deux paliers, électronique sur la barre) |
| Première saison | mesurer la hauteur et la régularité des vrais vols, relancer `sim_poursuite.ts` avec ces valeurs |
| Ensuite, si les vols sont hauts ou le terrain très dégagé | axe de site (≈ 50 à 80 €, est.) et deux objectifs de 25 mm (≈ 30 à 70 €, est.) |

## Refaire les calculs

Depuis `appli/` : `npx tsx scripts/sim_poursuite.ts 300 400` (sites, distance du nid). Variantes citées :
`HYP='{"horizonDeg":6}'`, `HYP='{"horizonDeg":0.5}'`, `HYP='{"hauteur":[10,20]}'`,
`HYP='{"biaisVolDeg":3,"zigzagDeg":5,"biaisSiteDeg":1.5}'`. Les portées du § 3 viennent de `calc_station.ts`, § 10.
Les hypothèses sur le vol du frelon sont celles de `ETUDE_STEREO.md` (§ 9) : aucune n'est mesurée.
