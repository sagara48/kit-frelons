# Une parabole de 24 dBi sur le portatif

Écrit le 5 décembre 2026. Le pourquoi est dans `ETUDE_RADIO_TAG.md` (§ 2.3). Ce document dit ce que la parabole
apporte, ce que le firmware 1.9.0 du portatif change pour elle, et comment la monter.

## Réponse courte

- **Gain** : 14 dB de plus que l'antenne directive d'origine (10 dBi supposés). Portée × 2,7 dans les bois, × 3,6 en
  bocage, × 5 en vue dégagée, sans toucher aux tags.
- **Direction** : faisceau de 12° au lieu de 60°. Sur la simulation des essais, l'erreur médiane d'un tour passe de
  1,7° à 0,6°. Sur le terrain, la boussole du portatif limitera à quelques degrés.
- **Le firmware devait changer.** Le « tour sur place » ajustait un lobe de 60° : avec la parabole il se trompait de
  4° en médiane et de 13° une fois sur dix. Et à la limite de portée, là où la parabole sert, le tag n'est entendu que
  dans le faisceau : le tour était refusé comme « incomplet ». Le firmware 1.9.0 corrige les deux.
- **Rien n'est essayé sur du matériel** : le portatif n'est pas encore fabriqué. Le firmware 1.9.0 est compilé, ses
  calculs sont essayés sur ordinateur (`firmware/essais/essai_portatif.c`). Il est publié depuis le 9 décembre 2026
  (`portatif-v1.9.0`).
- Coût : 80 € la parabole, plus un câble et un pied (`COMMANDE_ESSAI_RADIO.md`).

## 1. Ce que change le firmware 1.9.0 du portatif

| | Avant (1.8.0) | 1.9.0 |
|---|---|---|
| Réglage de l'antenne | aucun | menu « Antenne : directive / parabole », gardé en mémoire |
| Calcul de la direction | lobe de 60° ajusté sur 36 cases de 10° | lobe de l'antenne choisie (60° ou 12°) ajusté sur chaque trame, avec son cap exact |
| Tag entendu dans une partie du tour seulement | « Tour incomplet » | tour valable dès que tous les caps ont été explorés |
| Durée maximale d'un tour | 60 s | 90 s (directive), 150 s (parabole) |
| Précision annoncée | 8 à 20° selon le contraste | parabole : 3 à 8° ; secteur : d'après sa largeur |

- Le réglage se change aussi par la commande `ant parabole` ou `ant directive`.
- Les réglages gardés par le portatif (étalonnages, code du kit) ne sont pas perdus à la mise à jour.
- L'appli n'a pas à changer : elle reçoit les mêmes lignes. Elle annonce au mieux ± 8° pour un tour, parabole ou non.
- Avec l'antenne d'origine, rien ne change quand le tag est entendu tout autour. À la limite de portée, le tour
  aboutit maintenant au lieu d'être refusé.

## 2. Ce que dit la simulation

200 tours par ligne, trame toutes les 500 ms dont 10 % perdues, 3 dB de variation d'une trame à l'autre, boussole à
± 2° sans biais (`firmware/essais/lancer.sh`).

| Situation | Erreur médiane | 9 tours sur 10 sous | Pire |
|---|---|---|---|
| Parabole, réglage « parabole », tour d'une minute | 0,6° | 1,6° | 3,7° |
| Parabole, ancien calcul (lobe de 60°) | 3,9° | 12,6° | 22° |
| Antenne d'origine, tour de 30 s | 1,7° | 4,4° | 6,9° |
| **Limite de portée**, parabole (tag entendu sur ± 10° seulement) | 0,8° | 2,2° | 5,6° |
| **Limite de portée**, antenne d'origine (entendu sur ± 50°) | 2,0° | 4,7° | 12° |

Limite de portée : le sommet du faisceau ne dépasse la sensibilité que de 8 dB, tout le reste du tour est muet. Les
200 tours aboutissent dans les deux cas.

Ce que la simulation ne contient pas : un biais de boussole (il s'ajoute tel quel à l'erreur), les reflets sur un
bâtiment ou une falaise, un tag qui se déplace pendant le tour.

## 3. Matériel et montage

- **Parabole en aluminium** de 90 × 70 cm, prise N femelle, support orientable pour mât fourni. Pas le modèle en acier :
  la boussole du portatif est sur sa carte.
- **Câble N mâle vers SMA mâle**, 1 m ou moins. Un câble de 5 mm (type H-155) perd environ un demi-décibel par mètre
  à 2,4 GHz ; un câble plus fin, deux à trois fois plus.
- **Un pied** avec un tube où serrer le support : pied de projecteur ou d'enceinte. Vérifier le diamètre accepté par
  le support à la réception de la parabole.
- **Le portatif** fixé sur la parabole, son axe aligné sur celui de la parabole : c'est sa boussole qui donne le cap.
  - À 30 cm au moins des pièces en acier (étrier, boulons, tête du pied).
  - Le plus à plat possible, comme en usage normal.
- Polarisation : la parabole se monte en horizontal ou en vertical. Le fil d'antenne du tag bouge avec le frelon :
  essayer les deux sens, garder celui qui donne le niveau le plus régulier.

## 4. Boussole

1. Étalonner la boussole **avant** de fixer le portatif : l'étalonnage demande de le tourner dans tous les sens, ce
   qui est impossible avec 90 cm de grille au bout.
2. Une fois monté, viser un repère dont on connaît la direction (clocher, pylône, relevé sur la carte). L'écart lu est
   le biais du montage. Au-delà de 3 à 4°, éloigner le portatif de l'acier et recommencer.
3. Refaire le contrôle à chaque nouveau montage.

## 5. Faire un tour

1. Menu du portatif → « Antenne : directive / parabole » → « parabole ».
2. Choisir le tag, lancer le tour.
3. Tourner **très lentement : un tour par minute**. À 2 trames par seconde, le faisceau de 12° n'en reçoit que quatre
   à chaque passage. Si l'ordre passe, mettre le tag en mode recherche : il envoie alors deux fois plus de trames
   (tag au firmware 6).
4. Aller au bout du tour complet, même si le tag n'est entendu que quelques secondes. Le tour s'arrête de lui-même.
5. Si le terrain monte ou descend fort vers le tag : le faisceau fait aussi 12° en hauteur. Refaire un tour en
   inclinant la parabole de 5 à 10°.

De près (moins de 100 à 200 m), la parabole n'apporte rien : reprendre l'antenne d'origine et remettre le réglage sur
« directive ».

## 6. Avec la radio logicielle

La même parabole se branche sur la radio logicielle de l'essai à bande étroite (`ESSAI_BANDE_ETROITE.md`), par le même
câble. Les deux gains s'ajoutent : 14 dB d'antenne et 19 dB d'écoute, soit 33 dB sur le calcul. C'est le montage qui
porte le plus loin, pour un point d'écoute fixe.

## 7. Limites

- Le portatif n'existe pas encore : rien de ce document n'est mesuré.
- 10 dBi pour l'antenne d'origine est une supposition tirée de ses 60° d'ouverture. Le gain réel de la parabole sur
  elle se mesurera en lisant le niveau d'un même tag avec l'une puis l'autre.
- L'ouverture réelle du faisceau (12° d'après le vendeur, dans un seul plan) se lira sur les premiers tours. Elle se
  change en une ligne dans `firmware/rx_v2/src/tour.c`.
- La parabole est encombrante et prend le vent : elle sert en point fixe, pas en marchant.
- Elle ne remplace ni le toit de la voiture (quatre directions en roulant) ni la nacelle du drone (la hauteur).
