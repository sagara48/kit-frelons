# Un appât qui tient une semaine

Écrit le 6 décembre 2026. Développe l'idée 4 de `IDEES_STATION.md`. Ici c'est la biologie qui décide : ce document
dit ce que j'ai trouvé, ce que le calcul écarte, et comment la station tranchera elle-même. **Rien n'est essayé.**

## Réponse courte

- **Je n'ai trouvé aucun appât protéiné qui tienne une semaine dehors.** Les sources parlent de chair fraîche, à
  changer tous les deux ou trois jours par temps chaud.
- **L'appât sucré, lui, tient la semaine** : le plan national le fait renouveler au plus tous les 8 à 10 jours. Et la
  méthode publiée de recherche des nids s'en sert aussi pour suivre les frelons, pas seulement du poisson. J'avais
  écrit le contraire dans `IDEES_STATION.md` : c'est corrigé.
- **Donc : le pot à mèche sucré pour l'autonomie, le protéiné en plus quand quelqu'un passe.** Un distributeur à
  compartiments allonge le protéiné à quatre ou cinq jours si les portions restent mangeables, ce qui est à essayer.
- **Garder des portions au froid une semaine n'est pas réaliste** : 5 à 7 kg de glace, ou deux fois l'énergie de la
  station.
- **La station tranche avec ses propres comptes** : deux appâts côte à côte, le pot à mèche servant de témoin. Un
  appât deux fois plus attirant se voit en 6 journées, une fois et demie en 10.

## 1. Ce que disent les sources

| Source | Ce qu'elle dit |
|---|---|
| Plan national de lutte (2026), fiches 2 et 3 | appâts sucrés seulement (sirop de fruits rouges, bière et vin par tiers ; eau sucrée fermentée et vin ; jus de pomme) ; à renouveler au plus tous les 8 à 10 jours ; miel et cire à éviter pour raison sanitaire ; **appâts de viande ou de poisson imbibés d'insecticide formellement interdits** |
| Méthode publiée de recherche des nids (Rojas-Nossa et al., 2022) | première phase : appât protéiné, poisson ou poulet frais sans peau, ou fruits de mer ; seconde phase : appât sucré, vin ou bière avec du sucre. Les frelons ne se servent pas à un appât tout proche de leur nid ; un appât attire les frelons de plusieurs nids |
| ITSAP, méthodes de piégeage (2014) | appât protéique : chair de poisson fraîche, mixée et diluée à 25 % |
| Étude de 2020 sur l'efficacité et la sélectivité des pièges et appâts | appâts protéinés surtout en été, pour les ouvrières autour des ruchers ; appâts sucrés pour les reines au printemps et les futures reines à l'automne |
| Conseils de vendeurs et de sites pratiques (peu sûrs) | pâtée pour chat au poisson, sardines écrasées, têtes de crevettes ; appâts carnés à changer tous les 2 à 3 jours par temps chaud, à cause des asticots |

Rien sur un appât protéiné sec, ni sur la durée pendant laquelle un appât protéiné reste attirant.

## 2. Pourquoi le protéiné ne dure pas, et ce que le froid coûterait

Trois choses le gâtent : la chaleur (il tourne), les mouches (elles pondent), le soleil et le vent (il sèche).

`appli/scripts/calc_appat_semaine.ts` : garder des portions à 5 °C quand il fait 22 °C de moyenne dehors (hypothèse).

| Moyen | Chaleur qui entre | Glace par jour | Pour 7 jours |
|---|---|---|---|
| Gamelle à pains de glace (paroi de plastique) | 11,6 W | 3,0 kg | 21 kg |
| Boîte de polystyrène de 10 l, parois de 5 cm | 3,7 W | 1,0 kg | 7 kg |
| Glacière de 25 l à parois de 8 cm | 3,0 W | 0,8 kg | 5 kg |
| Module à effet Peltier | ≈ 12 W électriques en continu (hypothèse) | — | 288 Wh par jour : deux fois la station entière |

- Les deux pains de glace d'une gamelle programmable tiennent deux à trois heures dehors : ils sont faits pour une
  cuisine.
- Une glacière d'où sortirait une portion par jour sans perdre son froid : possible, mais c'est une machine à
  construire. Pas avant de savoir si les frelons le méritent.

## 3. Trois montages

| Montage | Autonomie visée | Ce qui est connu | Ce qui ne l'est pas | Coût |
|---|---|---|---|---|
| **A. Pot à mèche sucré** (recette du plan national) | une semaine | durée du mélange ; sert à suivre les frelons dans la méthode publiée | l'attrait en plein été, quand les ouvrières cherchent surtout des protéines ; les abeilles : l'alcool de la recette est là pour les écarter | quelques euros |
| **B. Distributeur à compartiments**, portions de poisson | 4 à 5 jours | le distributeur : 5 compartiments de 330 g, minuterie, plus d'un an sur 3 piles, 59,57 € (Cat Mate C500) | une portion fermée depuis trois jours à 25 °C attire-t-elle encore ? Sans doute pas | 60 € |
| **C. Le même, portions sèches** mouillées à l'ouverture | 4 à 5 jours | une portion sèche ne tourne pas | les frelons en veulent-ils ? | 60 € + un goutte-à-goutte |

**Montage B.** Portions congelées la veille : la première tient la journée, les suivantes dégèlent dans leur
compartiment fermé. La minuterie de ce modèle couvre quatre jours d'après un revendeur ; c'est de toute façon la
limite du montage.

**Montage C.** Portions sèches à réhydrater : poisson ou poulet lyophilisé (friandises pour chat), crevettes séchées,
croquettes au poisson. Au-dessus du compartiment ouvert, un goutte-à-goutte à mèche depuis une bouteille : seule la
portion découverte est mouillée, les autres restent sèches et fermées. Pas d'électronique. Débit, tenue au soleil :
à régler sur place.

**Sur la tête de la station**, le distributeur (1,4 kg emballé) se pose dans l'axe, à la place du plateau d'appât ;
le compartiment ouvert n'est pas au centre, la caméra d'appât et la cage (`ETUDE_CAGE_CAPTURE.md`) se règlent sur lui.
La première saison (un appât et une caméra, sans tête tournante), il se pose sur une tablette.

## 4. Laisser la station trancher

La caméra d'appât compte déjà les visites. Deux coupelles sous la même caméra :

- **Lequel attire le plus ?** Les deux appâts côte à côte, places échangées à chaque passage. Le calcul raisonne par
  journées, pas par visites : ce sont quelques frelons fidèles qui reviennent, cent visites ne sont pas cent avis.
  L'effet de la place est mesuré et retiré.
- **Combien de temps tient-il ?** Le pot à mèche sert de témoin. Chaque jour, le rapport des visites protéiné / sucré.
  S'il a diminué de moitié au troisième jour, l'appât protéiné tient deux jours.

Journées nécessaires pour voir la différence 8 fois sur 10 (`joursNecessaires`) :

| Dispersion du rapport d'une journée à l'autre | A attire 2 fois plus | 1,5 fois plus | 1,25 fois plus |
|---|---|---|---|
| Faible (0,2) | 4 | 6 | 10 |
| Moyenne (0,35), hypothèse de travail | **6** | **10** | 22 |
| Forte (0,5) | 8 | 16 | 40 |
| Un seul appât à la fois, changé un jour sur deux (0,8) | 14 | 34 | 102 |

- La dispersion réelle sortira des premières journées ; le calcul la rend (`comparerAppats`).
- Poser un seul appât à la fois coûte deux à cinq fois plus de journées : le temps et la saison s'en mêlent.
- Exemple à six journées dans le script : A attire 1,86 fois plus (de 1,65 à 2,09), la place de gauche 1,26 fois plus.

## 5. Proposition pour la première saison

1. **Dès le printemps**, avec l'étage 1 (un appât, une caméra) : pot à mèche seul. On apprend sa durée réelle et qui
   il attire, abeilles comprises.
2. **En été**, quand les ouvrières chassent au rucher : pot à mèche et poisson frais côte à côte, une semaine. C'est
   la mesure qui manque : combien de jours le poisson tient, et s'il attire vraiment plus.
3. **Si le protéiné attire nettement plus** (au moins une fois et demie) : essayer le distributeur, d'abord en
   montage C, sur dix journées.
4. **Sinon** : le pot à mèche suffit, et l'entretien passe à une visite par semaine.

## 6. Limites

- La dispersion de 0,35 est une supposition.
- Un appât à 20 ou 40 m des ruches est en concurrence avec elles : en été les frelons peuvent bouder tout appât.
  C'est le premier risque du dossier (§ 10), et aucun montage ne le lève.
- Un distributeur de nourriture attire aussi chats, oiseaux, guêpes et fourmis : à protéger.
- Les prix sont ceux d'un jour ; l'ouverture réelle de la minuterie est à vérifier sur la notice.

## Refaire le calcul

```
cd appli
npx tsx scripts/calc_appat_semaine.ts
npm run test:calculs                 # 4 contrôles de la comparaison
```

## Sources

- Plan national de lutte contre le frelon asiatique à pattes jaunes (2026), fiches techniques :
  https://agriculture.gouv.fr/telecharger/155969
- Rojas-Nossa et al., 2022, méthode de recherche des nids par appâts :
  https://www.frontiersin.org/journals/insect-science/articles/10.3389/finsc.2022.851010/full
- ITSAP, méthodes de piégeage (2014) :
  https://www.grisylesplatres.fr/sites/grisylesplatres/files/document/2019-11/methodes_de_piegeage_itsap_2014_11_12.pdf
- Efficacité et sélectivité des pièges et appâts (2020), appâts selon la saison : https://pmc.ncbi.nlm.nih.gov/articles/PMC7602873
- Appâts d'été et rythme de renouvellement (site pratique, peu sûr) :
  https://www.mesdepanneurs.fr/blog/quel-melange-pour-piege-a-frelon
- Distributeur à compartiments : https://eu.robotshop.com/products/cat-mate-c500-5-meal-automatic-pet-feeder-w-digital-timer-eu-d ;
  piles : https://www.bricomarche.com/p/c500-distrib-auto-minuterie-numerique-pet-mate/0035368003653 ;
  minuterie : https://www.kerbl.com/en/product/cat-mate-feeder-c500-14066
