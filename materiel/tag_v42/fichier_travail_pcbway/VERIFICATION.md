# Fichier de travail PCBWay W1173826AS3FR21 (tag V4.2, panneau de 9) — vérifié le 4 décembre 2026

Comparaison couche par couche avec `../gerber/` (`materiel/outils/comparer_fichier_travail.py`, rendu à 25 µm) :

| Couche | Résultat |
|---|---|
| Contour (ko) | identique |
| Cuivre dessus / dessous (tl, bl) | identiques aux retouches de fabrication près ; mêmes îles de cuivre, **aucune fusion** (pas de court-circuit) ; seuls retraits : 6 disques de 1 mm situés dans les zones fraisées du cadre (enlevés au fraisage de toute façon) |
| Compensation de gravure | pastilles et pistes élargies d'environ 0,025 mm par bord (billes de U1 : 0,22 → 0,27 mm dans le fichier), écart mini 0,087 mm dans le fichier (0,136 mm chez nous) : normal, retrouvé après gravure |
| Vernis (ts, bs) | ouvertures de U1 resserrées (0,31 → 0,27 mm) pour garder un pont de vernis entre billes ; vernis ouvert en plus sur les zones fraisées et les trous du cadre : sans effet |
| Pâte (tp) | identique |
| Sérigraphie (to) | rognée sur les pastilles ; point A1 de U1 et point broche 1 de X1 présents ; numéro de commande ajouté sur le cadre |
| Perçages | 207 vias de 0,2 mm aux mêmes places (écart ≤ 0,035 mm) ; 4 trous de 2,0 mm passés à 2,05 mm (compensation) |

Conclusion : conforme, bon pour fabrication.
