# Améliorations possibles, élément par élément

Écrit le 8 décembre 2026, à la demande : « as-tu des améliorations sur les différents éléments : toit, portatif, appli… ».
Revue faite sur le dépôt (cuivre des cartes, firmwares, appli, études). **Rien n'a encore tourné sur le vrai matériel** :
les propositions sont donc classées par le moment où elles peuvent se faire, pas par envie de fonctions en plus.

## Réponse courte

1. **Avant de lancer les cartes** : corriger l'USB-C dans le cuivre (deux petits ponts) sur le toit chef, le dos de
   l'écran et, s'il est encore temps, le portatif. La charge marche alors avec un câble USB-C → USB-C dans les deux sens.
2. **Pour ne pas dépendre des tags** : un émetteur d'essai, sur la cinquième carte voie. Il envoie les mêmes trames
   qu'un tag, à une puissance connue, sur une alimentation ordinaire. Toit, portatif et appli peuvent être essayés et
   la portée mesurée dès l'arrivée des cartes, que les tags tiennent ou non sur leur pile.
3. **Portatif** : son GPS reste alimenté quand il est éteint ; à traiter par le firmware si le module accepte une
   mise en veille par commande, sinon par un interrupteur à la prochaine révision.
4. **Appli** : l'autonomie des tags y est estimée à 49 heures, le calcul en donne 10 à 30. À corriger avant la
   première sortie. Pour le reste, ne plus rien ajouter avant un premier essai réel.
5. **Portée**, qui reste la limite : la parabole du portatif (≈ 80 €, firmware prêt) puis l'écoute à bande étroite
   (≈ 240 à 280 € de radio logicielle, essai à faire). Rien de nouveau à ajouter aux études.
6. **Corrigé ce jour dans la documentation** : l'identité des voies se règle par des cavaliers, pas par des soudures.

## 1. Tant que les cartes ne sont pas lancées : l'USB-C

Constat (`materiel/BROCHAGE.md`, « USB-C ») : sur le connecteur à 16 broches, les résistances sont sur les pastilles 2
et 7. Une seule des deux est une broche CC ; l'autre broche CC (pastille 1 ou 8 selon le sens de lecture) est en l'air.
Avec un câble USB-A → USB-C rien ne se voit. Avec un chargeur USB-C → USB-C, le 5 V n'arrive que dans un sens de la fiche.

Correction possible sans toucher aux pastilles : deux ponts de cuivre, entre les pastilles 1 et 2 et entre les pastilles
7 et 8 (voisines, au pas de 0,5 mm). Chaque broche CC est alors reliée à une résistance, quel que soit le sens. Relevé du
8 décembre dans le cuivre des trois cartes : pastilles 1 et 8 sans aucune liaison, résistances sur 2 et 7, partout.

| Carte | Connecteur | Ce que la correction change |
|---|---|---|
| Portatif | J1 (charge) | charge par un chargeur USB-C dans les deux sens ; c'est la carte où le défaut gênera le plus |
| Toit chef | J1 (alimentation et charge) | même chose |
| Dos de l'écran | J1 (charge) et J2 (sortie vers l'écran, 22 kΩ) | charge dans les deux sens ; l'écran voit les 1,5 A annoncés dans les deux sens |

À la différence des boutons, il s'agit d'ajouter du cuivre : mêmes contrôles (liaisons, écarts, second lecteur Gerber),
et un fichier de plus à faire remplacer par PCBWay. À décider carte par carte, selon l'avancement de la commande.

## 2. Toit (chef et voies)

- **Identité des voies : des cavaliers.** Les cartes commandées portent un connecteur J5 à 2 × 3 broches à la place des
  ponts de soudure du script d'origine : un cavalier de 2,54 mm par bit à 0, rien à souder. Il en faut 8 (3 pour AV,
  2 pour DR, 2 pour AR, 1 pour GA), non fournis avec les cartes. Documentation corrigée (`MISE_EN_ROUTE.md`,
  `BROCHAGE.md`, `protocoles/radio_et_bus.md`, `firmware/README_nrf.md`).
- **Émetteur d'essai sur la cinquième voie.** Cinq cartes voie sont commandées, quatre servent. Un firmware pour la
  cinquième enverrait les trames d'un tag (un numéro réservé, la puissance au choix) par la prise d'antenne du module,
  sans passer par le préampli. Usages : vérifier la chaîne toit → appli et portatif → appli sans tag ; mesurer la portée
  réelle et le diagramme des antennes à puissance connue ; étalonner. Il reste à l'alimenter par son connecteur de bus
  (5 V) : un câble à faire. À écrire.
- **Cap à l'arrêt.** Le firmware du chef sait déjà suivre un gyroscope (MPU-6050 ou LSM6DS3) posé sur le bus des voies
  (`firmware/README_nrf.md`, « Toit : fonctions ajoutées ») ; sans lui, le cap n'existe qu'en roulant. Il manque le
  module (quelques euros) et son câble. À faire après les premiers essais, si les relèvements à l'arrêt comptent.
- **Hauteur** : un mât pour les longues écoutes, seulement si les essais montrent que le sol est la limite
  (`ETUDE_RADIO_TAG.md`, § 2.4).

## 3. Portatif

- **USB-C** : voir § 1.
- **GPS alimenté portatif éteint** (`firmware/README_nrf.md`) : la carte n'a pas de commande d'alimentation du GPS, et
  le firmware ne lui envoie rien avant de s'éteindre. L'accu se vide donc entre deux sorties s'il reste en place.
  Trois réponses, de la moins chère à la plus sûre : sortir l'accu (aujourd'hui) ; mettre le GPS en veille par une
  commande avant l'extinction, si la fiche du module le permet (à lire, non vérifié) ; un transistor sur son
  alimentation à la prochaine révision, comme sur la nacelle.
- **Parabole de 24 dBi** (`PARABOLE_PORTATIF.md`) : ≈ 80 €, portée multipliée par 2,7 à 5 d'après la simulation. Le
  firmware 1.9.0 qui va avec est compilé, pas publié : à publier après un premier essai du portatif.
- **Prises d'antenne** : l'antenne va sur J7 (U.FL) et le module sur J8 (SMA), à l'inverse de la sérigraphie
  (`BROCHAGE.md`). Deux rallonges à prévoir : U.FL → SMA de traversée, IPEX → SMA mâle.
- **À la première mise sous tension** : axes de la boussole, type de l'écran (`firmware/README_nrf.md`).

## 4. Tags

- **Ne pas programmer le firmware 5.0.1 en série** : il demande à la pile plus qu'elle ne peut donner
  (`ETUDE_RADIO_TAG.md`, § 1). Mettre le firmware d'essai (`firmware/tag_essai`) sur les premiers tags.
- **Premier essai à faire** : alimentation de 3,0 V avec 560 à 620 Ω en série, tag sans pile, et regarder si son
  compteur de trames repart de zéro (§ 1.6 de l'étude).
- **Ordres au tag** (recherche, extinction) : à refaire avec une écoute très courte, une fois les premières mesures
  faites. En attendant, l'extinction peut se commander par un geste sur le chargeur.
- **Tag V5** : câbler le convertisseur de la puce (deux inductances), autonomie doublée.

## 5. Appli

- **Autonomie des tags** : `src/calc/autonomie.ts` compte 22 µC par trame et annonce 49 heures ; l'étude en compte 32
  et donne 10 à 30 heures selon la puissance. L'appli promet donc trop, y compris dans « tags à recharger ». À aligner
  sur le calcul dès maintenant, puis sur la mesure.
- **Premier essai réel** : Bluetooth avec le toit et le portatif, mise à jour par Bluetooth, boussole et GPS du
  téléphone n'ont jamais tourné sur le matériel (`appli/LISEZMOI.md`). Le banc d'essai et le journal de mise au point
  sont faits pour cette séance. Aucune fonction nouvelle avant elle : c'est elle qui dira quoi corriger.
- **Émetteur d'essai** (§ 2) : à reconnaître comme un tag d'essai, hors carnet et hors bilan.
- **Menus** : l'appli a une cinquantaine d'écrans. Si certains ne servent pas (bilan pour le GDSA, registre, partage
  entre téléphones), les masquer par un réglage allégerait l'usage sur le terrain. À décider après une saison.

## 6. Écran de la voiture, dos de l'écran, nacelle, chargeur

- **Écran de la voiture** (firmware 3.3.0) : rien à proposer avant les essais.
- **Dos de l'écran** : USB-C, voir § 1.
- **Nacelle** : fichiers d'origine, bouton à contrôler à la réception (`BROCHAGE.md`, « Boutons TS-1102S »).
- **Chargeur** : une place vide et une pile pleine donnent la même tension ; il ne voit pas qu'on retire un tag plein
  (`firmware/README_nrf.md`). Sans gravité.

## 7. Pour une prochaine révision des cartes

Déjà dessiné (`BROCHAGE.md`, « Empreintes corrigées pour les prochaines révisions ») : USB-C, bouton, repères de sens
des LED et des diodes. À ajouter à cette liste :

- portatif : commande d'alimentation du GPS ; prises d'antenne dans l'ordre de la sérigraphie ; boutons moins serrés
  (0,4 mm entre les pattes de deux boutons voisins) ;
- toit chef : gyroscope sur la carte ;
- toutes : pastilles des boutons au bon écartement (elles sont trop rentrées de 0,9 mm).

## 8. Ce qui n'est pas proposé

Aucune fonction nouvelle sur l'appli, l'écran ou le portatif : tout le cahier des charges est écrit, rien n'est essayé.
Rien sur les caméras et la station avant la première saison (`ETUDE_RADIO_TAG.md`, § 5).
