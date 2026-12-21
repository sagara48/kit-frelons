# Boîtier de la nacelle du drone

Boîtier imprimé pour la carte `nacelle_drone` V1.1 (92 × 52 mm), sa batterie LiPo 503035 (500 mAh) et ses trois
antennes, à sangler sous le Phantom 4. Source : `boitier.py` (CadQuery) ; `python3 boitier.py` refait les contrôles,
les STL, les STEP et les vues.

![Boîtier monté](boitier_monte.png)

| Fichier | Pièce | Impression |
|---|---|---|
| `fond.stl` | fond : plots de la carte, ouverture USB-C, encoche de l'antenne LoRa, trois patins à gorge en V | à plat sur ses patins (gorge à 45°, sans support) |
| `couvercle.stl` | couvercle : colonnes, guide du poussoir, trou de la LED, logement GPS | déjà retourné : dessus sur le plateau |
| `poussoir.stl` | tige du bouton SW1, retenue par son collet sous le couvercle | debout, collet sur le plateau |
| `capot.stl` | plaque de dessus vissée, avec dôme qui protège l'antenne GPS | à plat, dôme vers le haut, sans support |

PETG (ou ASA), couches de 0,2 mm, 3 périmètres, remplissage 20 %. Fond : supports arborescents sur le plateau
seulement, sous le fond autour des patins (pas dans les gorges ni les tunnels). Couvercle et poussoir sans support. Boîtier 97 × 57 × 30,5 mm avec les patins, environ
46 g imprimé plein (moins avec 20 % de remplissage).

## Fournitures

- 6 vis M2,5 × 12 autotaraudeuses, tête cylindrique : 3 pour le couvercle (tête enfoncée dans un lamage), 3 pour le
  capot (dans les bossages sous le couvercle) ;
- adhésif double face mousse pour la batterie ;
- 2 sangles auto-agrippantes de 20 mm (les gorges font 22 mm) ;
- 3 colliers de serrage de 3,6 mm au plus (sécurité).

## Montage

1. Brancher les câbles : IPEX de l'E73 → J1 (antenne Bluetooth gravée sous la carte), antenne GPS → J2, antenne
   LoRa (ressort) → IPEX de l'E22. Ne jamais allumer la nacelle sans l'antenne LoRa.
2. Coller la batterie à plat **sur les modules E73 et E22** (X 47 à 83, Y 22 à 52) avec une mousse double face de
   2 mm, câbles U.FL et antenne LoRa passés dessous ; fils vers les pastilles de batterie.
3. Poser la carte dans le fond, USB-C face à son ouverture ; coucher l'antenne LoRa le long du grand côté
   (Y ≈ 20 mm), son bout dans l'encoche du petit côté opposé à l'USB-C.
4. Passer la fiche GPS par la fente du logement, coller l'antenne GPS dans son logement, face céramique vers le haut.
5. Poser le couvercle (la lèvre se loge dans le fond), visser les trois vis : elles pincent la carte entre les
   colonnes du couvercle et les plots du fond.
6. Poser le capot sur le couvercle, dôme sur l'antenne GPS, et le visser (3 vis) ; il cache les vis du couvercle.
   Le poussoir imprimé (collet sous le couvercle) dépasse de 1 mm du capot : appui court = mode balise, 3 s = extinction ; la LED se voit par
   le petit trou.

## Sous le drone

- Le **fond** regarde le sol : c'est de ce côté que l'antenne Bluetooth gravée écoute les tags. Rien de métallique
  dessous (pas de boucle de sangle métallique sous la zone X 3 à 41).
- Le boîtier se couche **sur** le tube horizontal d'un patin, moitié arrière, USB-C vers l'avant : le tube entre dans
  la gorge en V des trois patins (tubes de Ø 5,4 à 18 mm) et dépasse dessous, donc le drone se pose toujours sur ses
  tubes.
- Les sangles passent dans les deux gorges qui font le tour du boîtier et sous le tube.
- Sécurité : un collier de serrage par patin, passé dans le tunnel au-dessus de la gorge puis autour du tube. Si les
  sangles lâchent, les colliers retiennent le boîtier.
- Recalibrer la boussole du drone une fois la nacelle montée.
- L'antenne GPS est sur le couvercle, donc tournée vers le ventre du drone : vérifier dehors que le GPS trouve sa
  position (`fix=1`). Sinon, la déporter sur le dessus du drone avec une rallonge U.FL.
- Éloigner le bout de l'antenne LoRa des pieds du drone.

## Contrôles (`python3 boitier.py --verifier`)

Fond et couvercle sans chevauchement, carte logée sans contact, colonnes et plots loin des composants (dessus et
dessous), collet du poussoir libre sous le couvercle, vis de 12 mm en prise sur 5 mm, batterie sous le couvercle, rien sous l'antenne gravée, logement GPS de 25,5 mm au moins, têtes de
vis hors du logement et des gorges.

À mesurer avant d'imprimer : épaisseur de la carte (1,6 supposé), largeur des sangles (20 mm), diamètre du ressort
de l'antenne LoRa (moins de 6 mm), épaisseur de l'antenne GPS.

![Vue éclatée](boitier_eclate.png)

![Dessous : patins sur le tube](boitier_dessous.png)
