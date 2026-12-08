# Station de rucher : six idées de plus

Question (6 décembre 2026) : d'autres innovations, techniques ou non, pour la station ? Ce document complète
`ETUDE_STATION_RUCHER.md` (le mât, les technologies déjà passées en revue) et `DOSSIER_STATION_RUCHER.md` (solaire,
plateau, 4G). Il ne reprend rien de ce qui s'y trouve déjà.

Le même jour, les idées 1 à 4 ont été développées et la 5 étudiée à fond : chacune a maintenant son document. Cette
page en est le résumé. **Rien n'a été essayé sur du matériel.**

Puis la station a été dessinée en entier, avec l'antenne directive, la cage, le distributeur et la caméra de veille :
`CONCEPTION_STATION.md` (plans et fichiers de fabrication) et `COMMANDE_STATION.md` (liste d'achat).

Enfin la question a été reprise de zéro pour un modèle dix fois moins cher, sans plateau ni stéréo : `BALISE_APPAT.md`.

## Réponse courte

| Idée | Ce qu'elle apporte | Coût | Où elle en est | Document |
|---|---|---|---|---|
| 1. **Chrono sans marque** | la distance du nid sans attraper ni peindre un frelon | rien (logiciel) | calcul écrit, testé, simulé : 13 m d'erreur en une heure si les frelons sont réguliers ; sinon la station se tait et cumule les jours | `ETUDE_CHRONO_SANS_MARQUE.md` |
| 2. **Antenne directive sur la tête** | la direction du nid par la radio, pendant que le frelon tagué y est | ≈ 41 € d'antenne et un câble | calcul écrit, testé, simulé : ± 5° annoncés (les reflets limitent) ; une direction indépendante des caméras | `ETUDE_STATION_RADIO.md` |
| 3. **Cage de capture** (ex-« cloche ») | le frelon attend sur l'appât, le téléphone sonne : plus d'attente au rucher pour taguer ou peindre | ≈ 30 € (est.) | logique écrite et testée ; mécanique décrite, à construire après la reconnaissance d'espèce | `ETUDE_CAGE_CAPTURE.md` |
| 4. **Appât d'une semaine** | l'entretien passe d'un jour ou deux à une semaine | quelques euros, 60 € avec un distributeur | pas d'appât protéiné d'une semaine ; le pot à mèche sucré la tient ; la station compare elle-même | `ETUDE_APPAT_SEMAINE.md` |
| 5. **Caméra au rythme des ailes** | voir le frelon devant des arbres | — | **étudiée : pas viable, rien à acheter.** Un cas d'éclairage favorable à essayer avec les caméras prévues | `ETUDE_CAMERA_AILES.md` |
| 6. **Un seul modem** | modem, carte SIM et panneau partagés avec un autre appareil du rucher | en moins | à décider | plus bas |

Par ordre d'intérêt : 1 et 2 (du logiciel, et une antenne), puis 4 (un essai d'appâts, dès la première saison), puis
3 (quand la caméra d'appât reconnaît l'espèce).

## 1. Chrono sans marque

Sans tag ni peinture, la station ne sait pas quel retour est celui du frelon parti. Elle essaie tous les couples
(départ, retour) : les vrais donnent tous la distance du nid, les faux s'éparpillent. Le hasard est mesuré sur les
mêmes vols, et sans accord net la station se tait.

- **Frelons réguliers** : une heure sur le couloir, 13 m d'erreur médiane à 400 m (11 m avec la peinture), une
  réponse fausse sur 278.
- **Frelons peu assidus** : presque plus de réponses fausses, mais six heures cumulées pour répondre 7 fois sur 10.
- **Empreinte des vitesses** : un raccourci si la vitesse d'un frelon se répète d'un trajet à l'autre ; la station le
  mesure avant de s'en servir.
- **Le séjour au nid reste supposé** (50 s) : chaque seconde d'erreur déplace le nid de 2,5 m. Un frelon tagué le
  mesure.
- La politique du plateau devient « une heure par couloir » quand aucun frelon n'est marqué.
- La caméra d'appât seule (sans barre) donne déjà un ordre de grandeur, avec des frelons réguliers.

## 2. L'antenne directive sur la tête

Le tag dit dans chaque trame s'il est dans le noir, donc au nid. Pendant ce séjour, la tête balaie de part et d'autre
du couloir et le Raspberry ajuste le lobe de l'antenne sur le niveau de chaque trame, comme le fait le portatif. Le
soir, tours complets.

- Le bruit n'est pas la limite : 1,1° en un séjour, 0,6° en trois, si le trajet radio est direct.
- Les reflets le sont : 3 à 6° selon leur force. Sans trajet direct, la radio montre l'obstacle, pas le nid.
- Annoncé : ± 5° (± 35 m à 400 m), ± 18 m avec les caméras. Un désaccord entre les deux est signalé.
- Aucun gain de portée : même antenne que le portatif. La suite possible est l'écoute à bande étroite sur la station.
- L'antenne va au sommet de la tête, dans l'axe ; la parabole ne va pas sur ce plateau.

## 3. Cage de capture

Une jupe grillagée descend autour de l'appât quand la caméra y voit un frelon asiatique seul et bien reconnu, et
seulement si l'utilisateur a dit qu'il pouvait venir. Le téléphone sonne. Sans visite au bout de 30 minutes (15 par
temps chaud), elle remonte.

- Le nom a changé : « piège cloche » désigne un piège non sélectif, que le plan national demande d'éviter.
- La logique refuse de fermer au moindre doute (autre insecte, espèce incertaine, insecte sous le bord) et rouvre de
  même. Elle est testée ; la mécanique reste à construire.
- Tout dépend de la reconnaissance d'espèce par la caméra d'appât.
- Un point de droit est à faire confirmer avant usage.

## 4. Appât d'une semaine

- Aucun appât protéiné d'une semaine trouvé : chair fraîche, à changer tous les deux ou trois jours par temps chaud.
- Le pot à mèche sucré tient la semaine, et la méthode publiée s'en sert aussi pour suivre les frelons. La première
  version de cette page disait que seul le protéiné faisait faire la navette : c'était faux.
- Le froid sur une semaine demande 5 à 7 kg de glace ou deux fois l'énergie de la station.
- Un distributeur à compartiments porte le protéiné à quatre ou cinq jours, si les portions restent mangeables
  (sèches et mouillées à l'ouverture : à essayer).
- La station compare deux appâts avec ses comptes de visites : 6 journées pour voir un rapport de 2, 10 pour 1,5.

## 5. Caméra au rythme des ailes

Étudiée par le calcul : **pas viable**.

- La part de lumière qui bat est plus faible que le frelon lui-même : chercher le battement demande 10 fois plus de
  contraste que d'additionner simplement les images, soit une portée divisée par 3.
- Le frelon change de point de l'image en moins d'un ou deux battements : il faut déjà le suivre.
- Le capteur ne voit la vraie fréquence qu'en quart de définition, et le Raspberry n'a plus d'entrée libre.
- À essayer sans rien acheter : frelon au soleil devant un fond à l'ombre, avec les caméras prévues. Ce cas, absent
  du dossier, pourrait valoir un fond de ciel.

## 6. Un seul modem

Si le rucher a déjà un module central avec modem 4G, carte SIM et panneau (des balances de ruches, par exemple), la
station peut lui confier ses alertes au lieu d'avoir les siens. Elle envoie 4 à 12 Mo par mois (dossier § 5.3) : la
liaison entre les deux peut être lente. À décider selon l'avancement de chacun des deux appareils.

## 7. Regardé et laissé de côté

- **Étiquette RFID passive collée sur le frelon** : elle ne se lit que de très près, il faudrait faire passer le frelon
  dans un tunnel. Le chrono par caméra fait le même travail.
- **Mesure de distance par la radio du tag** (Bluetooth 6, ultra large bande) : des échanges radio longs, que la pile
  du tag ne fournit pas (`ETUDE_RADIO_TAG.md`, § 1).
- **Second mât, réseau de récepteurs fixes** : écartés par le propriétaire.
- **Micro, radar, lidar, caméra thermique, caméra à événements** : déjà traités (`ETUDE_STATION_RUCHER.md`, § 7).
- **Nouveautés du commerce** : rien trouvé pour une station. Ce qui se vend ou se publie reste la balise radio, les
  jumelles thermiques et le marquage à la peinture.

## Refaire les calculs

```
cd appli
npx tsx scripts/sim_chrono_sans_marque.ts 300     # idée 1
npx tsx scripts/sim_station_radio.ts 300          # idée 2
npx tsx scripts/calc_appat_semaine.ts             # idée 4
npx tsx scripts/calc_camera_ailes.ts              # idée 5
npm run test:calculs                              # 47 contrôles pour les idées 1 à 4
```

Les sources de chaque idée sont dans son document.

## Sources

- Ce qui se vend ou se publie sur la recherche des nids (balises radio, jumelles thermiques, marquage) :
  https://www.reussir.fr/apiculture/frelon-asiatique-une-puce-radio-pour-retrouver-les-nids-une-piste-prometteuse ;
  https://www.blick.ch/fr/monde/france/frelon-il-cree-une-technique-pour-tuer-le-frelon-asiatique-id21417353.html
