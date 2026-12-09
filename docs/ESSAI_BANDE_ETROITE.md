# Essai de l'écoute à bande étroite

Écrit le 5 décembre 2026, mis à jour le 6 avec le firmware 6 du tag. Le pourquoi et les calculs sont dans
`ETUDE_RADIO_TAG.md` (§ 2.2). Ce document dit ce qui est prêt, ce qu'il faut acheter et comment faire l'essai.

## Réponse courte

- **Le principe** : entre deux trames Bluetooth, le tag émet une rafale de porteuse pure d'un quart de milliseconde.
  Une radio logicielle la cherche dans une bande de 4 kHz au lieu de 1 MHz : le bruit y est 250 fois plus faible.
- **Ce que donne la simulation** : + 19 dB sur une trame Bluetooth pour une rafale seule, + 24 dB quand six rafales
  se confirment. En distance : × 4 à 5 dans les bois, × 6 à 9 en bocage.
- **Ce qui est prêt** : le programme d'écoute (`outils/bande_etroite`) et la variante d'essai du firmware du tag
  (`firmware/tag` avec `rafale.conf`).
- **Ce qui manque** : une radio logicielle (≈ 240 à 280 €, `COMMANDE_ESSAI_RADIO.md`) et des tags qui marchent.
- **Rien n'a tourné sur du matériel.** Le programme n'a vu que des signaux de synthèse. Le firmware du tag est
  compilé, sa logique est essayée sur ordinateur, il n'a jamais été chargé dans un tag. L'essai sert à savoir ce qu'il
  reste des 19 dB sur le terrain.

## 1. Ce qui est prêt

| Élément | État | Vérifié comment |
|---|---|---|
| Détecteur (`detecteur.py`) | écrit, essais automatiques | 15 vérifications sur signaux de synthèse (`test_detecteur.py`) |
| Sensibilité et fausses alarmes | chiffrées | `simuler.py` : tableau du § 6 |
| Écoute en direct (`ecoute.py`, `pluto.sh`) | écrite | lecture de captures de synthèse ; **jamais branchée sur une radio** |
| Variante d'essai du firmware 6 du tag | compilée par GitHub | logique essayée sur ordinateur, pile simulée comprise ; **jamais sur carte** |

La variante d'essai est le firmware 6 du tag (`ETUDE_RADIO_TAG.md`, § 1.4), avec une rafale en plus :

- cycle de 500 à 515 ms selon le numéro du tag (500 ms plus 0,98 ms par unité du numéro modulo 16 : 511,7 ms pour le
  tag 12) : trame sur le canal 37, **rafale de porteuse**, trame sur le 38, trame sur le 39, avec 83 ms au moins entre
  deux émissions pour que la pile recharge les condensateurs. Le cumul des rafales se fait sur cette période :
  **donner le numéro du tag à l'écoute** (`--tag 12`), sans quoi aucune ligne « TAG » ne sort ;
- rafale sur **2476, 2477 ou 2478 MHz** : 2476 + le reste de la division du numéro du tag par 3 (tag 12 : 2476 ;
  tag 13 : 2477 ; tag 14 : 2478) ;
- tout le reste comme le firmware 6 : mêmes trames, puissance réglée sur la tension, ordres (ping, recherche, fin,
  extinction), ralenti sur le chargeur. En mode recherche, la rafale s'arrête.

La rafale coûte un quart d'autonomie (109 µA au lieu de 85 à +8 dBm). Elle n'a d'intérêt que pour cet essai : les
tags de tous les jours reçoivent le firmware 6 sans rafale.

## 2. Matériel

- Une radio logicielle qui reçoit à 2,4 GHz. Conseillée : **ADALM-Pluto** (12 bits, bruit propre de 3 dB environ).
  Autre choix : HackRF Pro, plus cher. Une clé RTL-SDR ne monte pas assez haut.
- Une antenne 2,4 GHz à prise **SMA** (pas RP-SMA, la prise des box Wi-Fi). Les deux antennes livrées avec le Pluto
  sont pour d'autres bandes.
- Un ordinateur sous Linux avec Python : un portable, ou le Raspberry Pi 5 prévu pour la station.
- Un téléphone avec l'appli nRF Connect, ou un récepteur du kit, pour comparer avec le Bluetooth.

Liste et prix : `COMMANDE_ESSAI_RADIO.md`.

## 3. Installer le programme

Sur Raspberry Pi OS, Debian ou Ubuntu :

```
sudo apt install git python3-numpy libiio-utils
git clone https://github.com/sagara48/kit-frelons
cd kit-frelons/outils/bande_etroite
python3 test_detecteur.py        # 15 lignes « ok », une minute sur un PC
python3 simuler.py --rapide      # le tableau de sensibilité, en court
```

Brancher le Pluto en USB, puis :

```
iio_attr -S                      # doit lister le Pluto (ip:192.168.2.1 ou usb:…)
./pluto.sh 2476 --tag 12         # règle la radio et lance l'écoute du tag 12
```

`pluto.sh` règle la radio 0,5 MHz au-dessus du tag, à 2,5 millions d'échantillons par seconde, gain fixe de 60 dB.
Il n'a jamais été essayé sur un Pluto : si une commande `iio_attr` est refusée, elle s'affiche juste avant l'erreur, et
`iio_attr -u ip:192.168.2.1 -c ad9361-phy` liste les réglages que la radio accepte.

Avec un HackRF : la commande est en tête de `ecoute.py` (`python3 ecoute.py --help`).

## 4. Programmer un tag d'essai

1. Sur GitHub : Actions → « Firmwares nRF » → la dernière exécution réussie → fichier joint `tag_chargeur`. Il contient
   `tag_6.0.0.hex` (firmware 6), `essai_tag_6.0.0.hex` (le même avec la rafale) et `programmer.py`.
2. Tag sur la platine de programmation, J-Link branché :

```
python3 programmer.py essai_tag_6.0.0.hex 12        # le code du kit est demandé au clavier
```

Pour revenir au firmware sans rafale, reprogrammer le tag avec `tag_6.0.0.hex`.

## 5. Vérifications sur table

À faire dans l'ordre. Chacune dit quoi regarder si elle échoue.

1. **Le tag émet-il ?** Tag alimenté par la platine. Dans nRF Connect, un appareil sans nom apparaît, avec des données
   de fabricant `FFFF` puis `46 52 02`, le numéro du tag et un compteur qui avance de deux par seconde.
   - Rien : le firmware ne démarre pas. Reprogrammer, puis relire le tag au J-Link (`nrfjprog --verify`).
2. **Tient-il sur la pile ?** Tag sur sa pile, ou sur la platine avec 560 à 620 Ω en série (`MISE_EN_ROUTE.md`,
   « Essai avec la pile reproduite »). Le compteur doit avancer sans jamais repartir de zéro pendant dix minutes.
   - Il repart de zéro : la tension s'effondre encore. C'est le premier résultat à connaître, avant tout essai de
     portée : noter au bout de combien de temps, et avec quelle résistance en série.
3. **La radio logicielle voit-elle la rafale ?** Tag 12 à 2 ou 3 m de l'antenne, `./pluto.sh 2476 --tag 12`. Deux lignes par
   seconde, avec le même écart en kHz à chaque fois (c'est l'écart des quartz du tag et de la radio), puis des lignes
   « TAG confirmé ».
   - Rien : essayer `GAIN=40 ./pluto.sh 2476` (récepteur saturé de près), puis vérifier la fréquence du tag.
   - Des rafales mais pas de ligne « TAG » : vérifier d'abord le numéro donné par `--tag` (il fixe la période
     attendue). Sinon l'horloge du tag est moins régulière que prévu : enregistrer une minute (§ 7) et rejouer avec
     `--tolerance-ms 0.6`.
   - L'avertissement « retard » s'affiche : l'ordinateur ne suit pas. Fermer les autres programmes, ou passer sur un
     portable.
4. **Les fausses alarmes.** Tag éteint (ordre « off ») ou reprogrammé sans la rafale, laisser tourner dix minutes dans
   la maison, près du Wi-Fi.
   Il ne doit sortir aucune ligne. S'il en sort, les noter : c'est le réglage des seuils qu'il faudra reprendre.

## 6. Ce que la simulation annonce

Récepteur de 4 dB de facteur de bruit, rafales de 0,25 ms toutes les 0,5 s, 120 s par ligne
(`python3 simuler.py`, une dizaine de minutes de calcul) :

| Niveau reçu | Rafale seule retrouvée | Tag suivi par le cumul |
|---|---|---|
| −116 dBm | 99 % | 100 % |
| −118 dBm | 81 % | 99 % |
| −120 dBm | 28 % | 99 % |
| −122 dBm | 3 % | 88 % |
| −124 dBm | 0 % | 37 % |

- Fausses alarmes : aucune en dix minutes de bruit seul, aucune en cinq minutes avec des bouffées larges et une raie
  fixe. C'est court : l'essai 4 du § 5 compte plus que ces chiffres.
- Un récepteur Bluetooth du kit décroche vers −98 dBm (valeur de la fiche, améliorée de 3 dB supposés pour le
  préampli). L'écart : 19 dB pour une rafale seule, 24 dB avec le cumul.
- **L'horloge du tag compte pour le cumul.** Le tag n'a pas de quartz d'horloge : son oscillateur est recalé toutes
  les 4 s. Simulé à −120 dBm : 99 % de suivi avec une horloge régulière, 87 % si chaque recalage la décale (170 ppm
  d'écart type), 21 % si elle glisse de 300 ppm par seconde. Avec `--tolerance-ms 0.6`, le deuxième cas remonte à
  97 %. Le vrai comportement de la puce se lira sur les enregistrements. Le firmware recale l'horloge lui-même, à
  une place fixe du cycle, tant que la pile dépasse 2,5 V au repos (2,7 V pour le premier calibrage) : faire l'essai
  avec des tags sortant du chargeur.

## 7. Essai de portée

But : la distance où le Bluetooth décroche, celle où la rafale seule décroche, celle où le cumul décroche.

**Préparer**

- Un tag chargé, numéro connu, sur une perche non métallique à 1,5 ou 2 m du sol, fil d'antenne vertical.
- Radio logicielle et téléphone (ou récepteur du kit) côte à côte, à hauteur de poitrine. Noter les antennes.
- Un terrain dégagé d'abord (chemin droit, pré), les bois ensuite.

**À chaque arrêt** (50, 100, 200, 300, 500 m, puis de 250 en 250 m) : rester une minute et noter.

| Distance | Bluetooth : trames reçues en 10 s | Rafales par seconde | Lignes « TAG » en 10 s | Niveau, dB sur le bruit |
|---|---|---|---|---|
| 50 m | | | | |
| … | | | | |

- Garder une minute de capture aux arrêts où le signal devient faible :
  `./pluto.sh 2476 --tag 12 --enregistrer bois_300m.cs16` (600 Mo par minute). Elle se rejoue ensuite avec d'autres
  réglages, sans retourner sur le terrain :
  `python3 ecoute.py --fichier bois_300m.cs16 --fe 2.5e6 --centre 2476.5 --canaux 2476 --format cs16 --tag 12`
- Décrochage : la dernière distance où l'on reçoit encore la moitié de ce qui est émis (10 trames en 10 s sur un
  canal, une rafale par seconde).

**Lecture rapide, sans marcher des kilomètres.** À un arrêt où le signal est franc, lire « dB sur le bruit ». Une
rafale seule est retenue à partir de 13,5 dB. La marge en dit long tout de suite :

| Marge au-dessus de 13,5 dB | Portée, vue dégagée | Bocage | Bois |
|---|---|---|---|
| 10 dB | × 3,2 | × 2,5 | × 2,0 |
| 20 dB | × 10 | × 6,3 | × 4,0 |
| 30 dB | × 32 | × 16 | × 8,1 |

Exemple : 38 dB sur le bruit à 100 m dans les bois. Marge de 24,5 dB : la rafale seule tiendrait jusqu'à 550 m
environ, le cumul (5 dB de mieux) jusqu'à 780 m. Les multiplicateurs supposent les affaiblissements de l'appli
(2 ; 2,5 ; 3,3) : l'essai dira s'ils sont justes.

**Le résultat qui décide** : le rapport entre la distance de décrochage de la rafale et celle du Bluetooth, sur le même
terrain, avec des antennes comparables.

| Rapport mesuré dans les bois | Gain réel | Suite |
|---|---|---|
| moins de × 1,5 | moins de 6 dB | la piste ne vaut pas un récepteur de plus |
| × 2 à × 3 | 10 à 16 dB | intéressant ; chercher où part le reste (captures) |
| × 4 et plus | 20 dB et plus | conforme à la simulation : passer au récepteur de voiture |

## 8. Limites connues

- **Le firmware du tag n'a jamais tourné.** Les points les moins sûrs : la mesure de tension par le comparateur
  d'alimentation, l'attente de la tension au démarrage, le démarrage du quartz avant chaque émission, l'interruption
  de la radio.
- **La finesse de la porteuse de la puce** sur un quart de milliseconde n'est pas donnée par sa fiche. Si elle bave
  sur plus de 4 kHz, une partie du gain disparaît.
- **Le bruit réel de la radio logicielle** et de son antenne. La simulation suppose 4 dB.
- **Les brouilleurs à 2,4 GHz** : Wi-Fi, Bluetooth, fours à micro-ondes. Loin des maisons le risque est faible.
- **L'horloge du tag** pour le cumul (§ 6).
- **Un seul canal à la fois** avec `pluto.sh` : les tags dont le numéro a le même reste par 3. Pour les trois
  fréquences ensemble, il faut 3 millions d'échantillons par seconde ; à essayer une fois le reste validé.
- **La rafale ne porte pas le numéro du tag.** Deux tags sur la même fréquence se distinguent par leur écart en kHz,
  qui ne change pas d'une rafale à l'autre, et depuis le 9 décembre par leur période, propre à chaque numéro
  (modulo 16) : le cumul lancé avec `--tag 12` ne confirme que le tag 12 et ceux de même période (28, 44…).
- **Réglementation : à vérifier.** La rafale est une porteuse pure, pas une émission Bluetooth. L'étude retient la
  règle des appareils de faible portée à 2,4 GHz (10 mW rayonnés) ; je n'ai pas vérifié qu'une porteuse pure y entre
  sans autre condition.
- **L'autonomie du tag** : 109 µA calculés à +8 dBm avec la rafale, soit 9 heures de vol ; 85 µA sans.

## 9. Si l'essai est bon

1. Un récepteur de voiture : radio logicielle, petit ordinateur, antennes du toit.
2. L'écoute dans la station de rucher, dont le Raspberry Pi est déjà prévu.
3. Avec la parabole de 24 dBi (`PARABOLE_PORTATIF.md`) branchée sur la radio logicielle : 14 dB de plus.
4. Sur les tags de tous les jours : garder la rafale (elle est déjà une option du firmware 6), et voir si elle peut
   remplacer une des trois trames plutôt que s'y ajouter.
