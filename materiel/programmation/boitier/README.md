# Boîtier de la platine de programmation

Trois pièces à imprimer, pour les cartes rev2, rev2.1 et rev3 (même contour, mêmes trous, mêmes pointes).
**Pas encore imprimé.**

| Fichier | Contenu |
|---|---|
| `fond.stl`, `fond.step` | fond : la carte repose sur quatre colonnes et sur un appui sous les pointes |
| `couvercle.stl`, `couvercle.step` | couvercle pour la carte rev2.2 (nappe J-Link sur J2), retourné pour l'impression |
| `couvercle_rev2.stl`, `couvercle_rev2.step` | couvercle pour la carte rev2 livrée (J2 en miroir) : fente pour la barrette de programmation |
| `presse_tag.stl`, `presse_tag.step` | poussoir qui appuie le tag sur les pointes, tenu par un élastique |
| `essai_nappe.stl` | plaque d'essai de 1,4 mm avec la seule ouverture de la nappe : ajustement et sens de la fiche |
| `etrier.stl`, `etrier.step` | étrier d'appui glissé sur le boîtier, qui tient le poussoir (imprimé couché sur le flanc) |
| `boitier.png`, `boitier_rev2.png`, `etrier_coupe.png` | plans vus de dessus, coupe avec l'étrier |
| `boitier_3d_eclate.png`, `boitier_3d_monte.png` | vues 3D, éclatée et montée (`vues_3d.py`) |
| `boitier.py` | source paramétrée (CadQuery) et contrôles |

![plan](boitier.png)

Boîtier 50 × 34 × 11,6 mm. Le couvercle porte :
- **le sens du tag** : « PILE » et un cercle gravés à droite du puits. Le tag se pose face aux pointes, sa pile de ce
  côté. Il n'y a pas de butée mécanique contre un tag tourné d'un demi-tour : sous la pile retournée, la face du tag
  n'a nulle part 0,65 mm libres entre ses composants pour y loger un plot ;
- **un rebord d'appui** dans le puits, à 3,0 mm de la carte : le tag repose dessus par le bord de sa face, ce qui fixe
  l'enfoncement des pointes à 0,5 mm quel que soit l'effort. Le rebord est ouvert sous la pile et le long des pointes ;
- un **puits à la forme du tag** (15,9 × 8,3 mm, entrée chanfreinée) au-dessus des pointes. Le tag s'y pose face
  contre les pointes, batterie du côté droit ; le jeu de 0,15 mm le garde à 0,21 mm au plus de sa place, et ses
  pastilles font 0,9 mm. Une encoche sur le bord permet de le reprendre ;
- l'ouverture de la nappe J-Link au-dessus de J2, avec un triangle gravé sous l'ouverture, pointé sur la broche 1 (rev2.2) et « fil rouge = 1 » :
  le fil rouge de la nappe va du côté du triangle (broche 1 = VTref). L'ouverture est ajustée à la fiche mesurée
  (11 × 3 mm, ergot de 2 × 1 mm) avec une encoche pour l'ergot côté pointes : la fiche n'entre que dans un sens.
  **Sens de l'ergot encore à confirmer** : poser `essai_nappe.stl` sur J2, brancher la nappe et lire VTref dans
  J-Link Commander (environ 3,0 V). Si elle ne passe que dans le mauvais sens, mettre `ERGOT` à +1 dans le script ; le passage de la fiche USB-C, un trou pour la LED ;
- un trou de 1,8 mm sur chaque point de mesure (DIO, CLK, GND, 3V1, gravés à côté) pour la pointe du multimètre.

## Carte rev2 livrée : programmer par les points de mesure

Sur la rev2 (et la rev2.1), J2 est câblé en miroir (`materiel/BROCHAGE.md`) : la nappe ne peut pas s'y brancher.
Souder une barrette mâle 1 × 4 au pas de 2,54 mm (corps de 2,5 mm, broches de 6 mm au-dessus) dans les points de
mesure. Avec `couvercle_rev2.stl`, son corps reste sous le couvercle et ses broches sortent de 3,5 mm par quatre trous
de 1,2 mm : les fiches Dupont se branchent dessus, et le puits du tag garde ses quatre bords. Relier à l'adaptateur
Adafruit ADA2743 d'après les noms imprimés : 3V1 → VTref, DIO → SWDIO, GND → GND, CLK → SWCLK.

## Programmer sans tenir le tag

1. Poser le tag dans le puits, face aux pointes, pile du côté de la gravure « PILE ». Les quatre bords du puits le
   calent à 0,2 mm près ; il repose sur le rebord, qui fixe l'enfoncement des pointes à 0,5 mm.
2. Poser le poussoir dans le puits (sens indifférent).
3. Glisser l'étrier (`etrier.stl`) depuis le bout droit du boîtier : sa semelle passe sous le fond, dans la gorge, et
   son bras du haut monte sur le poussoir par son biseau et se loge dans sa gorge. Il appuie avec 0,6 mm de
   précontrainte ; le rebord arrête le tag, serrer plus ne l'enfonce pas davantage (`etrier_coupe.png`).
4. Programmer, retirer l'étrier puis le poussoir. Un élastique de bureau de 4 mm dans les mêmes gorges fait le même
   travail.

## Impression et montage

- PLA ou PETG, buse 0,4, couches de 0,2 mm, sans support : couvercle posé sur son dessus, poussoir sur sa tête, étrier couché sur son flanc (PETG de préférence, il
  travaille en ressort).
- Quatre vis M2 × 10 autotaraudeuses pour plastique, tête cylindrique : elles traversent le couvercle et la carte
  et se vissent dans les colonnes du fond. Le cinquième trou de la carte reste libre.
- Si le tag force dans le puits, passer une lime fine ; s'il flotte, augmenter `JEU_TAG` vers le bas dans le script.

## À mesurer avant d'imprimer

Les cotes viennent des Gerber ; trois sont supposées, à corriger dans `boitier.py` si besoin :
- épaisseur de la carte : 1,6 mm (`EP_CARTE`) ;
- hauteur des composants sous le couvercle : 3,6 mm de place (`SUR_CARTE`) ; J2 passe par son ouverture ;
- tag posé libre sur les pointes à 3,7 mm de la carte, soit 1,3 mm sous le dessus du couvercle. Pointes achetées
  (QUARKZMAN, 3,5 mm) : corps Ø 1,5 × 1,5 mm, piston Ø 0,9 mm sorti de 2 mm ; la hauteur est donc confirmée, seule la
  course n'est pas donnée (moins de 2 mm). Tag enfoncé, il descend d'autant : appuyer du doigt ou avec une gomme de crayon.

```
python3 boitier.py              # contrôles, STL, STEP et plan
python3 boitier.py --verifier   # contrôles seuls
```

Contrôles faits par le script : aucune pièce ne touche la carte ni l'autre pièce, aucun composant n'est touché par le
couvercle, les quatre pointes et le tag sont libres sur toute la hauteur, les points de mesure sont accessibles, la
vis ne traverse pas le fond.
