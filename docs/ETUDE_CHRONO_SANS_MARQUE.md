# Chrono sans marque : la distance du nid sans attraper ni peindre un frelon

Écrit le 6 décembre 2026. Développe l'idée 1 de `IDEES_STATION.md`. Le calcul est écrit, testé et simulé ; **rien n'a
tourné sur du matériel**, et le rythme réel des frelons n'est pas mesuré.

## Réponse courte

- **Ça marche quand les frelons font la navette régulièrement** : une heure sur le couloir, 13 m d'erreur médiane
  pour un nid à 400 m, contre 11 m avec un point de peinture. Sur 300 essais : 278 réponses, dont une fausse.
- **La station sait maintenant se taire.** Dans la première version, une réponse sur quatre à une sur trois était
  fausse avec des frelons peu assidus. Maintenant elle ne répond pas (0 à 2 % de réponses fausses après deux heures),
  et elle attend d'en savoir plus. Les rares réponses fausses qui restent sont des doubles trajets (§ 1).
- **Avec des frelons peu assidus, il faut du temps** : six heures cumulées sur le couloir pour répondre 7 fois sur 10.
  La station cumule d'un jour sur l'autre : deux heures par jour pendant trois jours.
- **Un raccourci possible, l'empreinte des vitesses** : la caméra d'appât relie le retour d'un frelon à son départ
  suivant. Si la vitesse d'un frelon se répète d'un trajet à l'autre, les faux couples s'éliminent : 9 réponses sur
  10 en six heures, 1 sur 2 en deux heures. La station mesure elle-même si elle a le droit de s'en servir.
- **La précision annoncée suppose le séjour au nid connu.** Chaque seconde d'erreur sur ce séjour déplace le nid de
  2,5 m ; 30 s d'erreur, 70 m. C'est vrai aussi avec la peinture. Un frelon tagué le mesure (son tag distingue le noir
  du nid), et la valeur sert aux autres.
- Le calcul est dans `appli/src/calc/chronoSansMarque.ts`, prêt pour la station.

## 1. Le principe

La barre reste sur un couloir de vol. Pour chaque départ et chaque retour qu'elle suit, elle a l'heure du passage à
l'appât et la vitesse du vol. Elle ne sait pas quel retour va avec quel départ.

Chaque couple (un départ, un retour plus tard) donne une distance, par la formule du chrono caméra
(`ETUDE_STEREO.md`, § 3) :

`d = (durée − séjour au nid) / (1/vAller + 1/vRetour)`

Les vrais couples donnent tous la distance du nid, quels que soient le frelon et sa vitesse. Les faux s'éparpillent.

| Étape | Ce que fait le calcul | Pourquoi |
|---|---|---|
| Apparier | à chaque distance essayée, départs et retours sont appariés un pour un | un retour ne peut pas servir à deux départs |
| Mesurer le hasard | les retours sont déplacés chacun d'une à quatre minutes, au hasard, et le calcul est refait 16 fois | plus aucun couple n'est vrai : ce qui reste est l'accord dû au hasard, sur les mêmes vols |
| Décider | réponse seulement si l'accord vaut 1,4 fois le plus haut accord du hasard ; « sûre » à partir de 1,8 fois | sinon la station se tait |
| Double trajet | entre deux accords comparables, la plus petite distance gagne | un frelon régulier s'accorde aussi avec son deuxième retour, à plus du double de la distance |
| Affiner | médiane des couples retenus | |

La méthode publiée du chronométrage (Rojas-Nossa et al., 2022) marque les frelons, garde le plus court d'au moins
trois trajets, et suppose une vitesse entre 1,8 et 5,4 m/s et 45 s au nid (mesurées sur 20 trajets). La station mesure la vitesse de chaque vol
au lieu de la supposer : c'est ce qui permet de se passer de la marque.

## 2. Résultats

`appli/scripts/sim_chrono_sans_marque.ts`, 300 essais par ligne. Erreur médiane sur la distance, et entre parenthèses
la valeur tenue 8 fois sur 10. « Fausse » : réponse à plus de 100 m du nid, en part des réponses données.

**Navette soutenue** (une pause longue sur 7 trajets)

| Nid, frelons, durée sur le couloir | Sans marque | Fausses | Sans réponse | Dont « sûres » | Avec peinture |
|---|---|---|---|---|---|
| 400 m, 3 frelons, 20 min | 20 m (39 m) | 5 % | 72 % | 4 % | 19 m (38 m) |
| 400 m, 3 frelons, **1 h** | **13 m (24 m)** | 0 % | 7 % | 71 % | 11 m (23 m) |
| 400 m, 3 frelons, 2 h | 12 m (22 m) | 0 % | 0 % | 99 % | 10 m (20 m) |
| 400 m, 1 frelon, 1 h | 18 m (35 m) | 1 % | 28 % | 33 % | 18 m (36 m) |
| 400 m, 6 frelons, 1 h | 11 m (22 m) | 0 % | 7 % | 69 % | 10 m (19 m) |
| 200 m, 3 frelons, 1 h | 12 m (24 m) | 0 % | 36 % | 32 % | 13 m (30 m) |
| 800 m, 3 frelons, 1 h | 17 m (35 m) | 0 % | 14 % | 65 % | 13 m (29 m) |
| 1 500 m, 3 frelons, 2 h | 19 m (37 m) | 1 % | 7 % | 71 % | 17 m (33 m) |

**Frelons peu assidus** (deux pauses longues sur 3 trajets)

| Nid, frelons, durée | Sans marque | Fausses | Sans réponse | Sans réponse, avec l'empreinte | Avec peinture |
|---|---|---|---|---|---|
| 400 m, 3 frelons, 1 h | 18 m (37 m) | 9 % | 89 % | 76 % | 25 m (61 m), 11 % de fausses |
| 400 m, 3 frelons, 2 h | 16 m (28 m) | 0 % | 75 % | 51 % | 16 m (33 m), 5 % de fausses |
| 400 m, 3 frelons, **6 h** | **12 m (24 m)** | 0 % | 28 % | 9 % | 12 m (22 m) |
| 400 m, 1 frelon, 6 h | 16 m (31 m) | 1 % | 39 % | 39 % | 18 m (37 m) |
| 400 m, 6 frelons, 2 h | 13 m (28 m) | 0 % | 77 % | 29 % | 13 m (27 m) |
| 800 m, 3 frelons, 6 h | 16 m (29 m) | 0 % | 25 % | 0 % | 14 m (25 m) |

- **Une heure suffit avec des frelons réguliers**, deux heures donnent une réponse « sûre » presque à chaque fois.
  La réponse fausse de la ligne « 1 h » (0,4 %, arrondi à 0) donnait 983 m : un double trajet. Elle n'était pas « sûre ».
- **Vingt minutes ne suffisent pas** : la station se tait 7 fois sur 10.
- **Nid proche (200 m)** : l'aller-retour dure à peine plus que l'intervalle entre deux passages, les couples se
  confondent. La station répond moins souvent ; à cette distance la direction suffit presque.
- **Frelons peu assidus** : presque plus de réponses fausses, mais il faut six heures. Les 9 % de la première ligne
  sont 3 réponses sur les 33 données en 300 essais ; aucune n'était « sûre ».
- La peinture répond toujours, et se trompe parfois quand tous les trajets de l'heure sont des pauses.

## 3. L'empreinte des vitesses

La caméra d'appât suit le frelon pendant tout son repas : elle relie son arrivée à son départ. Chaque visite porte donc
deux vitesses, celle du retour et celle de l'aller suivant. Si un frelon vole toujours à peu près à la même vitesse,
un départ et un retour du même frelon ont des visites qui se ressemblent ; les couples qui ne se ressemblent pas sont
écartés.

- **On ne sait pas si la vitesse d'un frelon se répète.** Les vitesses publiées (radar harmonique, Lioy et al., 2021)
  donnent la dispersion entre vols, pas celle d'un même frelon.
- **La station le mesure.** Chaque réponse donne la part des couples retenus qui se ressemblent. Simulé : 0,88 en
  médiane si la vitesse se répète à 3 % près (au-dessus de 0,76 neuf fois sur dix), 0,15 si elle est retirée au sort à
  chaque trajet. Règle : n'activer l'empreinte qu'après des réponses « sûres » où cette part dépasse 0,6.
- **Employée à tort**, elle ne donne presque jamais de réponse (aucune de plus sur 300 essais dans ce tableau) :

| Vitesse retirée au sort à chaque trajet, nid à 400 m, 3 frelons | Sans marque | Fausses | Sans réponse |
|---|---|---|---|
| Navette soutenue, 1 h | 13 m (23 m) | 0 % | 9 % |
| Navette soutenue, 2 h | 12 m (22 m) | 0 % | 1 % |
| Peu assidus, 2 h | 16 m (27 m) | 2 % | 80 % |
| Peu assidus, 6 h | 11 m (21 m) | 0 % | 26 % |

Le calcul sans empreinte ne dépend donc pas de cette question : il se sert de la vitesse de chaque vol, pas de celle
du frelon.

La taille du frelon, vue de près par la caméra d'appât, ferait une meilleure empreinte : elle ne change pas d'un
trajet à l'autre. Le calcul accepte n'importe quelle grandeur. Je n'ai pas trouvé la dispersion de taille des
ouvrières ni la précision d'une mesure à 30 cm : à regarder sur les premières images.

## 4. Ce que la station en fait

- **Plateau** : sans frelon marqué, la barre reste sur un couloir une heure d'affilée au lieu de tourner toutes les
  vingt minutes. Avec trois couloirs, les trois distances en une matinée si les frelons sont réguliers.
- **Cumul** : le calcul prend les heures telles quelles, sur plusieurs jours. Un retour n'est apparié qu'à un départ
  de la demi-heure qui précède. La station refait le calcul toutes les demi-heures et annonce quand la réponse devient
  « sûre ».
- **Ce qu'elle annonce** : la distance, sa précision, et « à confirmer » tant que la réponse n'est pas « sûre ».
- **Séjour au nid** : 50 s supposées. Dès qu'un frelon tagué ou un nid trouvé donne la vraie valeur, elle remplace
  l'hypothèse pour tous les couloirs. Le calcul rend aussi les mètres par seconde d'erreur (2,5 en moyenne).
- **Peinture et tag restent meilleurs** quand quelqu'un passe au rucher : réponse en vingt minutes, et pré-pointage
  du plateau.

**La caméra d'appât seule** (étage 1 de la station, sans barre) n'a ni vitesse ni couloir. Avec des vitesses
supposées, le même calcul donne un ordre de grandeur, et seulement si les frelons sont réguliers :

| Nid, frelons, durée | Distance | À plus d'un tiers de la vraie | Sans réponse |
|---|---|---|---|
| 400 m, 3 frelons, 1 h | 46 m (75 m) | 9 % | 43 % |
| 400 m, 3 frelons, 3 h | 46 m (94 m) | 8 % | 13 % |
| 400 m, 6 frelons, 3 h | 32 m (62 m) | 1 % | 24 % |
| 800 m, 3 frelons, 3 h | 89 m (160 m) | 3 % | 37 % |
| Frelons peu assidus | — | — | 85 à 97 % |

C'est « le nid est à quelques centaines de mètres », dès la première saison, avant d'avoir construit la barre.

## 5. Si les hypothèses sont fausses

200 essais par ligne, nid à 400 m, 3 frelons.

| Hypothèse changée | 1 h, navette soutenue | 6 h, peu assidus |
|---|---|---|
| Référence | 13 m (24 m), 0 % de fausses, 7 % sans réponse | 12 m (24 m), 0 %, 28 % |
| La barre ne suit que 6 vols sur 10 (au lieu de 9) | 18 m (33 m), 4 %, 58 % ; en 2 h : 13 m (27 m), 1 %, 20 % | 16 m (31 m), 3 %, 61 % |
| Vitesse mesurée à 10 % près (au lieu de 5) | 16 m (28 m), 1 %, 16 % | 14 m (27 m), 1 %, 39 % |
| Séjour au nid de 80 s, supposé de 50 | 68 m (92 m) | 68 m (89 m) |

- Le nombre de vols suivis commande la durée : à 6 sur 10, compter deux heures au lieu d'une.
- L'erreur sur le séjour au nid passe telle quelle dans la distance, avec ou sans marque (70 m avec la peinture dans
  le même cas).

## 6. Limites

- Rythme des navettes, pauses, séjour au nid, part des vols suivis : hypothèses. Seules les vitesses sont publiées.
- Deux nids dans le même couloir, à des distances différentes : non simulé. Le calcul rend la distance la mieux
  accordée ; l'autre apparaîtrait comme un second sommet, que la fonction ne rend pas encore.
- La précision annoncée (`sigM`) est étalonnée sur ces frelons simulés ; à revoir sur les premiers nids trouvés.
- Vent : il change la vitesse en route sans changer celle mesurée près de l'appât. La méthode publiée déconseille de
  mesurer par pluie ou vent fort ; même règle ici.

## Refaire le calcul

```
cd appli
npx tsx scripts/sim_chrono_sans_marque.ts 300                          # tous les tableaux (4 minutes)
CAS=base HYP='{"vu":0.6}' npx tsx scripts/sim_chrono_sans_marque.ts 200   # une autre hypothèse
CAS=base REGLAGES='{"seuil":1.8}' npx tsx scripts/sim_chrono_sans_marque.ts 200   # seuil de confiance plus dur
npm run test:calculs                                                    # 8 contrôles du calcul, graines fixes
```

| Fichier | Rôle |
|---|---|
| `appli/src/calc/chronoSansMarque.ts` | le calcul : `distanceSansMarque`, `distanceAppatSeul` |
| `appli/src/sim/navettes.ts` | les frelons simulés, communs à la simulation et aux tests |
| `appli/scripts/sim_chrono_sans_marque.ts` | les tableaux |

## Sources

- Méthode du chronométrage avec marques, vitesses et temps au nid supposés (Rojas-Nossa et al., 2022) :
  https://www.frontiersin.org/journals/insect-science/articles/10.3389/finsc.2022.851010/full
- Vitesses de vol au radar harmonique (Lioy et al., 2021) : citées dans `ETUDE_STEREO.md`.
- Reconnaissance d'individus sans marque : bourdons, https://doaj.org/article/0ef33909a20a49778ae16c325901e061 ;
  abeilles d'après l'abdomen, https://dx.doi.org/10.5220/0010843100003124
