# Publier une mise à jour des firmwares pour l'appli

L'appli cherche les paquets `chef_mise_a_jour_bluetooth.zip` (toit) et `portatif_mise_a_jour_bluetooth.zip` dans la
**dernière version publiée du dépôt Appli-frelon** (Paramètres → Partage et mises à jour). Ces paquets sont désormais
joints automatiquement :

- **quand on publie un firmware** (étiquette `toit-vX.Y.Z` ou `portatif-vX.Y.Z` dans kit-frelons) : la compilation crée
  la version du kit et joint le paquet à la dernière version de l'appli ;
- **quand on publie une nouvelle appli** (Appli-frelon) : la compilation reprend les paquets des dernières étiquettes
  `toit-v*` et `portatif-v*` du kit et les joint à la nouvelle version.

Les deux sens sont nécessaires : sans le second, une nouvelle version de l'appli « cacherait » les paquets de la précédente.

## Réglage, une seule fois : le jeton `FRELONS_PAT`

Chaque compilation ne peut écrire que dans son propre dépôt : pour joindre un paquet à l'autre dépôt, il faut un jeton.

1. GitHub → photo de profil → **Settings** → **Developer settings** → **Personal access tokens** → **Fine-grained tokens**
   → **Generate new token**.
2. Nom : `frelons-paquets` ; expiration : 1 an (noter la date pour le renouveler).
3. **Repository access** → *Only select repositories* → `kit-frelons` et `Appli-frelon`.
4. **Permissions** → *Repository permissions* → **Contents : Read and write** (rien d'autre).
5. Générer, copier le jeton (il ne sera plus affiché).
6. L'ajouter comme secret **dans les deux dépôts** : dépôt → Settings → Secrets and variables → Actions →
   New repository secret → nom `FRELONS_PAT`, valeur = le jeton.

Sans ce secret, les compilations continuent de marcher et affichent seulement un avertissement.

## Publier un firmware

1. Monter le numéro de version (`firmware/chef/VERSION` pour le toit, `firmware/rx_v2/VERSION` pour le portatif,
   `firmware/nacelle/VERSION` pour le drone) et fusionner sur `main`.
2. kit-frelons → onglet **Actions** → **Publier un firmware** → **Run workflow** → choisir `toit`, `portatif` ou
   `drone` → **Run workflow**.

Le bouton lit le numéro, refuse un numéro déjà publié, pose l'étiquette (`toit-v1.5.1`…) et lance « Firmwares nRF ».
En 10 à 15 minutes : version GitHub du kit avec les seuls firmwares de la famille (toit = chef + voies, portatif,
drone = nacelle + dos de l'écran), et paquet joint à la dernière version de l'appli (toit et portatif).
Dans l'appli : Paramètres → Mises à jour, ou à la connexion d'un appareil en retard.

À la main, c'est toujours possible (Releases → Draft a new release → étiquette `toit-v1.5.1`) ; une étiquette dont le
numéro ne correspond pas au fichier VERSION est refusée par la compilation.

**Sur l'appareil.** La nouvelle image démarre à l'essai, et l'ancienne revient au redémarrage suivant si elle n'a pas
été validée :

- toit (chef) et portatif, depuis la 1.9.0 : validée à la première connexion autorisée de l'appli (ou de l'écran, pour
  le toit). Éteint avant, l'appareil retrouve l'ancienne version : attendre que l'appli se soit reconnectée ;
- voies, depuis la 2.3.0 : validée après un échange avec le chef. Laisser le toit sous tension une minute ;
- nacelle et dos de l'écran : validée au démarrage.

**Plan de mémoire.** Il est figé dans chaque firmware (`pm_static.yml`, `firmware/README_nrf.md`) : c'est ce qui
garantit qu'une image publiée plus tard s'installe sur une carte programmée aujourd'hui. Une compilation dont le plan
diffère échoue.

## Publier une nouvelle appli

L'APK est compilée par le dépôt Appli-frelon, à partir d'une archive du projet : `projet.zip`.

1. Fusionner les changements de `appli/` sur `main`. Le contrôle « Appli » (types, essais des calculs et des services)
   doit être vert.
2. `git fetch`, puis `outils/archive_appli.sh projet.zip` : l'archive contient les fichiers suivis de `appli/` tels
   qu'ils sont sur `main`, et rien d'autre. Le script refuse une archive incomplète ou qui contiendrait une clé.
3. Dans Appli-frelon : une branche, `projet.zip` remplacé, une demande de fusion, puis sa fusion. La fusion lance
   « APK Android » (20 à 30 minutes) : version `apk-<numéro>` avec l'APK, son empreinte, et les paquets des firmwares
   des dernières étiquettes du kit.
4. Lire les notes de la version : le certificat de signature doit être celui de la version précédente. Sinon l'APK ne
   s'installe pas par-dessus l'ancienne (secret `FRELONS_KEYSTORE_B64` absent ou changé).

Si l'appli doit attendre de nouveaux firmwares, monter `FIRMWARE_PREVU` (`appli/src/calc/versions.ts`) dans le même
changement, et publier les firmwares **avant** l'APK : leurs paquets y seront joints.

## Écran de la voiture (mise à jour par Wi-Fi)

Depuis la version 3.1.0, l'écran se met à jour seul par le partage de connexion du téléphone :
Réglages → Étalonnage, mise à jour, export → **Chercher et installer**. Il télécharge `ecran_mise_a_jour_wifi.bin`
dans la dernière version de l'appli, l'écrit dans son second emplacement et redémarre dessus. Si la nouvelle version
plante ou se bloque dans la première minute, il revient tout seul à l'ancienne.

Publier : monter le numéro dans `firmware/ecran_voiture/version.txt`, fusionner, puis Actions → **Publier un firmware**
→ `ecran`. La compilation (« Ecran voiture ») joint le fichier à la dernière version de l'appli, et chaque nouvelle
version de l'appli le reprend.

**Une seule fois, par câble** (passage de la 3.0.0 à la 3.1.0, qui crée les deux emplacements de programme) : écrire
`ecran_frelons_complet_0x0.bin` (version `ecran-v3.1.0` du kit) à l'adresse 0x0, par le câble USB de l'écran, avec
https://espressif.github.io/esptool-js/ dans Chrome (Connect, adresse 0x0, Program) ou
`esptool.py --chip esp32s3 write_flash 0x0 ecran_frelons_complet_0x0.bin`. L'image complète efface les réglages gardés
dans l'écran : ressaisir ensuite le partage de connexion (Réglages → Carte hors ligne) et le code du kit. Les tuiles, les
relevés et la sortie en cours sont sur la carte SD : ils restent.

Le jeton est un secret au même titre que les clés : ne jamais le copier ailleurs que dans les secrets des deux dépôts.
En cas de doute, le révoquer (même page) et en créer un autre.

## Tags

Les tags n'ont pas de mise à jour par Bluetooth : ils se programment au J-Link. Le bouton « Publier un firmware », choix
**tag**, publie une version `tag-vX.Y.Z` contenant `tag_X.Y.Z.hex` et `programmer.py` (numéro lu dans `firmware/tag/VERSION`).
