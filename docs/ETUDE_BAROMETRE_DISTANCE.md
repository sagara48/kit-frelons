# Étude : baromètre dans le tag, distance mesurée par la radio

Question (5 décembre 2026) : ces deux idées sont-elles faisables **avec les cartes actuelles** ?
Réponse courte : le baromètre non (il faut un tag V5) ; la distance radio pas avec la bibliothèque de Nordic, mais
peut-être avec un développement radio propre, à mettre au point sur table. Rien ici n'a été essayé.

## 1. Baromètre dans le tag

### Sur le tag V4.2 : non

- La carte fait 15,6 × 8 mm, 2 couches, 0,2 mm, puce WLCSP au pas de 0,35 mm : aucune empreinte libre.
- Seules deux broches du nRF52820 sont routées (`materiel/BROCHAGE.md`) : P0.00 (capteur de lumière) et P0.01
  (contact du chargeur). Les pastilles SWDIO / SWDCLK ne sont pas des entrées-sorties. Un baromètre demande deux
  broches (bus I2C) : les prendre supprimerait le bit « dans le noir » et la détection du chargeur.
- Un montage en fil volant sur une carte de 0,2 mm portée par un frelon n'est pas sérieux.

### Sur un tag V5 : oui, à étudier

- Puces candidates (2 × 2 × 0,75 mm, une dizaine de milligrammes, bus I2C, quelques microampères à une mesure par
  seconde) : Bosch BMP390 ou BMP581, ST LPS22HB, Infineon DPS368. Valeurs à reprendre dans les fiches techniques.
- Il faut : sortir deux billes de plus du WLCSP en 2 couches (le point dur du routage), 2 octets de plus dans la trame
  (pression), donc tag, récepteurs et appli à faire évoluer ensemble.

### Ce que ça apporterait vraiment (révisé)

- La pression varie avec la météo (1 hPa ≈ 8,5 m, plusieurs hPa par jour) : il faut une référence au même instant.
  Le téléphone a le plus souvent un baromètre ; le toit ou le portatif pourraient en porter un.
- On obtient l'altitude **du nid**, pas celle du sol : le nid est entre 0 et 30 m au-dessus du sol. Croisée avec le
  relief, elle donne donc une **bande**, pas une ligne : sur une pente de 20 %, 30 m de hauteur font 150 m de large.
  Utile comme a priori (comme le terrain d'OpenStreetMap), pas comme point. L'idée « une courbe de niveau, un
  relèvement, un point » était trop optimiste.
- Le vrai gain est pour le **drone** : il connaît sa propre altitude ; si celle du nid est connue, l'inconnue
  « hauteur du nid » disparaît de la recherche (`calc/recherche.ts` : 7 hauteurs supposées aujourd'hui), ce qui est
  justement le cas difficile (nid bas).
- En prime : hauteur de vol du frelon, et une deuxième preuve « au nid » (altitude stable).

## 2. Distance mesurée par la radio (au lieu du niveau reçu)

### Avec la bibliothèque de Nordic : non pour le tag

- `nrfxlib/nrf_dm` (nRF Connect SDK v3.1.0, celui du dépôt) est livrée compilée pour nRF52832, nRF52833, nRF52840 et
  nRF5340 seulement, en calcul flottant matériel. Le tag est un **nRF52820**, absent de la liste et sans unité de calcul
  flottant. Les récepteurs (nRF52840) sont compatibles, pas le tag : or la mesure se fait à deux.

### Avec un développement propre, sur les cartes actuelles : possible sur le papier

- Principe (temps d'aller-retour) : le récepteur envoie un paquet, le tag répond après un délai fixe, le récepteur
  chronomètre. Aucun composant à ajouter, des deux côtés.
- Précision : l'horloge de la radio compte par pas de 62,5 ns, soit 9 m par mesure ; il faut en moyenner une centaine
  pour espérer quelques mètres. Les trajets multiples dans le feuillage allongent la mesure (erreur toujours du même
  côté, contrairement au niveau reçu).
- Portée : celle du format court (pas de longue portée). Suffisant pour le drone à moins de 150 m, pas pour la voiture.
- Pile du tag : il doit écouter puis répondre, environ 0,5 mC par mesure (estimation). À la demande seulement : 10 min
  à une mesure par seconde ≈ 300 mC, soit 8 % d'une pile de 1 mAh.
- Difficulté : pilotage direct de la radio à côté du Bluetooth (créneaux MPSL), délai de retournement tenu à la
  fraction de microseconde, étalonnage du délai fixe. Mise au point sur table avec un tag, un récepteur et un mètre
  ruban ; impossible à valider par les essais sur ordinateur.
- Ce que ça changerait : trois ou quatre distances prises par le drone donnent le nid et sa hauteur presque
  directement, au lieu d'une carte de probabilité nourrie par des niveaux bruités.

## Avis

- Rien à lancer sur les cartes actuelles sans matériel sur la table.
- Distance radio : un essai de faisabilité sur table (deux cartes, 1 à 30 m, à vue) dirait en une journée si la
  précision vaut l'effort. C'est la seule des deux pistes qui ne demande pas de nouvelle carte.
- Baromètre : à mettre au cahier des charges d'un tag V5, pour le drone surtout.
