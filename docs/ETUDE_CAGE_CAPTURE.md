# Cage de capture : la station retient un frelon, le téléphone sonne

Écrit le 6 décembre 2026. Développe l'idée 3 de `IDEES_STATION.md`, qui s'appelait « cloche de capture ». La logique
est écrite et testée ; **la mécanique n'est ni dessinée en détail ni construite**, et rien n'a été essayé sur un
frelon.

## Réponse courte

- **À quoi ça sert** : pour poser un tag ou un point de peinture, il faut d'abord un frelon sous la main, donc
  attendre au rucher. La station attend à la place : elle retient un frelon sur l'appât et prévient. On ne se déplace
  que quand il est là.
- **Comment** : une jupe grillagée descend autour de l'appât quand la caméra d'appât y voit un frelon asiatique, seul
  et bien reconnu. Sans visite au bout de 30 minutes (15 par temps chaud), elle remonte et le frelon repart.
- **Ce n'est pas un piège** : rien n'est tué, et la cage ne s'arme que si l'utilisateur a dit qu'il pouvait venir.
  J'ai changé le nom : « piège cloche » désigne un piège à noyade non sélectif, que le plan national demande d'éviter.
- **Matériel** : un servomoteur, du grillage, un disque transparent, un contact. ≈ 30 € (estimation).
- **Ce qui décide** : la reconnaissance de l'espèce par la caméra d'appât. Elle est déjà au programme de la station ;
  tant qu'elle n'est pas fiable, la cage ne se construit pas.
- **Point de droit à faire confirmer** avant de s'en servir (§ 6).

## 1. La mécanique proposée

```
        [ caméra d'appât ]                 fixe, à 30 cm de l'appât
              │
      ┌───────┴───────┐   jupe relevée : un cylindre de grillage ouvert en haut et en bas,
      │ ░░░░░░░░░░░░░ │   garé autour du support de la caméra
      │ ░░░░░░░░░░░░░ │
      └───────────────┘
      ═══════════════════  plafond : disque transparent fixe, à 12 cm de l'appât ;
              │            la caméra regarde à travers
              ▼            course de la jupe : 12 cm
          [ appât ]
      ═══════════════════  plateau de l'appât
```

- **Jupe** : cylindre de 16 cm de diamètre et 12 cm de haut, en grillage. Relevée, elle entoure le support de la
  caméra, au-dessus du plafond. Baissée, elle ferme l'espace entre le plafond et le plateau.
- **Plafond fixe** : un disque de polycarbonate de 2 mm. Rien ne passe jamais entre la caméra et l'appât : la vue ne
  change pas, cage ouverte ou fermée.
- **Mailles de 5 mm** : c'est la taille des trous de sortie des pièges sélectifs (5 à 5,5 mm), par où ressortent les
  petits insectes. Une abeille ou une mouche enfermée par erreur s'en va seule. À vérifier : qu'une petite ouvrière
  de frelon ne passe pas.
- **Servomoteur** à bras et biellette, sur le support de la caméra. Position haute au-delà du point mort, sur une
  butée : il n'est alimenté que pendant le mouvement. Descente en une demi-seconde environ.
- **Bord de la jupe** garni de mousse : rien ne doit être écrasé. La logique refuse de fermer si un insecte est sous
  le bord.
- **Contact de fin de course** en bas : la jupe confirme qu'elle est fermée, ou rouverte.
- **Trappe latérale** de 4 cm, fermée par un bouchon, pour présenter le tube de capture.
- **Bouton « fait »** sur la tête, pour rouvrir sans téléphone.
- Tout est dans l'axe de rotation : la tête reste équilibrée au vent.

| Pièce | Prix (estimations, non relevées) |
|---|---|
| Servomoteur étanche à pignons métalliques, 15 à 20 kg·cm | 15 € |
| Grillage à mailles de 5 mm, mousse, biellette | 6 € |
| Disque de polycarbonate, visserie, pièces imprimées | 6 € |
| Contact de fin de course, bouton, câble | 4 € |
| **Total** | **≈ 30 €** |

Une demi-seconde suffit-elle ? Rien ne dit qu'un frelon qui se sert tolère une jupe qui descend. C'est le premier
essai à faire, à la main, avant d'acheter le servomoteur.

## 2. La logique

`appli/src/calc/cage.ts` : une fonction, `avancer(état, événement)`, qui rend le nouvel état et les actions à faire
(fermer, ouvrir, alerter). Aucune dépendance au matériel : elle se teste seconde par seconde.

**Pour fermer, il faut tout à la fois :**

| Condition | Valeur | Pourquoi |
|---|---|---|
| L'utilisateur a dit qu'il pouvait venir, et il lui reste au moins 10 minutes | réglé depuis le téléphone | personne n'est retenu pour rien |
| Un seul insecte sous la jupe, reconnu frelon asiatique | certitude d'au moins 90 % | sélectivité |
| Aucun autre insecte sous la jupe, aucun sous son bord | | ni abeille enfermée, ni insecte écrasé |
| Vue stable | 3 secondes de suite | une abeille de passage remet le compte à zéro |
| Jour, et pas plus de 33 °C | | pas de capture le soir ni en pleine chaleur |
| Moins de 6 fermetures dans la journée, 20 minutes depuis la dernière | | l'appât doit rester fréquentable |

**Une fois fermée :**

| Ce qui se passe | Ce que fait la cage |
|---|---|
| La caméra ne voit plus de frelon, juste après la fermeture | rouvre : fermeture manquée |
| Un autre insecte est sous la jupe | rouvre tout de suite |
| Le frelon est bien là, la jupe confirme | alerte urgente : « Frelon asiatique retenu. Il sera relâché dans 30 min. » |
| La reconnaissance doute pendant 5 secondes (espèce incertaine, autre insecte) | rouvre, et le dit |
| Le frelon grimpe sur le grillage et la caméra ne le voit plus | rien : ne rien voir n'est pas un doute |
| Le délai passe (30 min, 15 au-dessus de 28 °C, jamais après la fin de disponibilité) | rouvre, et le dit |
| L'utilisateur appuie sur « fait », ou se déclare indisponible | rouvre |
| La jupe ne confirme pas sa descente, ou sa remontée | défaut, cage ouverte, alerte ; remise en service par l'utilisateur seulement |

29 contrôles dans `appli/scripts/test_calculs.ts` jouent ces cas un par un.

## 3. Déroulement

1. Depuis le téléphone : « je peux venir pendant deux heures ». La cage s'arme.
2. Un frelon asiatique seul sur l'appât, trois secondes : la jupe descend. Le téléphone sonne (même service que les
   autres alertes de la station, dossier § 5.5), avec la vignette du frelon.
3. Au rucher : tube de capture par la trappe, tag ou point de peinture comme d'habitude, puis bouton « fait ».
   La méthode publiée note qu'un frelon marqué se pose souvent pour tenter d'enlever sa marque avant de voler droit :
   son premier départ ne donne pas forcément le couloir.
4. Le frelon repart de l'appât : la barre suit son premier vol, la caméra d'appât connaît déjà sa marque.
5. Pendant qu'un frelon est retenu, les autres n'ont plus accès à l'appât : la station note la période, et le chrono
   sans marque n'en tient pas compte.

## 4. Ce qu'il faut vérifier, dans l'ordre

| Question | Comment | Avant de continuer |
|---|---|---|
| La caméra d'appât reconnaît-elle l'espèce sans erreur ? | sur les vignettes de la première saison : frelon asiatique, frelon européen, abeille, guêpe | moins d'une erreur sur cent parmi les « certitude 90 % » |
| Le frelon reste-t-il quand la jupe descend ? | jupe actionnée à la main, puis par le servomoteur | 8 fermetures réussies sur 10 |
| Que fait un frelon retenu ? S'épuise-t-il, se blesse-t-il ? | l'observer 30 minutes | il repart en volant |
| Les autres frelons reviennent-ils après une capture ? | visites par heure, avant et après | fréquentation retrouvée dans l'heure |
| Une ouvrière passe-t-elle par des mailles de 5 mm ? | essai sur quelques frelons | aucune ne passe |
| La mécanique tient-elle dehors ? | un mois de fermetures à vide, une par heure | aucun défaut |

## 5. Pour aller plus loin : marquer sans personne

Si la station marquait elle-même les frelons, le chrono et le pré-pointage n'auraient plus besoin de personne. Une
piste, **sans aucun essai ni référence** : une buse au-dessus de l'appât souffle une pincée de poudre de couleur sur
le frelon qui se sert, d'une couleur par jour. La caméra d'appât relit ensuite la tache. Inconnues : la tenue de la
poudre, la lecture d'une tache irrégulière, l'effet sur le frelon. Je la note pour mémoire ; la cage vient avant.

## 6. Cadre

Je ne suis pas juriste : ce qui suit est ce que j'ai lu, pas un avis.

- **Le plan national** de lutte (septembre 2026) demande des pièges aussi sélectifs que possible et écrit que les
  pièges de type bouteille, cloche ou bocal sont à éviter. Il ne dit rien du marquage ni de la capture suivie d'un
  lâcher. La cage n'est pas un de ces pièges : elle ne retient qu'un frelon asiatique reconnu, vivant, pour le marquer.
- **Capturer une ouvrière, l'équiper d'une balise et la relâcher** pour la suivre jusqu'au nid est la méthode décrite
  par le manuel de radiotélémétrie de FREDON Hauts-de-France. C'est ce que fait déjà le kit.
- **Le frelon asiatique est une espèce exotique envahissante** : le code de l'environnement interdit entre autres la
  détention et le transport de spécimens vivants (réponses ministérielles citées en source).
- **À faire confirmer** auprès de l'animateur du plan départemental (préfecture, FREDON, GDSA) : que retenir un
  frelon quelques minutes sur place pour le marquer, sans le transporter, entre bien dans la pratique admise.

## Refaire les essais de la logique

```
cd appli
npm run test:calculs       # les 29 contrôles de la cage sont dans le lot
```

## Sources

- Plan national de lutte contre le frelon asiatique à pattes jaunes, fiches techniques 2 et 3 (pièges à éviter,
  sélectivité) : https://agriculture.gouv.fr/telecharger/155969
- Manuel de radiotélémétrie appliquée à la localisation des nids (FREDON Hauts-de-France, ITSAP) :
  https://www.fredon.fr/hauts-de-france/sites/default/files/manuel-radiotelemetrie-filature_vdef.pdf
- Espèce exotique envahissante, interdictions : réponses ministérielles,
  https://questions.assemblee-nationale.fr/dyn/16/questions/QANR5L16QE4821.pdf et
  https://www2.assemblee-nationale.fr/questions/detail/16/qe/4546/(vue)/pdf
- Trous de sortie de 5 à 5,5 mm des pièges sélectifs :
  https://insectes-sociaux.univ-tours.fr/wp-content/uploads/2017/03/Amelioration-piege.pdf ;
  https://givors.fr/wp-content/uploads/2025/02/guidefrelon-22.pdf
- Marquage à la peinture, comportement du frelon marqué (Rojas-Nossa et al., 2022) :
  https://www.frontiersin.org/journals/insect-science/articles/10.3389/finsc.2022.851010/full
