# Station de rucher — dossier de fabrication

Le dessin complet de la station : mode d'emploi dans `docs/CONCEPTION_STATION.md`, achats dans
`docs/COMMANDE_STATION.md`. **Rien n'a encore été construit avec ces fichiers.**

| Dossier | Contenu |
|---|---|
| `plans/` | vue d'ensemble, élévations cotées, coupe de l'axe, pied et entraînement, portique, variante distributeur, plaques, pièces imprimées, câblage |
| `stl/`, `step/` | les 31 pièces à imprimer (ASA clair) |
| `dxf/` | les 8 plaques à usiner ; un calque par diamètre de perçage, calques `A_VERIFIER` à ne percer qu'après mesure |
| `NOMENCLATURE.md` | pièces à fabriquer : quantités, cotes, perçages, pose sur le plateau de l'imprimante |
| `bilan.json` | masses, inertie, efforts du vent et marges, collisions : sorti du modèle |
| `cao/` | sources paramétrées (CadQuery) : `parametres.py` porte toutes les cotes |

Avant d'usiner ou d'imprimer : mesurer les pièces du commerce listées au § 9 de la conception, corriger
`cao/parametres.py`, relancer les scripts (§ 12).

Unités : millimètres. Repère : origine au sol sur l'axe de rotation, Z vers le haut, X vers l'avant.
