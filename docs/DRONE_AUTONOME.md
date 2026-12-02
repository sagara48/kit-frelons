# Drone qui cherche seul le nid — étude

Objectif : l'appli guide le Phantom 4 Pro (radiocommande classique + téléphone Android) jusqu'au nid, à partir des
mesures de la nacelle (relayées par le dos de l'écran, 2 trames/s). Le pilote garde le drone en vue et reprend la main
à tout moment (interrupteur de mode de vol hors de « P », ou bouton de l'appli). La lance reste pilotée à la main.

## Étapes

1. **Calcul de recherche sur PC** — fait (`appli/src/calc/recherche.ts`, simulation `appli/scripts/sim_recherche.ts`).
2. Guidage assisté : l'appli lit la position du drone (kit DJI Mobile SDK v4) et montre le prochain point ; pilotage à la main.
3. Pilotage par l'appli dans le simulateur DJI Assistant 2 (hélices retirées).
4. Essais en champ dégagé : tag sur un piquet, zone de 150 m, hauteur mini au-dessus des arbres, 3 m/s.
5. Sur un vrai nid, mise en vol stationnaire au-dessus pour confirmer à la caméra.

À prévoir : clé d'application DJI (developer.dji.com, à créer par le propriétaire). DJI a arrêté le service après-vente
du Phantom 4 Pro V2.0 le 31 octobre 2026 : le module DJI sera séparé du calcul, pour pouvoir changer de drone.

## Calcul (étape 1)

Carte de probabilité du nid : positions tous les 5 m autour de l'estimation de la voiture, hauteur du nid (0 à 30 m),
niveau du tag à 1 m (inconnu). Chaque trame la met à jour, y compris « tag pas entendu ». Le frelon porteur n'est pas
toujours au nid (il chasse) : un silence ne prouve pas que le nid est loin, et une partie des niveaux vient d'ailleurs.

Point suivant : celui qui apprend le plus (dispersion des niveaux prévus par les hypothèses encore possibles) pour le
moins de trajet. Fin : nid dans 10 m (95 %), survolé et vérifié — niveau attendu entendu au-dessus, puis une croix de 4
points à 25 m dont le centre doit être le plus fort en moyenne.

## Simulation (30 cas)

Nid tiré à ± 50 m de l'estimation de la voiture, 2 à 25 m de haut ; niveau à 1 m et exposant réels différents du
modèle ; bruit 6 dB ; frelon au nid 60 % du temps ; drone à 5 m/s, vol à 30-45 m ; 15 min de batterie pour chercher.

| | Nid à moins de 15 m | Écart médian | Temps médian |
|---|---|---|---|
| Recherche guidée | 25 / 30 | 5 m | 6,7 min |
| Quadrillage classique (50 m, 40 m de haut) | 12 / 30 | 21 m | 6,8 min |

Cas ratés, à traiter avant les essais en vrai :
- **frelon qui chasse longtemps au même endroit** (devant un rucher) : entendu de là, il crée un « faux nid ». Piste :
  modèle à deux sources (nid + lieu de chasse) ;
- **nid très bas** (haie, 2 m) avec un vol à 30 m : peu d'écart de niveau entre le dessus et 25 m à côté. Piste : hauteur
  de vérification réglable selon le terrain, et confirmation à la caméra.
