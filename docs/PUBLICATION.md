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

Le dépôt kit-frelons est privé, et chaque compilation ne peut écrire que dans son propre dépôt : il faut un jeton.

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

Après avoir monté le numéro de version (`firmware/chef/VERSION` ou `firmware/rx_v2/VERSION`) et fusionné sur `main` :

- dans GitHub : kit-frelons → **Releases** → **Draft a new release** → *Choose a tag* → taper `toit-v1.5.1`
  (ou `portatif-v1.5.1`) → *Create new tag on publish* → **Publish release** ;
- ou en ligne de commande : `git tag toit-v1.5.1 && git push origin toit-v1.5.1`.

La compilation (onglet Actions, « Firmwares nRF ») joint le paquet à la dernière version de l'appli en 10 à 15 minutes.
Dans l'appli : Paramètres → Mises à jour, ou à la connexion d'un appareil en retard.

Le jeton est un secret au même titre que les clés : ne jamais le copier ailleurs que dans les secrets des deux dépôts.
En cas de doute, le révoquer (même page) et en créer un autre.
