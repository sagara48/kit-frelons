# Sécurité de l'appli Frelons

## Ce que l'appli fait d'elle-même
- **Jetons de session** dans le coffre chiffré d'Android (Keystore), plus dans la base ; jamais dans les sauvegardes .zip.
- **Serveur en https seulement** ; mot de passe de 10 caractères au moins, sans l'adresse e-mail.
- **Sauvegardes .zip contrôlées** à la restauration : pas de chemin « .. », taille et nombre de fichiers bornés, réglages filtrés ; une sauvegarde ne peut pas changer le dépôt des mises à jour ni la session.
- **Mises à jour** (appli et firmwares) acceptées seulement depuis `https://github.com/<dépôt réglé>/releases/download/`, nom et taille vérifiés.
- **Liens entrants** (`frelons://…`) limités à une liste d'écrans ; le micro ne s'allume par lien que depuis le widget (jeton secret).
- **Fiches reçues de l'équipe** vérifiées (type, coordonnées, dates, longueurs) avant d'entrer dans la base.
- **Verrouillage facultatif** (Paramètres → Sécurité) : empreinte ou code du téléphone après N minutes en arrière-plan.
- **Android** : sauvegarde Google/ADB des données désactivée, trafic en clair interdit.
- **APK signée avec votre propre clé** (voir plus bas), empreinte SHA-256 publiée dans chaque Release.

## Côté serveur (script SQL de Paramètres → Partage)
- Codes d'équipe aléatoires de 12 caractères (`XXXX-XXXX-XXXX`), 10 essais par heure et par compte.
- Fiches : 100 ko au plus, date future refusée ; sauvegardes : 20 Mo au plus, 10 gardées, toujours au nom de l'appelant.
- Un membre ne peut pas se nommer administrateur ; positions de l'équipe gardées un jour.
- **À refaire une fois** : recoller le script dans Supabase → SQL Editor → Run.

## Signature de l'APK (GitHub Actions)
Secrets du dépôt (Settings → Secrets and variables → Actions) :
`FRELONS_KEYSTORE_B64` (contenu de frelons.jks.b64), `FRELONS_KEYSTORE_PASSWORD`, `FRELONS_KEY_ALIAS` = `frelons`, `FRELONS_KEY_PASSWORD` (même mot de passe).
Sans ces secrets, la compilation signe avec la clé de débogage publique et l'annonce.
Changement de clé : la première APK signée avec la nouvelle clé demande de **désinstaller l'ancienne une fois** (faire une sauvegarde avant).
**Garder frelons.jks et son mot de passe en lieu sûr (deux copies hors du téléphone)** : sans eux, plus aucune mise à jour possible par-dessus l'appli installée.

## Réglages conseillés dans Supabase (Authentication)
Confirmation de l'e-mail activée, longueur minimale 10, « Leaked password protection » activée, limites de débit par défaut conservées.

## Appareils (firmwares toit et portatif 1.5.0, écran de la voiture)
- **Code du kit** (Paramètres → Sécurité des appareils) : 16 caractères tirés par l'appli, gardé dans le coffre du téléphone, jamais dans les sauvegardes. À noter sur papier.
- Un appareil sans code est **ouvert** (comme avant). Connecté à l'appli dans les **10 min après sa mise sous tension**, il reçoit le code tout seul.
- Un appareil protégé envoie un défi aléatoire à chaque connexion ; seul qui connaît le code sait y répondre (HMAC-SHA-256). Sans bonne réponse : rien n'est envoyé, aucune commande acceptée, connexion coupée au bout de 15 s ; 3 erreurs → coupure, 10 erreurs → pause d'une minute.
- **Mise à jour Bluetooth** du toit et du portatif protégés : seulement par l'appli Frelons connectée (elle ouvre une fenêtre de 10 min). nRF Connect Device Manager ne passe plus, sauf protection retirée.
- **Écran de la voiture** : Carte hors ligne → « Code du kit », taper le même code une fois.
- **Code perdu** : brancher l'appareil en USB, console série, taper `cle raz`, puis recommencer.
- **Firmwares signés avec votre propre clé** (cle_firmware/frelons_fw.pem, ECDSA P-256) : MCUboot refuse toute image signée autrement. À garder précieusement avec la clé de l'APK. Le premier flashage à la sonde (fichier `…_premier_flashage_merged.hex`) installe le MCUboot qui connaît cette clé. Une carte déjà flashée avec une version d'avant 1.5.0 doit être reflashée **une fois** à la sonde : sa mise à jour par Bluetooth vers 1.5.0 serait refusée (ancienne clé).

## Limites connues
- La liaison Bluetooth n'est pas chiffrée : quelqu'un d'équipé peut **écouter** une connexion en cours (positions), sans pouvoir la commander ni s'y authentifier. Le chiffrement demanderait l'appairage Android (fenêtres de confirmation) : non retenu.
- Les annonces radio diffusées (relèvements du toit vers le portatif, nid partagé du portatif vers le toit) et les ordres radio aux tags (ping, recherche, arrêt) ne sont pas authentifiés : un tag ne peut pas porter de clé sans y perdre en autonomie. Risque jugé faible (il faut être sur place, sans gain).
- Le dos de l'écran (SOL) et la nacelle n'acceptent que des firmwares signés par votre clé, mais leurs quelques commandes (écran marche/arrêt) restent ouvertes.
