# Balise d'appât — dossier de fabrication

La station reprise de zéro : un pot à mèche, une caméra d'appât, un œil grand angle vers le ciel, un panneau de 6 W,
la 4G. Étude, simulation, câblage, liste d'achat et montage dans `docs/BALISE_APPAT.md`.
**Rien n'a encore été construit avec ces fichiers.**

| Dossier | Contenu |
|---|---|
| `plans/` | vue d'ensemble, profil coté, tête ouverte, pièces à imprimer, câblage ; `suivi_oeil.png`, un départ simulé vu par l'œil (tracé depuis `trace_oeil.json`, que `sim_balise.ts` écrit avec `TRACE=1`) |
| `stl/`, `step/` | les 11 pièces à imprimer (ASA clair ; `plateau_pose` et `couvercle` en blanc), posées comme sur le plateau ; `step/balise_assemblee.step` : l'ensemble monté |
| `bilan.json` | masses, encombrements, hauteurs, prise au vent, collisions, pose des pièces : sorti du modèle |
| `cao/` | sources paramétrées (CadQuery) : `cotes.py` porte toutes les cotes |

Avant d'imprimer : mesurer les pièces du commerce listées au § 9 du document (carte, panneau, dôme, caméra de l'œil,
pot), corriger `cao/cotes.py`, puis :

```
cd cao
python3 balise.py          # contrôles, STL, STEP, bilan.json
python3 plans_balise.py    # plans et images
```

Les scripts reprennent `outils.py` et `rendu.py` de `materiel/station/cao`.

Unités : millimètres. Repère : origine au sol dans l'axe du longeron, Z vers le haut, X vers l'avant (le sud), Y vers
la gauche (l'est).
