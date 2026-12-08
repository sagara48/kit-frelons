# Caméra au rythme des ailes : est-ce viable ?

Écrit le 6 décembre 2026. Approfondit l'idée 5 de `IDEES_STATION.md` : filmer vite, ne garder dans l'image que ce qui
varie à la fréquence du battement d'ailes, pour faire ressortir le frelon devant des arbres. Étude par le calcul et
les publications. **Rien n'est mesuré** ; les clartés et les reflets sont des hypothèses, écrites comme telles.

## Réponse courte

**Non. Pas viable pour ce qu'on lui demande, et rien à acheter.**

1. **Le battement est un signal plus faible que le frelon lui-même.** Les ailes sont transparentes : la part de
   lumière qui bat vaut de l'ordre de 20 % de celle du corps (hypothèse : 10 à 35 %). Sur les mêmes images, chercher
   le battement demande un frelon 10 fois plus contrasté que les additionner simplement, donc 100 fois plus d'images,
   ou une portée divisée par 3. Vérifié par une courte simulation.
2. **Le frelon ne reste pas sur le même point de l'image.** En travers à 5 m/s et à 40 m, il change de point en 8 ms,
   moins qu'un battement. Pour lire sa fréquence il faut déjà le suivre, donc déjà le voir.
3. **Le capteur ne voit la fréquence qu'en quart de définition.** À 309 images par seconde l'image tombe à
   640 × 400. À pleine définition (143 par seconde) et sur les quatre caméras synchronisées (45), le battement se
   replie entre 10 et 43 Hz, mêlé à ce qui bouge dans le paysage.
4. **Il n'y a pas de place pour une cinquième caméra** : les deux entrées du Raspberry Pi 5 sont prises. Il faudrait
   un second ordinateur.

Ce qui reste vrai dans l'idée, et ce que l'étude a trouvé à côté :

- **Le seul cas où le battement se verrait bien** (soleil dans le dos de la caméra, fond dans l'ombre, ailes qui
  brillent) **est aussi un cas où le frelon se voit déjà tout seul**, en clair sur sombre, peut-être mieux que sur le
  ciel. Il n'est pas au dossier : il vaut un essai avec les caméras déjà prévues, sans rien acheter (§ 7).
- Le battement ne l'emporterait que si le feuillage qui bouge gênait dix fois plus que le bruit du capteur. Je ne
  sais pas si c'est le cas. L'essai du § 7 le dira ; il ne coûte rien.

## 1. L'idée, et ce qui est publié

Un insecte en vol fait varier la lumière qu'il renvoie au rythme de ses ailes ; un arbre, non.

| Ce qui est publié | Ce que ça dit pour nous |
|---|---|
| Mesure d'insectes à la lumière du soleil, dite « en champ sombre » (université de Lund, 2018) : un télescope vise un fond noir, l'insecte éclairé y fait une pointe de lumière | ça marche, avec un fond noir choisi, par ciel dégagé, et des photodiodes lues des milliers de fois par seconde ; pas avec une caméra |
| Thèse de Stellenbosch (2016) : même principe, fréquence du battement et harmoniques lues à plusieurs kilohertz | il faut bien plus que 309 mesures par seconde pour les harmoniques |
| Brevet de télédétection optique (US 11622555) : le reflet « miroir » des ailes fait les harmoniques élevées | les ailes brillent par éclairs brefs, pas en continu |
| Lidar à modulation de battement (Tauc et al., 2019) | détecte l'insecte avec un laser ; hors de portée d'une station |
| Capteur optique et apprentissage automatique : 935 vols, 7 espèces, 74,5 % de bonnes réponses pour le frelon asiatique ; le frelon européen surtout confondu avec lui | la fréquence ne sépare pas bien les deux frelons |
| Sons du vol : frelon asiatique vers 100-125 Hz, frelon européen vers 110 Hz, abeille vers 210-240 Hz | la fréquence sépare frelon et abeille, pas les deux frelons |

Je n'ai trouvé personne qui le fasse avec une petite caméra, à des dizaines de mètres, sur un fond quelconque.

## 2. Ce que le capteur peut voir

`appli/scripts/calc_camera_ailes.ts`. Une caméra ne distingue une fréquence que jusqu'à la moitié de sa cadence ;
au-delà elle la voit repliée, plus basse.

| Mode | Images par seconde | Frelon asiatique (100-125 Hz) vu à | Abeille (210-240 Hz) vue à |
|---|---|---|---|
| Les 4 caméras synchronisées, carte du kit | 45 | 10 à 23 Hz | 0 à 15 Hz |
| Une caméra seule, en USB | 120 | 5 à 20 Hz | 0 à 30 Hz |
| Une caméra seule, 1280 × 800 | 143 | 18 à 43 Hz | 46 à 67 Hz |
| Une caméra seule, 640 × 400 | 309 | 100 à 125 Hz | 69 à 99 Hz |

- Sous 20 Hz environ, le battement se confond avec les feuilles et les herbes qui bougent.
- Seul le dernier mode voit le frelon à sa vraie fréquence, et il divise la définition par quatre.
- Une abeille y apparaît entre 69 et 99 Hz : proche du frelon. La fréquence seule ne trie pas ; la taille, oui, et la
  stéréo la donne déjà.

## 3. Accumulation ou battement : le même frelon, les mêmes images

Deux façons de sortir un point faible du bruit :

- **l'accumulation** : additionner les images le long de la trajectoire (déjà au dossier, pistes d'amélioration) ;
- **le battement** : chercher dans la même suite d'images une variation périodique, parmi une vingtaine de fréquences
  possibles et sans connaître sa phase.

| | Accumulation | Battement |
|---|---|---|
| Signal cherché | tout le contraste du corps | la part qui bat : 20 % (10 à 35 %), dont la pose de 3 ms ne laisse que 82 % |
| Contraste nécessaire, à nombre d'images égal | 1 | **10 fois plus** (6 à 21) |
| Images nécessaires, à distance égale | 1 | **100 fois plus** (35 à 425) |
| Portée | 1 | divisée par 3,2 |

Simulation de contrôle (128 images à 309 par seconde, 4 000 essais) : au contraste où l'accumulation voit le frelon une
fois sur deux, le battement ne le voit jamais ; il lui faut bien un contraste 10,3 fois plus fort pour le voir une
fois sur deux.

**Portée sur fond de ciel**, frelon qui s'éloigne, objectif de 12 mm, suivi une demi-seconde :

| Mode | Images | Accumulation | Battement |
|---|---|---|---|
| Une seule image (référence du dossier) | 1 | 82 m | — |
| Les 4 caméras synchronisées | 23 | 180 m | — (replié sous 25 Hz) |
| Une caméra seule, 1280 × 800 | 72 | 239 m | 74 m (fréquence repliée) |
| Une caméra seule, 640 × 400 | 155 | 205 m | 64 m |

Le battement porte moins loin que l'accumulation dans tous les cas, et moins loin qu'une seule image ordinaire. Les
portées par accumulation sont des plafonds (trajectoire connue d'avance, ciel uniforme) : elles servent à comparer.

**La seule issue** : que le paysage qui bouge gêne l'accumulation dix fois plus que le bruit du capteur. Au-dessus de
60 Hz, feuilles et herbes ne gênent plus, et le battement retrouverait l'avantage. Aucune mesure ne le dit.

## 4. Le frelon change de point

Le battement se cherche point par point de l'image. Temps passé par le frelon sur un même point (640 × 400) :

| Distance | En travers, à 5 m/s | En s'éloignant, 10° hors de l'axe |
|---|---|---|
| 20 m | 4 ms | 23 ms |
| 40 m | 8 ms | 46 ms |
| 60 m | 12 ms | 69 ms |
| 100 m | 20 ms | 115 ms |

Un battement dure 9 ms. En travers, le frelon ne reste qu'un ou deux battements sur un point. Il faut donc le suivre
d'un point à l'autre avant de lire sa fréquence : le battement ne peut pas servir à le trouver.

## 5. Les éclairs des ailes, et l'éclairage

**Éclairs.** Une aile renvoie une petite part de la lumière comme un miroir (8 % supposés). Quand le soleil, l'aile et
la caméra s'alignent, elle brille un quart de milliseconde, une ou deux fois par battement.

| Hypothèse sur l'étalement du reflet | Image du frelon, sur une pose qui contient l'éclair |
|---|---|
| ± 5° | 4,7 fois plus claire |
| ± 10° | 2,9 fois plus claire |
| ± 20° | 1,9 fois plus claire |

C'est le signal des publications en champ sombre. Il n'existe que frelon au soleil, fond sombre, et pour une partie
des vols (30 % supposés, sans aucune mesure).

**Éclairage.** Contraste du frelon à surface égale, le ciel valant 1 :

| Situation | Caméra sans filtre | Avec filtre anti-infrarouge |
|---|---|---|
| Frelon sur le ciel | 1, sombre sur clair | 1 |
| Soleil dans le dos de la caméra, fond à l'ombre | 3,9, clair sur sombre (portée × 2,0) | 10,7 (portée × 3,3) |
| Soleil dans le dos, feuillage au soleil | 0,3 (portée × 0,5) | 0,7 (portée × 0,8) |
| Contre-jour ou temps couvert | 0,3 (portée × 0,5) | 0,7 (portée × 0,8) |

- Hypothèses : le frelon renvoie 14 % de la lumière sans filtre et 10 % dans le visible ; le feuillage 20 % et 6 %
  (il est clair dans l'infrarouge) ; sept fois plus de lumière au soleil qu'à l'ombre.
- Les feuilles qui bougent ne sont pas comptées : ce sont des plafonds.
- **Soleil dans le dos et fond à l'ombre** (sous-bois, versant à l'ombre, lisière exposée au nord) : le frelon serait
  plus visible que sur le ciel. Le dossier ne compte que le ciel.
- Frelon et fond sous le même éclairage : contraste faible, et son signe dépend de clartés que je ne connais pas.

## 6. Ce que ça coûterait

- Une cinquième caméra du même capteur : 25,99 $ le module seul.
- Une entrée de caméra libre : le Raspberry Pi 5 en a deux, prises par la carte des quatre caméras et par la caméra
  d'appât. Il faut un second ordinateur, son alimentation, sa place dans la tête.
- Un logiciel de recherche du battement le long de toutes les trajectoires possibles : lourd, et à écrire.
- En échange : rien de plus que ce que l'accumulation donne déjà.

## 7. Deux essais qui ne coûtent rien

| Essai | Avec quoi | Ce qu'on regarde | Ce que ça décide |
|---|---|---|---|
| **A. Ralenti du téléphone** (240 images par seconde), sur des frelons devant les ruches, soleil dans le dos, fond sombre | un téléphone, dix minutes en saison | les ailes brillent-elles ? Sur combien de vols sur dix ? | si les éclairs existent hors des laboratoires |
| **B. Les caméras de la table d'essai**, à 45 images par seconde, sur un frelon ou un leurre (perle sombre de 25 mm au bout d'un fil) | le kit de la table d'essai | jusqu'où le point est suivi : sur le ciel ; dos au soleil devant une lisière à l'ombre ; devant une lisière au soleil | si « dos au soleil, fond à l'ombre » vaut un fond de ciel pour choisir l'emplacement de la station |

**L'idée ne se rouvre que si les deux conditions sont réunies** : l'essai B montre que c'est le feuillage qui bouge,
et non le bruit, qui fait perdre le frelon ; et l'essai A montre des éclairs sur la plupart des vols. Sinon elle est
close.

## 8. Limites de cette étude

- La part de lumière qui bat (20 %) vient de la surface et de l'opacité supposées des ailes, pas d'une mesure. À 35 %
  le battement reste 6 fois moins sensible que l'accumulation.
- Clartés du frelon et du feuillage, reflet des ailes, part des vols avec éclairs : suppositions.
- Le mode 640 × 400 est supposé regrouper les points par quatre ; s'il en saute un sur deux, il est pire.
- Les fréquences viennent de mesures de son en vol stationnaire ; en vol de croisière elles peuvent différer.

## Refaire le calcul

```
cd appli
npx tsx scripts/calc_camera_ailes.ts
HYP='{"bat":0.35}' npx tsx scripts/calc_camera_ailes.ts            # ailes plus opaques
HYP='{"etalementDeg":5}' npx tsx scripts/calc_camera_ailes.ts      # reflet plus net
```

## Sources

- Cadences du capteur OV9281 : https://www.arducam.com/blog/?p=24276 ; module seul : https://www.arducam.com/blog/?p=89062 ;
  version USB à 120 images par seconde : https://www.waveshare.com/product/raspberry-pi/ov9281-1mp-usb-camera-a.htm
- Mesure passive en champ sombre, lumière du soleil (Lund, 2018) : https://link.springer.com/10.1186/s40317-018-0151-5
- Télédétection optique à plusieurs kilohertz, champ sombre (thèse, Stellenbosch, 2016) :
  https://scholar.sun.ac.za/bitstream/10019.1/98623/2/gebru_development_2016.pdf
- Reflet des ailes et harmoniques (brevet US 11622555) : https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/11622555
- Lidar à modulation de battement d'ailes (Tauc et al., 2019) : https://par.nsf.gov/servlets/purl/10098492
- Capteur optique et apprentissage, sept espèces : https://www.pubmed.gov/36416795/
- Sons du vol du frelon asiatique (Hall, Bencsik et al., 2025) : https://irep.ntu.ac.uk/id/eprint/53340/ ; fréquences
  du frelon asiatique, du frelon européen et de l'abeille (université de Southampton, article de presse) :
  https://www.inkl.com/news/asian-hornet-s-unique-buzz-may-hold-secret-to-containing-invasive-species
