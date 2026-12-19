# Lanterne du toit

Coque imprimée qui abrite la carte chef et son accu 18650, les 4 cartes voie et leurs 4 antennes directives 2,4 GHz
(panneau 87 × 56 × 7 mm sur rotule, SMA mâle, mesuré le 19 décembre), posée sur le toit de la voiture par 4 aimants.
Source : `lanterne.py` (CadQuery) ; `python3 lanterne.py` refait les contrôles, les STL, les STEP et les vues.

![Intérieur](lanterne_interieur.png)

| Fichier | Pièce | Impression |
|---|---|---|
| `socle.stl` | base : plots des voies, rails des antennes, colonnes du chef, rebord, bossages des vis, aimants | à plat |
| `cloche.stl` | parois et dessus, trou de LED, guide du poussoir, repères AV / DR / AR / GA, « AVANT » et flèche, détrompeur | déjà retournée : dessus sur le plateau |
| `poussoir.stl` | tige du bouton du chef | debout, collet sur le plateau |

PETG ou ASA (soleil), 3 périmètres, remplissage 15 à 20 %. Lanterne 225 × 225 × 114 mm (plateau de la H2C).

## Fournitures

- 16 vis M3 × 8 autotaraudeuses (voies), 4 vis M3 × 10 autotaraudeuses (chef), 8 vis M3 × 8 (cloche) ;
- 4 aimants gainés de caoutchouc Ø 43 × 5 mm, taraudés au centre, et 4 vis M4 × 8 à tête cylindrique ;
- 4 câbles JST PH 6 points droits d'environ 20 cm (voies → chef) ;
- une traversée USB-C étanche IP68 femelle-femelle à visser, filetage M20 (perçage 20,4 mm, paroi de 2,4 mm),
  avec son capuchon, et un câble USB-C mâle-mâle court (20 à 30 cm) vers le chef ;
- une antenne 2,4 GHz souple à prise IPEX pour le module du chef (voie omni), collée sous le dessus de la cloche.

## Montage

1. Voies à plat sur leurs plots, prise SMA vers l'extérieur ; l'identité (cavaliers J5) suit le côté : AV vers le
   repère du dessus, puis DR, AR, GA dans le sens des aiguilles d'une montre vu de dessus.
2. Visser chaque antenne sur sa voie, plier la rotule à 90° vers le haut, face marquée d'un rectangle vers
   l'extérieur, et glisser ses deux chants dans les rails : ce sont eux qui portent l'antenne, pas la prise SMA.
3. Câbles JST des voies vers J3 à J6 du chef, puis le chef sur ses 4 colonnes, accu et antenne GPS vers le haut.
4. Poussoir dans son guide, cloche posée sur le rebord, 8 vis sur les côtés. La nervure intérieure de la cloche
   (paroi AV) n'entre que dans l'encoche du rebord marquée « AV » sur le fond : la cloche ne se pose que dans un sens.
   Sur le toit : flèche et « AVANT » vers l'avant de la voiture ; chaque paroi porte le nom de sa voie.
5. Aimants dans leurs logements sous le socle (0,8 mm de profondeur), vissés depuis l'intérieur : la tête de vis se
   loge dans le lamage du bossage. Ne pas serrer au point d'écraser le caoutchouc.

Recharge de l'accu, à l'arrêt ou pendant la recherche : câble USB-C de la voiture sur la traversée de la paroi AR (le
chef fonctionne et recharge l'accu en même temps). Capuchon remis dès que le câble est retiré.

## Contrôles (`python3 lanterne.py --verifier`)

Voies écartées de 3 mm au moins, colonnes et antennes sans contact avec les voies, le chef ou entre elles, chef
au-dessus des voies et accu sous le plafond, socle, cloche et poussoir sans chevauchement, rotules libres.

Distance entre le bord de la carte voie et l'axe de la rotule, antenne vissée à fond (`SMA_ROTULE`) : 36 mm environ
mesurés le 19 décembre, 37,8 mm à l'essai du premier socle imprimé (trous des voies 1,8 mm trop vers l'antenne). Le
même essai a montré que les fiches JST branchées sur J3 butaient contre la voie voisine : voies éloignées du centre
(bord SMA à 64,5 mm), lanterne de 225 × 225 × 114 mm ; socle et cloche à réimprimer. Les rails laissent 1,2 mm de jeu de part et d'autre de l'antenne.

![Fermée](lanterne_fermee.png)

## Essai du premier jeu imprimé (19 décembre)

Premier socle et première cloche imprimés dans la version de 205 mm (commit `f8ce40b`, avant la PR #63) : voies vissées
malgré le décalage de 1,8 mm des trous, et fiches JST branchées sur J3 qui passent au-dessus de la voie voisine sans la
toucher. Ce jeu est en service ; la version de 225 mm de ce dossier sert pour une réimpression.
