# Commande pour les essais radio : bande étroite et parabole

Prix relevés le 5 décembre 2026 sur les sites des vendeurs, TVA comprise sauf mention, port en sus. Ils bougent :
vérifier au moment de commander. Les essais eux-mêmes : `ESSAI_BANDE_ETROITE.md` et `PARABOLE_PORTATIF.md`.

## Réponse courte

| Liste | Pour quoi | Total |
|---|---|---|
| A. Radio logicielle et antenne | l'essai de l'écoute à bande étroite | 250 à 290 € |
| B. Parabole, câble, pied | 14 dB de plus sur le portatif ou sur la radio logicielle | 130 à 150 € |

- **A peut se commander tout de suite** : elle sert dès que les premiers tags marchent, et elle montre aussi ce que
  le tag émet vraiment (trames et rafales).
- **B peut attendre le portatif**, sauf pour essayer tout de suite le montage qui porte le plus loin : parabole et
  radio logicielle ensemble.

## A. Écoute à bande étroite

| Article | Vendeur, référence | Prix | Remarque |
|---|---|---|---|
| Radio logicielle ADALM-Pluto | DigiKey `505-ADALM-PLUTO-ND` | 201,46 € HT, soit 242 € | stock à vérifier le jour de la commande |
| | Farnell `4032976` | 234,80 € HT, soit 282 € | en stock sur les sites européens de Farnell |
| Antenne 2,4 GHz, prise SMA, 2 dBi | WiMo `17010.10` | 10,00 € | **SMA**, pas RP-SMA ; en prendre deux |
| Câble USB | | fourni avec le Pluto | |

- Le Pluto est livré avec deux antennes pour d'autres bandes (téléphonie) : elles ne servent pas ici.
- Autre radio possible : HackRF Pro, 409 à 439 € selon le vendeur (Elektor, WiMo, Passion Radio). Plus chère,
  échantillons de 8 bits : le programme la lit aussi, mais le Pluto suffit.
- Une clé RTL-SDR ne convient pas : elle s'arrête sous 2 GHz.
- Ordinateur : un portable sous Linux, ou le Raspberry Pi 5 de la station. Rien à acheter pour l'essai.

## B. Parabole

| Article | Vendeur, référence | Prix | Remarque |
|---|---|---|---|
| Parabole grillagée 2,4 GHz, 24 dBi, aluminium, 90 × 70 cm | WiMo `18686.24` | 79,90 € | prise N femelle, support orientable pour mât fourni, en stock |
| Câble N mâle vers SMA mâle, 1 m | WiMo `40331`, « Coaxial Cable SMA plug / N plug » | à partir de 22,30 € | type H-155 ; prendre la plus courte des longueurs proposées |
| Pied avec tube pour serrer le support | à choisir | 30 à 40 € | prix estimé, non cherché ; vérifier le diamètre accepté par le support |

- Prendre l'aluminium et non un modèle en acier : la boussole du portatif est à côté.
- Le même câble va sur le portatif (prise SMA de traversée du boîtier) et sur le Pluto.

## Ce que je n'ai pas vérifié

- Le diamètre de mât accepté par le support de la parabole, et son poids.
- Les frais de port, et les conditions de vente aux particuliers de Farnell.
- Le stock réel le jour de la commande.

## Sources

- Parabole : https://www.wimo.com/fr/18686-24
- Antenne : https://www.wimo.com/fr/17010-10
- Câble : https://www.wimo.com/en/40331-x
- ADALM-Pluto : https://www.analog.com/adalm-pluto ; Farnell, code commande 4032976 ; DigiKey, 505-ADALM-PLUTO-ND
- HackRF Pro : https://greatscottgadgets.com/hackrf/pro ; https://www.wimo.com/fr/hackrf-pro-sdr-transceiver
