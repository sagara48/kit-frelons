# Sauvegarde des clés

Deux clés signent tout ce qui part vers les appareils. **Elles ne sont jamais dans ce dépôt.**
GitHub ne permet pas de relire un secret une fois enregistré : si la copie de l'ordinateur est perdue, la clé est perdue.

| Clé | Fichier | Sert à | Secrets GitHub | Si elle est perdue |
|---|---|---|---|---|
| Signature de l'appli Android | `frelons.jks` + son mot de passe (`cle_frelons.zip`) | signer l'APK (dépôt Appli-frelon) | `FRELONS_KEYSTORE_B64`, `FRELONS_KEYSTORE_PASSWORD`, `FRELONS_KEY_ALIAS`, `FRELONS_KEY_PASSWORD` | Android refuse la mise à jour : il faut désinstaller l'appli sur chaque téléphone (données locales perdues) |
| Signature des firmwares (MCUboot) | `frelons_mcuboot_p256.pem` | signer les mises à jour Bluetooth des cartes nRF52840 | `MCUBOOT_KEY_PEM` (dépôt kit-frelons) | les cartes refusent toute nouvelle mise à jour Bluetooth : reprogrammation au J-Link, carte par carte |

## Empreintes (pour reconnaître la bonne clé)

Ces empreintes ne sont pas secrètes ; elles permettent de vérifier qu'une copie est la bonne.

- Appli : certificat `CN=Appli Frelons, O=Nicolas, C=FR`, alias `frelons`, valable jusqu'en 2056.
  SHA-256 : `C0:4F:B2:FF:2A:AD:FC:F5:4E:A1:B4:04:18:01:E9:53:F6:3D:C2:EE:ED:04:42:BF:00:41:4E:C4:58:20:EB:5E`
- Firmwares : clé publique MCUboot (ECDSA P-256, format DER)
  SHA-256 : `34e6281989234ebc02bdbba315edf6f9a081dd4ed2218e56e80573b4ca20551d`

Vérifier une copie : `outils/verifier_cles.sh <dossier contenant frelons.jks, mdp.txt et frelons_mcuboot_p256.pem>`.

## Marche à suivre (une fois, puis à chaque changement de clé)

1. **Rassembler** dans un dossier `cles_frelons` : `cle_frelons.zip` (ou `frelons.jks` + `mdp.txt`) et `frelons_mcuboot_p256.pem`.
2. **Vérifier** avec le script ci-dessus : les deux empreintes doivent être identiques à celles de cette page.
3. **Chiffrer** le dossier dans une archive 7-Zip (Windows : clic droit → 7-Zip → Ajouter à l'archive) :
   format 7z, chiffrement **AES-256**, case « Chiffrer les noms de fichiers » cochée,
   mot de passe long (une phrase de 5 ou 6 mots). Nom : `cles_frelons_2026-12.7z`.
4. **Deux copies, à deux endroits** :
   - une clé USB rangée à la maison (pas dans la voiture) ;
   - Google Drive (ou un autre stockage en ligne) : l'archive est chiffrée, elle peut y aller.
5. **Le mot de passe de l'archive ailleurs que l'archive** : gestionnaire de mots de passe, ou papier dans un endroit sûr.
   Sans lui, les copies ne servent à rien.
6. **Tester la restauration** : sur un autre ordinateur, ouvrir l'archive avec le mot de passe, relancer
   `outils/verifier_cles.sh`, puis effacer les fichiers extraits.
7. **Une fois par an** : rouvrir l'archive pour vérifier qu'elle se lit toujours (clé USB qui vieillit, mot de passe oublié).

## Ce qu'il ne faut pas faire

- Envoyer les clés par e-mail ou messagerie, ou les mettre dans un dépôt (même privé).
- Garder une seule copie sur l'ordinateur de travail.
- Changer de clé sans raison : l'appli et les cartes déjà installées ne connaissent que celles-ci.

En cas de fuite (clé copiée par quelqu'un d'autre) : en parler avant tout changement ; changer la clé MCUboot
impose de reprogrammer les cartes au J-Link, changer celle de l'appli impose de la réinstaller partout.
