# Balise d'appât — dossier de fabrication

La station reprise de zéro : un pot à mèche, une caméra d'appât, un œil grand angle vers le ciel, un panneau de 6 W,
la 4G. S'y ajoutent, dans la version retenue (§ 14 du document) : une lunette de 8 mm sur un pivot autour du
longeron, tournée à la main puis par un moteur, et une porte de vitesse sur un fer planté. Étude, simulation,
câblage, listes d'achat, montage et essais dans `docs/BALISE_APPAT.md`.
**Rien n'a encore été construit avec ces fichiers.**

| Dossier | Contenu |
|---|---|
| `plans/` | balise : vue d'ensemble, profil coté, tête ouverte, pièces à imprimer, câblage ; lunette : `vue_lunette.png` (capot ôté), `plan_lunette.png` (coupe cotée), `vue_pivot.png` (moteur et courroie), `pieces_lunette.png` ; porte de vitesse : `vue_porte.png` ; `suivi_oeil.png`, un départ simulé vu par l'œil (tracé depuis `trace_oeil.json`, que `sim_balise.ts` écrit avec `TRACE=1`) |
| `stl/`, `step/` | les 21 pièces à imprimer, posées comme sur le plateau (ASA clair ; `plateau_pose` et `couvercle` en blanc) : onze pour la balise, sept pour la lunette, trois pour la porte de vitesse (qui reprend aussi `corps_oeil`, `cuvette_oeil` et `bague_dome`) ; `step/balise_assemblee.step` et `step/porte_assemblee.step` : les ensembles montés. `couronne_lunette` n'a pas de fichier STEP (ses 88 dents en feraient 8 Mo) : le STL suffit à l'impression, et sa denture est lisse dans l'ensemble |
| `bilan.json` | masses, encombrements, hauteurs, prise au vent, collisions (à l'arrêt et sur la course de la lunette), champ de la lunette dégagé, pose des pièces : sorti du modèle, pour la balise avec sa lunette, la balise seule et la porte |
| `cao/` | sources paramétrées (CadQuery) : `cotes.py` porte toutes les cotes ; `pieces_balise.py`, `pieces_lunette.py` (lunette et porte), `balise.py` (assemblages, contrôles, fichiers), `plans_balise.py` |

Avant d'imprimer : mesurer les pièces du commerce listées aux § 9 et § 14 du document (carte, panneau, dôme, caméra
de l'œil, pot ; caméra HQ, objectif, moteur, poulie, batterie), corriger `cao/cotes.py`, puis :

```
cd cao
python3 balise.py          # contrôles, STL, STEP, bilan.json (≈ 2 min ; --vite : contrôles seuls)
python3 plans_balise.py    # plans et images (ou seulement : ensemble profil tete pieces cablage suivi lunette pivot coupe porte)
```

Les scripts reprennent `outils.py` et `rendu.py` de `materiel/station/cao`.

Unités : millimètres. Repère : origine au sol dans l'axe du longeron, Z vers le haut, X vers l'avant (le sud), Y vers
la gauche (l'est).
