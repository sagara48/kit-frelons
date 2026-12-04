# Drone qui cherche seul le nid — étude

Objectif : l'appli guide le Phantom 4 Pro (radiocommande classique + téléphone Android) jusqu'au nid, à partir des
mesures de la nacelle (relayées par le dos de l'écran, 2 trames/s). Le pilote garde le drone en vue et reprend la main
à tout moment (interrupteur de mode de vol hors de « P », ou bouton de l'appli). La lance reste pilotée à la main.

## Étapes

1. **Calcul de recherche sur PC** — fait (`appli/src/calc/recherche.ts`, simulation `appli/scripts/sim_recherche.ts`).
2. Guidage assisté — fait, à essayer en vrai : l'appli lit le drone (kit DJI Mobile SDK v4 : position, hauteur, cap,
   batterie, vidéo) et montre le prochain point ; pilotage à la main. Voir « Guidage (étape 2) » plus bas.
3. Pilotage par l'appli dans le simulateur DJI Assistant 2 (hélices retirées).
4. Essais en champ dégagé : tag sur un piquet, zone de 150 m, hauteur mini au-dessus des arbres, 3 m/s.
5. Sur un vrai nid, mise en vol stationnaire au-dessus pour confirmer à la caméra.

À prévoir : clé d'application DJI (developer.dji.com, à créer par le propriétaire). DJI a arrêté le service après-vente
du Phantom 4 Pro V2.0 le 31 octobre 2026 : le module DJI sera séparé du calcul, pour pouvoir changer de drone.

## Calcul (étape 1)

Carte de probabilité du nid : positions tous les 5 m autour de l'estimation de la voiture, hauteur du nid (0 à 30 m),
niveau du tag à 1 m (inconnu). Chaque trame la met à jour, y compris « tag pas entendu ». Le frelon porteur n'est pas
toujours au nid : un silence ne prouve pas que le nid est loin, et une partie des niveaux vient d'ailleurs.

Lieux de chasse connus (rucher ou appât où le frelon a été marqué, déjà notés dans la fiche du tag) : ils expliquent une
part des trames (poids appris en vol) et le nid n'y est pas (30 m). Sans lieu connu, ces trames restent des mesures
aberrantes.

Point suivant : celui qui apprend le plus (dispersion des niveaux prévus par les hypothèses encore possibles) pour le
moins de trajet. Fin : nid dans 10 m (95 %), survolé, niveau attendu entendu au-dessus, puis une croix de 4 points
(25 m, davantage pour un nid bas) dont le centre doit être le plus fort en moyenne, sans compter les trames prises
près d'un lieu de chasse connu.

## Simulation (`appli/scripts/sim_recherche.ts`, 20 cas par situation)

Nid à ± 50 m de l'estimation de la voiture ; niveau à 1 m et exposant réels différents du modèle ; bruit 6 dB ; frelon
au nid 60 % du temps, sinon en vadrouille (rarement entendu) ou à chasser immobile devant un rucher à 120-300 m du nid ;
drone à 5 m/s, vol à 30-45 m ; 15 min de batterie pour chercher.

| Situation | Guidée : nid à < 15 m | écart médian | Quadrillage : nid à < 15 m | écart médian |
|---|---|---|---|---|
| Sans chasse au rucher (nid 2-25 m) | 15 / 20 | 6 m | 9 / 20 | 23 m |
| Chasse au rucher, rucher inconnu | 14 / 20 | 6 m | 8 / 20 | 18 m |
| Chasse au rucher, rucher connu (fiche du tag) | 15 / 20 | 9 m | 4 / 20 | 29 m |
| Nid bas (1-4 m), vol à 30 m | 12 / 20 | 12 m | 10 / 20 | 20 m |

Ce qui reste :
- **dans 1 cas sur 4 environ, la recherche se trompe de plus de 50 m** (ou n'a pas fini en 15 min), surtout quand le
  tag est faible (frelon loin du nid souvent, ou tag à faible puissance). La vérification finale évite d'annoncer un nid
  « sûr » à tort dans la plupart de ces cas : l'appli dira « pas trouvé, voici la zone ». À vérifier en vrai avant d'aller
  plus loin ;
- **nid bas** : vu de 30 m, le niveau change trop peu ; la recherche donne une zone de 15-20 m, à finir avec le
  portatif ou à la caméra. Un essai de « fin à pied automatique » a été écarté : l'estimation de la hauteur du nid n'est
  pas assez fiable pour décider seule ;
- les résultats varient d'une série à l'autre (20 cas) : les écarts de quelques cas ne sont pas significatifs.

## Guidage (étape 2)

- **Appli** : Vols du drone → « Ouvrir le guidage ». Radiocommande branchée au téléphone en USB (l'appli Frelons
  remplace DJI GO 4 pendant la recherche : vidéo du drone dans l'appli). Choisir le tag, « Lancer le guidage » : flèche
  vers le prochain point (par rapport au nez du drone), distance, hauteur conseillée, nid estimé à ± X m, puis « NID
  CONFIRMÉ ». Boutons « glisser pour confirmer » : décoller (GPS ≥ 8 satellites et point de départ enregistré),
  rentrer au départ, atterrir ici, et annuler (vol stationnaire) — fonctions du drone lui-même ; l'atterrissage est
  confirmé à 0,3 m sans second geste. Module Android : `appli/modules/frelons-dji`, réglages de
  compilation : `appli/plugins/dji.js`, clé DJI : secret `DJI_APP_KEY` du dépôt Appli-frelon.
- **Écran de la voiture** (3.2.0) : en mode drone, message « ALLER 45 m au NE, monter à 45 m (nid ± 12 m) », trait
  vert vers le point suivant, cercle du nid estimé (vert quand confirmé).
- **Ligne G** (appli → dos de l'écran 1.1.0 → écran) : `G,tag,lat,lon,h,rayon,etat,nlat,nlon` toutes les 3 s ; etat 0
  recherche, 1 vérification, 2 nid confirmé.
- Calcul sur le téléphone à chaque trame de la nacelle (2 fois/s) ; position et hauteur prises au drone (DJI) quand la
  télémétrie est récente, sinon au GPS de la nacelle. Lieux de chasse connus : fiche du tag et ruchers à moins de 400 m.
